// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 The KITSUNE Project
// Spectrum: always one whole band. It is scanned once, by itself, from its lower to its upper end, and the scan never stops at
// a signal on the way. Then the picture stands still. All MIKA and KITSUNE radios have the same bands and keys:
//   Up/Down from peak to peak, held: scan the band again   2/5 band   6/9 how far above the noise a peak has to be, 0 to 40 dB
//   3 AM/FM   7 silent   MENU take it along   EXIT leave
#include <string.h>

#include "app/action.h"
#include "app/fm.h"
#include "app/spectrum.h"
#include "audio.h"
#include "driver/bk1080.h"
#include "driver/bk4819.h"
#include "driver/st7565.h"
#include "driver/system.h"
#include "external/printf/printf.h"
#include "misc.h"
#include "settings.h"
#include "ui/helper.h"
#include "ui/ui.h"

enum { FMR = 1, WIDE = 2, GMRS = 4 };
typedef struct {
	char name[11];
	uint8_t mode, flags, raster;	// raster: 2.5 kHz units, 0: the steps are the channels
	uint16_t step;
	uint32_t from, to;
} Band;
static const Band bands[] = {
	{ "10M HAM",    MODULATION_FM, 0, 0, 500, 2800000, 2970000 },
	{ "6M HAM",     MODULATION_FM, 0, 2, 1000, 5000000, 5400000 },
	{ "FM RADIO",   MODULATION_FM, WIDE | FMR, 0, 20000, 8810000, 10790000 },
	{ "AIRCRAFT",   MODULATION_AM, WIDE, 0, 2500, 11800000, 13700000 },
	{ "2M HAM",     MODULATION_FM, WIDE, 2, 1250, 14400000, 14800000 },
	{ "EMERGENCY1", MODULATION_FM, 0, 1, 1250, 15080000, 15600000 },
	{ "EMERGENCY2", MODULATION_FM, 0, 1, 1250, 15600000, 16202500 },
	{ "WEATHER",    MODULATION_FM, WIDE, 0, 2500, 16240000, 16255000 },
	{ "1.25M HAM",  MODULATION_FM, WIDE, 2, 1250, 22200000, 22500000 },
	{ "70CM HAM",   MODULATION_FM, WIDE, 1, 2500, 42000000, 48000000 },
	{ "GMRS",       MODULATION_FM, GMRS, 0, 1250, 46255000, 46772500 },	// only its 30 channels
	{ "33CM HAM",   MODULATION_FM, WIDE, 2, 2500, 90200000, 92800000 },
	{ "23CM HAM",   MODULATION_FM, WIDE, 2, 5000, 124000000, 130000000 },
};
#define NBAND ARRAY_SIZE(bands)
#define PICH 40		// lines of the picture, 5 pages from page 1

static uint8_t lvl[128];	// 0.5 dB, one per column
static uint8_t red[128];	// how strong a signal has to be there
static uint16_t spt[128];	// strongest step of the column
static uint8_t bandNo = 4, mode, specN, lvLo, lvHi, margin = 20, openAt, closeAt, dwell, nowLvl;
static int specAt;	// column, -1: none yet
static uint16_t specPts;
static uint32_t specF;
static int8_t wish;	// Up or Down pressed during the scan: goes there at its end
static bool on, taken, falls;
static bool restart, scanned;	// a scan is to begin; it has reached the end of the band
static uint8_t held;	// a peak was chosen, and is played, or waited for; 2: and its middle is found
static bool listen;	// go there now
static KEY_Code_t keyNow, keyWas;
static uint8_t keyCount;
static bool keyDone;
static uint32_t keyAt, levelAt;	// 10 ms
static const char *stateIs;

static uint32_t freqOf(int i)
{
	const Band *b = &bands[bandNo];
	uint32_t f = b->from + (uint32_t)i * b->step;
	return (b->flags & GMRS) && i >= 15 ? f + 46755000 - 46273750 : f;
}

static uint8_t level(void)
{
	const uint16_t v = BK4819_GetRSSI();
	return v < 40 ? 0 : v > 295 ? 255 : v - 40;
}

static void tuneTo(uint32_t f)
{
	BK4819_SetFrequency(f);
	BK4819_WriteRegister(BK4819_REG_30, 0);
	BK4819_WriteRegister(BK4819_REG_30, 0xBFF1);
}

static uint8_t average(void)
{
	const uint32_t v = level();
	SYSTEM_DelayMs(1);
	return (v + level() + 1) / 2;
}

// the meter needs some milliseconds after every step before it shows the new frequency: see settle()
static uint8_t measure(uint32_t f)
{
	tuneTo(f);
	SYSTEM_DelayMs(dwell);
	return average();
}

static uint8_t look(uint32_t f, uint8_t than)	// for the scan: a step that isn't stronger than this needs no more time
{
	if (!falls || !than)
		return measure(f);
	tuneTo(f);
	SYSTEM_DelayMs(2);
	for (int i = 3, low = 0; i <= dwell; i++) {
		SYSTEM_DelayMs(1);
		low = level() <= than ? low + 1 : 0;
		if (low == 2)
			return than;
	}
	return average();
}

static void settle(void)	// how long the meter needs on this band: watch it come to rest in three places
{
	const Band *b = &bands[bandNo];
	uint8_t t[3], v[32];
	falls = true;
	lvLo = 175;
	for (int k = 0; k < 3; k++) {
		int sum = 0, i;
		tuneTo(b->from + (b->to - b->from) / 4 * (k + 1));
		for (i = 0; i < 32; i++) {
			SYSTEM_DelayMs(1);
			v[i] = level();
			if (i >= 20)
				sum += v[i];
		}
		sum /= 12;
		if (sum - 8 < lvLo)
			lvLo = sum > 8 ? sum - 8 : 0;
		for (i = 17; i >= 0; i--) {	// four at a time: noise is not a change
			const int d = (v[i] + v[i + 1] + v[i + 2] + v[i + 3]) / 4 - sum;
			if (d > 6 || d < -6)
				break;
		}
		t[k] = i + 3;
		if ((v[1] + v[2] + v[3] + v[4]) / 4 + 6 < sum)
			falls = false;
	}
	const uint8_t hi = t[0] > t[1] ? t[0] : t[1], lo = t[0] < t[1] ? t[0] : t[1], m = t[2] > hi ? hi : t[2] < lo ? lo : t[2];
	lvHi = lvLo + 80;	// until the scan is done
	dwell = m < 4 ? 4 : m > 16 ? 16 : m;
}

// around a column: the average of what is below the average there
static uint8_t noise(int c)
{
	const int a = c > 20 ? c - 20 : 0, b = c + 20 < specN ? c + 20 : specN - 1;
	uint32_t avg = 255;
	for (int n = 0; n < 3; n++) {
		uint32_t sum = 0, k = 0;
		for (int i = a; i <= b; i++)
			if (lvl[i] <= avg) { sum += lvl[i]; k++; }
		if (k)
			avg = (sum + k - 1) / k;
	}
	return avg;
}

static void redLine(void)
{
	for (int c = 0; c < specN; c++) {
		const int v = noise(c) + margin;
		red[c] = v > 250 ? 250 : v;
	}
}

static bool isPeak(int c)
{
	return lvl[c] >= red[c] && (!c || lvl[c] >= lvl[c - 1]) && (c == specN - 1 || lvl[c] > lvl[c + 1]);
}

static int height(uint8_t v) { return v <= lvLo ? 0 : v >= lvHi ? PICH : (v - lvLo) * PICH / (lvHi - lvLo); }

static void picture(void)
{
	for (int x = 0; x < 128; x++) {
		const int c = x * specN / 128, l = PICH - 1 - height(red[c]);	// how strong a signal has to be
		int top = PICH - height(c == specAt && held ? nowLvl : lvl[c]);
		for (int p = 1; p < 6; p++, top -= 8) {
			uint8_t m = top <= 0 ? 0xFF : top > 7 ? 0 : 0xFF << top;
			if ((x & 1) && l >> 3 == p - 1)
				m ^= 1 << (l & 7);
			if (c == specAt)
				m |= 0x55;
			gFrameBuffer[p][x] = m;
		}
	}
	for (int p = 1; p < 6; p++)
		ST7565_BlitLine(p);
}

static void top(const char *s)
{
	memset(gStatusLine, 0, 128);
	UI_PrintStringSmallBufferBold(bands[bandNo].name, gStatusLine + 1);
	UI_PrintStringSmallBufferNormal(s, gStatusLine + 127 - 7 * strlen(s));
	ST7565_BlitStatusLine();
}

static void state(const char *s)
{
	stateIs = s;
	levelAt = 0;
	top(s);
}

static void count(void)	// how many peaks there are to go to
{
	static char s[12];
	int n = 0;
	for (int c = 0; c < specN; c++)
		n += isPeak(c);
	sprintf(s, n ? n == 1 ? "%d PEAK" : "%d PEAKS" : "NO PEAKS", n);
	state(s);
}

static void numbers(void)
{
	char s[24];
	memset(gFrameBuffer[0], 0, 128);
	sprintf(s, "%3u.%05u", specF / 100000, specF % 100000);
	UI_PrintStringSmallBold(s, 0, 0, 0);
	sprintf(s, "%s %4d", gModulationStr[mode], (nowLvl + 40) / 2 - 160);
	UI_PrintStringSmallNormal(s, 71, 0, 0);
	ST7565_BlitLine(0);
}

static void tune(void)	// ready to measure, silent
{
	AUDIO_AudioPathOff();
	if (bands[bandNo].flags & FMR)
		BK1080_Init0();
	RADIO_SetModulation(MODULATION_FM);
	RADIO_SetupAGC(false, true);	// holds the gain: the levels stay comparable
	BK4819_SetAF(BK4819_AF_MUTE);
	BK4819_PickRXFilterPathBasedOnFrequency(specF);
	BK4819_SetFilterBandwidth((bands[bandNo].flags & WIDE) ? BK4819_FILTER_BW_WIDE : BK4819_FILTER_BW_NARROW, true);
	BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, false);
}

static void start(void)
{
	char s[16];
	const Band *b = &bands[bandNo];
	restart = scanned = listen = false;
	held = 0;
	mode = b->mode;
	specPts = (b->flags & GMRS) ? 30 : (b->to - b->from) / b->step + 1;
	specN = specPts < 128 ? specPts : 128;
	memset(lvl, 0, sizeof(lvl));
	memset(red, 0, sizeof(red));
	lvLo = 40;
	lvHi = 130;
	specAt = -1;
	wish = nowLvl = 0;
	specF = b->from;
	tune();
	UI_DisplayClear();
	sprintf(s, "%u.%03u", b->from / 100000, b->from / 100 % 1000);
	GUI_DisplaySmallest(s, 0, 50, false, true);
	sprintf(s, "%4u.%03u", b->to / 100000, b->to / 100 % 1000);
	GUI_DisplaySmallest(s, 96, 50, false, true);
	GUI_DisplaySmallest("MENU:TAKE", 47, 50, false, true);
	state("SCAN");
	numbers();
	ST7565_BlitFullScreen();
	settle();
}

static KEY_Code_t poll(void)
{
	return GPIO_CheckBit(&GPIOC->DATA, GPIOC_PIN_PTT) ? KEYBOARD_Poll() : KEY_PTT;
}

static void gate(void)	// played from just below the line on, and until it is 5 dB below. Less if the line is near the noise
{
	const int room = margin > 20 ? 20 : margin;
	openAt = red[specAt] - room / 5;
	closeAt = red[specAt] - room / 2;
}

static void pick(int c)
{
	specAt = c;
	specF = freqOf(spt[c]);
	nowLvl = lvl[c];
	gate();
	held = listen = 1;
	picture();
}

static void nextPeak(int way)	// 1 up, -1 down, the first time from the end of the band
{
	int c = specAt < 0 && way < 0 ? specN : specAt;
	wish = way;
	for (int n = 0; scanned && n < specN; n++) {
		c = (c + specN + way) % specN;
		if (isPeak(c)) {
			pick(c);
			return;
		}
	}
}

static void setLevel(int d)
{
	char s[12];
	d += margin;
	margin = d < 0 ? 0 : d > 80 ? 80 : d;	// 40 dB
	if (scanned) {
		redLine();
		picture();
		if (held)
			gate();
		else
			count();
	}
	sprintf(s, margin ? "+%d dB" : "0 dB", margin / 2);
	top(s);
	levelAt = gGlobalSysTickCounter;
}

static void onKey(void)
{
	BACKLIGHT_TurnOn();
	switch (keyNow) {
	case KEY_2:    bandNo = (bandNo + 1) % NBAND; restart = true; return;
	case KEY_5:    bandNo = (bandNo + NBAND - 1) % NBAND; restart = true; return;
	case KEY_6:    setLevel(6); return;
	case KEY_9:    setLevel(-6); return;
	case KEY_3:    mode = mode == MODULATION_AM ? MODULATION_FM : MODULATION_AM; listen = held; numbers(); return;
	case KEY_7:    if (held) { held = 0; listen = false; count(); numbers(); picture(); } return;
	case KEY_MENU: if (specAt < 0 || !scanned) { state("UP/DOWN"); return; } taken = true; [[fallthrough]];
	case KEY_EXIT: case KEY_PTT: on = false; return;
	default:       return;
	}
}

static bool stop(void)	// looks at the keys. true: stop what you are doing
{
	const KEY_Code_t k = poll();
	keyCount = k == keyWas ? keyCount + (keyCount < 9) : 0;
	keyWas = k;
	if (keyCount > 1 && k != keyNow) {
		const KEY_Code_t was = keyNow;
		keyNow = k;
		keyAt = gGlobalSysTickCounter;
		if (!keyDone && (was == KEY_UP || was == KEY_DOWN)) {	// let go of
			BACKLIGHT_TurnOn();
			nextPeak(was == KEY_UP ? 1 : -1);
		}
		keyDone = false;
		if (k != KEY_INVALID)
			onKey();
	} else if (!keyDone && gGlobalSysTickCounter - keyAt > 70) {	// held
		if (keyNow == KEY_UP || keyNow == KEY_DOWN)
			restart = keyDone = true;
		else if (keyNow == KEY_6 || keyNow == KEY_9) {
			keyAt += 10;
			onKey();
		}
	}
	if (levelAt && gGlobalSysTickCounter - levelAt > 150)
		state(stateIs);
	return !on || restart || listen;
}

static void center(void)	// the steps can lie beside a signal: find its middle
{
	const Band *b = &bands[bandNo];
	const int32_t r = b->raster * 250;
	int32_t sum = 0, w = 1, low = noise(specAt) + 10;
	if (!r)
		return;
	if (low < closeAt)
		low = closeAt;
	for (int i = -4; i <= 4; i++) {
		const int32_t o = i * (b->step / 5), v = measure(specF + o) - low;
		if (v > 0) { w += v; sum += o * v; }
	}
	specF = (uint32_t)((int32_t)specF + sum / w + r / 2) / r * r;
}

static void shows(uint8_t v)
{
	nowLvl = v;
	numbers();
	picture();
}

static void listenTo(void)
{
	const bool fmr = bands[bandNo].flags & FMR;
	int quiet = 0;
	uint8_t n = 0;
	measure(specF);
	if (fmr)
		BK1080_Init(specF / 10000, 0);
	else
		RADIO_SetModulation(mode);
	BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN, true);
	AUDIO_AudioPathOn();
	BACKLIGHT_TurnOn();
	state("LISTEN");
	while (!stop() && held && quiet < 50) {	// half a second of nothing ends it
		SYSTEM_DelayMs(10);
		if (fmr)
			continue;
		const uint8_t v = level();
		quiet = v < closeAt ? quiet + 1 : 0;
		if (!(++n & 15))
			shows(v);
	}
	tune();
	if (held && !listen)
		state("HOLD");
}

static void scan(void)	// the whole band, once. Only another band, a new scan or leaving ends it before
{
	const int quiet = lvLo + 20;
	uint8_t high = 0;
	for (int c = 0; c < specN; c++) {
		const int from = (uint32_t)c * specPts / specN, to = (uint32_t)(c + 1) * specPts / specN;
		uint8_t peak = 0;
		for (int i = from; i < to; i++) {
			uint8_t v = look(freqOf(i), peak);
			if (v > peak && v > quiet) {	// it has to stay: a crackle isn't a signal
				SYSTEM_DelayMs(3);
				const uint8_t again = level();
				if (again < v)
					v = again;
			}
			if (i == from || v > peak) { peak = v; spt[c] = i; }
			if (stop())
				return;
		}
		lvl[c] = peak;
		if (peak > high)
			high = peak;
		if (peak > lvHi)
			lvHi = peak;
		specAt = c;	// the marker goes along
		nowLvl = peak;
		specF = freqOf(to - 1);
		if (!(c & 3)) {
			char s[12];
			numbers();
			picture();
			sprintf(s, "SCAN %d%%", c * 100 / specN);
			stateIs = "SCAN";
			if (!levelAt)
				top(s);
		}
	}
	scanned = true;
	specAt = -1;
	specF = bands[bandNo].to;
	numbers();
	redLine();
	const int lo = noise(specN / 2) - 8, hi = high + 8;
	lvLo = lo < 0 ? 0 : lo;
	lvHi = hi > 255 ? 255 : hi < lvLo + 80 ? lvLo + 80 : hi;
	picture();
	count();
	if (wish)
		nextPeak(wish);
}

static void run(void)	// one turn: the scan, or the peak that was chosen
{
	static uint8_t n;
	if (restart) {
		start();
		scan();
		return;
	}
	if (listen) {
		listen = false;
		state("HOLD");
		numbers();
	}
	if (held) {
		const uint8_t v = measure(specF);
		if ((bands[bandNo].flags & FMR) || (v >= openAt && measure(specF) >= openAt)) {
			if (held == 1) {
				held = 2;
				center();
				numbers();
			}
			listenTo();
		} else if (!(++n & 15))
			shows(v);
	} else
		SYSTEM_DelayMs(10);
	stop();
}

static void released(void)	// the key that ended it must not do anything else
{
	while (poll() != KEY_INVALID)
		SYSTEM_DelayMs(10);
	SYSTEM_DelayMs(30);
	gKeyReading0 = gKeyReading1 = KEY_INVALID;
	gDebounceCounter = 0;
}

static void back(void)	// to the main screen, with the radio as its channel says
{
	released();
	gVfoConfigureMode     = VFO_CONFIGURE_RELOAD;
	gFlagResetVfos        = true;
	gRequestDisplayScreen = DISPLAY_MAIN;
	gUpdateStatus = gUpdateDisplay = true;
}

void APP_RunSpectrum(void)
{
	const uint8_t v = gEeprom.TX_VFO;
	const bool fix = gSetting_AM_fix;
	const uint32_t f = gTxVfo->pRX->Frequency;

	if (gFmRadioMode)
		ACTION_FM();
	for (unsigned i = 0; i < NBAND; i++)
		if (f >= bands[i].from && f <= bands[i].to)
			bandNo = i;
	gSetting_AM_fix = false;
	BK4819_WriteRegister(BK4819_REG_3F, 0);
	keyNow = keyWas = poll();
	keyCount = 9;
	keyDone = true;
	taken = false;
	on = restart = true;
	while (on)
		run();
	tune();
	gSetting_AM_fix = fix;

	if (taken && (bands[bandNo].flags & FMR)) {
		gEeprom.FM_SelectedFrequency = specF / 10000;
		gEeprom.FM_IsMrMode = false;
		gEeprom.FM_Band = 0;
		gEeprom.FM_FrequencyPlaying = gEeprom.FM_SelectedFrequency;
		released();
		ACTION_FM();
		return;
	}
	if (taken) {
		const uint8_t ch = FREQ_CHANNEL_FIRST + FREQUENCY_GetBand(specF);
		RADIO_InitInfo(gTxVfo, ch, specF);
		gTxVfo->Modulation = mode;
		gTxVfo->STEP_SETTING = bands[bandNo].raster == 1 ? STEP_2_5kHz : bands[bandNo].raster || bands[bandNo].step == 500 ? STEP_5kHz :
			bands[bandNo].step == 1250 ? STEP_12_5kHz : STEP_25kHz;
		gTxVfo->CHANNEL_BANDWIDTH = (bands[bandNo].flags & WIDE) ? BANDWIDTH_WIDE : BANDWIDTH_NARROW;
		gTxVfo->OUTPUT_POWER = OUTPUT_POWER_LOW;
		SETTINGS_SaveChannel(ch, v, gTxVfo, 1);
		gEeprom.ScreenChannel[v] = gEeprom.FreqChannel[v] = ch;
		SETTINGS_SaveVfoIndices();
	}
	back();
}

// ---------------- channel list ----------------
// Up and Down move, hold them to run. A digit jumps: 1 to channel 20, 2 to 40 ... MENU takes the channel, EXIT leaves
void APP_ChannelList(void)
{
	const uint8_t v = gEeprom.TX_VFO;
	uint8_t cur = RADIO_NextInZone(gEeprom.MrChannel[v], 1);
	KEY_Code_t was = poll();	// the one that opened it
	unsigned int still = 3;

	if (cur == 0xFF)
		return;
	AUDIO_AudioPathOff();
	BACKLIGHT_TurnOn();
	memset(gStatusLine, 0, 128);
	char top[24] = "CHANNELS";
	SETTINGS_ZoneName(top, gEeprom.SCAN_LIST_DEFAULT);
	strcat(top, gEeprom.TX_VFO ? "  SIDE B" : "  SIDE A");
	UI_PrintStringSmallBufferBold(top, gStatusLine + 1);
	ST7565_BlitStatusLine();
	for (bool draw = true;;) {
		if (draw) {
			uint8_t c = cur;
			UI_DisplayClear();
			for (int i = 0; i < 3; i++)
				c = RADIO_NextInZone(c - 1, -1);
			for (int i = 0; i < 7; i++, c = RADIO_NextInZone(c + 1, 1)) {
				char s[24], n[12];
				SETTINGS_FetchChannelName(n, c);
				sprintf(s, "%3u %s", c + 1, n);
				UI_PrintStringSmallNormal(s, 0, 0, i);
				sprintf(s, "%4u", SETTINGS_FetchChannelFrequency(c) / 100000);
				UI_PrintStringSmallNormal(s, 99, 0, i);
				if (c == cur)
					for (int x = 0; x < 128; x++)
						gFrameBuffer[i][x] ^= 0x7F;
			}
			ST7565_BlitFullScreen();
			draw = false;
		}
		SYSTEM_DelayMs(10);
		const KEY_Code_t k = poll();
		still = k == was ? still + 1 : 0;
		was = k;
		if (still == 2000)	// 20 seconds without a key
			break;
		if (k == KEY_INVALID || (still != 2 && (still < 50 || (k != KEY_UP && k != KEY_DOWN))))
			continue;
		if (still > 50)
			still = 46;
		if (k == KEY_UP)
			cur = RADIO_NextInZone(cur - 1, -1);
		else if (k == KEY_DOWN)
			cur = RADIO_NextInZone(cur + 1, 1);
		else if (k <= KEY_9)
			cur = RADIO_NextInZone(k ? k * 20 - 1 : 0, 1);
		else {
			if (k == KEY_MENU) {
				gEeprom.ScreenChannel[v] = gEeprom.MrChannel[v] = cur;
				SETTINGS_SaveVfoIndices();
			}
			break;
		}
		draw = true;
	}
	back();
}
