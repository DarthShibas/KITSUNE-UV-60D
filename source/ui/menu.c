// Changed for KITSUNE on the KSUN UV60D, 2026. The changes are listed in KITSUNE.md
/* Copyright 2023 Dual Tachyon
 * https://github.com/DualTachyon
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

#include <string.h>
#include <stdlib.h>

#include "../app/dtmf.h"
#include "../app/menu.h"
#include "../bitmaps.h"
#include "../board.h"
#include "../dcs.h"
#include "../driver/backlight.h"
#include "../driver/bk4819.h"
#include "../driver/eeprom.h"
#include "../driver/st7565.h"
#include "../external/printf/printf.h"
#include "../frequencies.h"
#include "../helper/battery.h"
#include "../misc.h"
#include "../settings.h"
    #include "../version.h"
#include "helper.h"
#include "inputbox.h"
#include "menu.h"
#include "ui.h"

// The names in the order of the ids: that is the order on the screen. It is the order of all MIKA and KITSUNE radios
static const char menuNames[] =
    "Squelch\0"
    "Step\0"
    "Power\0"
    "Bandwidth\0"
    "Mode\0"
    "RX tone\0"
    "TX tone\0"
    "Repeater shift\0"
    "Shift offset\0"
    "Auto shift (VFO)\0"
    "Save to channel\0"
    "Channel name\0"
    "Delete channel\0"
    "Channel's zones\0"
    "Zone\0"
    "Scan resumes\0"
    "Dual watch\0"
    "Weather alert\0"
    "Busy lock\0"
    "Quiet tail\0"
    "TX time limit\0"
    "VOX\0"
    "Microphone\0"
    "Roger beep\0"
    "Brightness\0"
    "Light\0"
    "Standby screen\0"
    "Receive lamp\0"
    "Key beep\0"
    "Menu time out\0"
    "Battery saver\0"
    "Channels show\0"
    "About\0"
    "More settings\0"
    "TX lock\0"
    "Call channel\0"
    "Keys lock after\0"
    "Lock covers\0"
    "Contrast\0"
    "Invert screen\0"
    "Light comes on\0"
    "Signal meter\0"
    "Digits\0"
    "RX TX timer\0"
    "Battery text\0"
    "Start picture\0"
    "Mic level bar\0"
    "Time limit alert\0"
    "End of TX alert\0"
    "User power\0"
    "PTT\0"
    "DTMF heard\0"
    "Switches off\0"
    "Narrow width\0"
    "Side key 1\0"
    "Hold side key 1\0"
    "Side key 2\0"
    "Hold side key 2\0"
    "Hold MENU\0"
    "Hold 0\0"
    "Hold 1\0"
    "Hold 2\0"
    "Hold 3\0"
    "Hold 4\0"
    "Hold 5\0"
    "Hold 6\0"
    "Hold 7\0"
    "Hold 8\0"
    "Hold 9\0"
    "Press *\0"
    "Hold *\0"
    "Press EXIT\0"
    "Hold EXIT\0"
    "TX plan\0"
    "350-400 MHz\0"
    "Battery adjust\0"
    "Battery type\0"
    "Reset\0"
    "";

static const char offOn[] = "Off\0On", alerts[] = "Off\000Sound\000Screen\000Both", sizes[] = "Small\000Large";
static const uint8_t v_TXP[] = { 5, 6, 7, 0 };
static const uint8_t v_S_LIST[] = { 5, 1, 2, 3, 4, 0 };
static const uint8_t v_SC_REV[] = { 8, 81, 0 };
static const uint8_t v_TOT[] = { 5, 11, 23, 35, 47, 59 };
static const uint8_t v_ABR_MAX[] = { 2, 4, 6, 8, 10 };
static const uint8_t v_ABR[] = { 61, 1, 2, 4, 6, 12, 60, 0 };
static const uint8_t v_ABR_MIN[] = { 0, 1, 2, 4 };
static const uint8_t v_AUTOLK[] = { 0, 1, 2, 4, 20, 40 };
static const uint8_t v_SET_OFF[] = { 0, 30, 60, 120 };

// Items with a var need nothing else to be read and set. All of these are one byte
#define VAR(x) ((uint8_t *)&(x) + 0 * sizeof(char[sizeof(x) == 1 ? 1 : -1]))
static const MenuChoice_t choices[] = {
    { MENU_STEP, STEP_N_ELEM, NULL, NULL, NULL },
    { MENU_TXP, 4, "Low\n1 W\000Mid\n2 W\000High\n5 W\000User", v_TXP, NULL },
    { MENU_W_N, 2, "Wide\000Narrow", NULL, NULL },
    { MENU_AM, 3, "FM\000AM\000USB", NULL, NULL },
    { MENU_SFT_D, 3, "None\000+\000-", NULL, NULL },
    { MENU_ARS, 2, offOn, NULL, NULL },
    { MENU_SQL, 10, "%u", NULL, VAR(gEeprom.SQUELCH_LEVEL) },
    { MENU_IN_ZONES, 8, "None\0001\0002\0001 and 2\0003\0001 and 3\0002 and 3\0001, 2 and 3", NULL, NULL },
    { MENU_S_LIST, 6, "All channels\000Zone 1\000Zone 2\000Zone 3\000Zones\n1, 2 and 3\000Channels\nin no zone", v_S_LIST, VAR(gEeprom.SCAN_LIST_DEFAULT) },
    { MENU_SC_REV, 3, "After\nthe signal\000After 5 s\000Stays on\na signal", v_SC_REV, VAR(gEeprom.SCAN_RESUME_MODE) },
    { MENU_TDR, 4, "Off\000On, answers\nwhere heard\000Cross band\000On, TX on\nmain side", NULL, NULL },
    { MENU_NOAA_S, 2, offOn, NULL, VAR(gEeprom.NOAA_AUTO_SCAN) },
    { MENU_BCL, 2, offOn, NULL, NULL },
    { MENU_STE, 2, offOn, NULL, VAR(gEeprom.TAIL_TONE_ELIMINATION) },
    { MENU_TOT, 6, "30 s\0001 min\0002 min\0003 min\0004 min\0005 min", v_TOT, VAR(gEeprom.TX_TIMEOUT_TIMER) },
    { MENU_VOX, 11, "%u of 10", NULL, NULL },
    { MENU_MIC, 5, "%u of 5", NULL, VAR(gEeprom.MIC_SENSITIVITY) },
    { MENU_ROGER, 3, "Off\000Roger\000MDC", NULL, VAR(gEeprom.ROGER) },
    { MENU_ABR_MAX, 5, "%u of 5", v_ABR_MAX, VAR(gEeprom.BACKLIGHT_MAX) },
    { MENU_ABR, 8, "Always on\0005 s\00010 s\00020 s\00030 s\0001 min\0005 min\000Always off", v_ABR, VAR(gEeprom.BACKLIGHT_TIME) },
    { MENU_ABR_MIN, 4, "Black\000Very dim\000Dim\000Less dim", v_ABR_MIN, VAR(gEeprom.BACKLIGHT_MIN) },
    { MENU_LAMP, 2, offOn, NULL, NULL },
    { MENU_BEEP, 2, offOn, NULL, VAR(gEeprom.BEEP_CONTROL) },
    { MENU_TIME, 5, "20 s\00030 s\0001 min\000Never\00010 s", NULL, NULL },
    { MENU_SAVE, 2, offOn, NULL, NULL },
    { MENU_MDF, 4, "Frequency\000Number\000Name\000Name and\nfrequency", NULL, VAR(gEeprom.CHANNEL_DISPLAY_MODE) },
    { MENU_TX_LOCK, 2, offOn, NULL, NULL },
    { MENU_AUTOLK, 6, "Never\00015 s\00030 s\0001 min\0005 min\00010 min", v_AUTOLK, VAR(gEeprom.AUTO_KEYPAD_LOCK) },
    { MENU_SET_LCK, 2, "Keys\000Keys\nand PTT", NULL, VAR(gSetting_set_lck) },
    { MENU_SET_CTR, 16, "%u", NULL, VAR(gSetting_set_ctr) },
    { MENU_SET_INV, 2, offOn, NULL, VAR(gSetting_set_inv) },
    { MENU_ABR_ON_TX_RX, 4, "With keys\000Keys and TX\000Keys and RX\000Keys, TX\nand RX", NULL, VAR(gSetting_backlight_on_tx_rx) },
    { MENU_SET_MET, 2, sizes, NULL, VAR(gSetting_set_met) },
    { MENU_SET_GUI, 2, sizes, NULL, VAR(gSetting_set_gui) },
    { MENU_SET_TMR, 2, offOn, NULL, VAR(gSetting_set_tmr) },
    { MENU_BAT_TXT, 3, "None\000Voltage\000Percent", NULL, VAR(gSetting_battery_text) },
    { MENU_PONMSG, 5, "Everything\000Sound only\000Text\000Battery\000Nothing", NULL, VAR(gEeprom.POWER_ON_DISPLAY_MODE) },
    { MENU_MIC_BAR, 2, offOn, NULL, VAR(gSetting_mic_bar) },
    { MENU_SET_TOT, 4, alerts, NULL, VAR(gSetting_set_tot) },
    { MENU_SET_EOT, 4, alerts, NULL, VAR(gSetting_set_eot) },
    { MENU_SET_PWR, 7, "Under\n20 mW\000125 mW\000250 mW\000500 mW\0001 W\0002 W\0005 W", NULL, VAR(gSetting_set_pwr) },
    { MENU_SET_PTT, 2, "Hold\nto talk\000Press once", NULL, VAR(gSetting_set_ptt) },
    { MENU_D_ST, 2, offOn, NULL, VAR(gEeprom.DTMF_SIDE_TONE) },
    { MENU_SET_OFF, 4, "Never\00030 min\0001 hour\0002 hours", v_SET_OFF, VAR(gSetting_set_off) },
    { MENU_SET_NFM, 2, "Narrow\000Narrower", NULL, VAR(gSetting_set_nfm) },
    { MENU_F_LOCK, 8, "US ham\nand GMRS\000US ham\n144 and 420\000EU ham\n144 and 430\000GB ham\n144 and 430\000137-174\n400-430\000137-174\n400-438\000TX off\000All", NULL, NULL },
    { MENU_350EN, 2, offOn, NULL, VAR(gSetting_350EN) },
    { MENU_BATTYP, 3, "1600 mAh\0002200 mAh\0003500 mAh", NULL, VAR(gEeprom.BATTERY_TYPE) },
    { MENU_RESET, 2, "Settings\000Everything", NULL, NULL },
};

const MenuChoice_t *UI_MENU_Choices(uint8_t id)
{
    for (unsigned int i = 0; i < ARRAY_SIZE(choices); i++)
        if (choices[i].id == id)
            return &choices[i];
    return NULL;
}

static const char *nth(const char *s, unsigned int i)
{
    while (i--)
        s += strlen(s) + 1;
    return s;
}

const t_sidefunction gSubMenu_SIDEFUNCTIONS[] =
{
    {"Nothing", ACTION_OPT_NONE},
    {"Flashlight", ACTION_OPT_FLASHLIGHT},
    {"Power", ACTION_OPT_POWER},
    {"Monitor", ACTION_OPT_MONITOR},
    {"Scan", ACTION_OPT_SCAN},
    {"VOX", ACTION_OPT_VOX},
    {"FM radio", ACTION_OPT_FM},
    {"Lock keys", ACTION_OPT_KEYLOCK},
    {"Switch A/B", ACTION_OPT_A_B},
    {"Channels / VFO", ACTION_OPT_VFO_MR},
    {"Mode", ACTION_OPT_SWITCH_DEMODUL},
    {"Spectrum", ACTION_OPT_SPECTRUM},
    {"Channel list", ACTION_OPT_CHANNELS},
    {"Zones", ACTION_OPT_ZONES},
    {"Put in zones", ACTION_OPT_IN_ZONES},
    {"Copy frequency", ACTION_OPT_COPY},
    {"Find tone", ACTION_OPT_TONE},
    {"Weather", ACTION_OPT_WEATHER},
    {"Reverse", ACTION_OPT_REVERSE},
    {"Call channel", ACTION_OPT_CALL},
    {"Band", ACTION_OPT_BAND},
    {"DTMF code", ACTION_OPT_DTMF},
    {"Light on", ACTION_OPT_BACKLIGHT},
    {"Dual watch", ACTION_OPT_RXMODE},
    {"One side only", ACTION_OPT_MAINONLY},
    {"PTT mode", ACTION_OPT_PTT},
    {"Wide / narrow", ACTION_OPT_WN},
};

const uint8_t gSubMenu_SIDEFUNCTIONS_size = ARRAY_SIZE(gSubMenu_SIDEFUNCTIONS);

bool    gIsInSubMenu;
uint8_t gMenuCursor;        // the id of the chosen item
int UI_MENU_GetCurrentMenuId() { return gMenuCursor; }

void UI_MENU_Count(bool more)
{
    gMenuListCount = gF_LOCK ? MENU_N : more ? MENU_F_LOCK : MENU_MORE + 1;
    if (gMenuCursor >= gMenuListCount)
        gMenuCursor = 0;
}

int32_t gSubMenuSelection;

// edit box
char    edit_original[17]; // a copy of the text before editing so that we can easily test for changes/difference
char    edit[17];
int     edit_index;

// A name of the list. The chosen one is white on black
static void name(unsigned int i, unsigned int line, bool chosen)
{
    char n[4];
    UI_PrintStringSmallNormal(nth(menuNames, i), 1, 0, line);
    if (!chosen)
        return;
    sprintf(n, "%2u", i + 1);
    UI_PrintStringSmallNormal(n, 113, 0, line);
    for (i = 0; i < 128; i++)
        gFrameBuffer[line][i] ^= 0x7F;
}

// The value of the chosen item, gSubMenuSelection, in words
static void words(char *p)
{
    const uint8_t       id  = gMenuCursor;
    const unsigned int  sel = gSubMenuSelection;
    const MenuChoice_t *c   = UI_MENU_Choices(id);

    if (c && c->text) {
        if (c->text[0] != '%')
            strcpy(p, nth(c->text, sel < c->n ? sel : 0));
        else if (sel == 0 && id == MENU_VOX)
            strcpy(p, offOn);
        else
            sprintf(p, c->text, sel + (c->n == 5));     // "1 of 5" is the first one
    }

    switch (id) {
        case MENU_SQL:
            if (!sel)
                strcat(p, " (open)");
            break;

        case MENU_STEP: {
            const uint16_t step = gStepFrequencyTable[FREQUENCY_GetStepIdxFromSortedIdx(sel)];
            sprintf(p, "%u.%02u kHz", step / 100, step % 100);
            break;
        }

        case MENU_R_TONE:
        case MENU_T_TONE:       // 1 to 50 CTCSS, then 104 DCS codes, then the same ones inverted
            if (sel == 0)
                strcpy(p, offOn);
            else if (sel <= 50)
                sprintf(p, "%u.%u Hz", CTCSS_Options[sel - 1] / 10, CTCSS_Options[sel - 1] % 10);
            else
                sprintf(p, "D%03o%c", DCS_Options[(sel - 51) % 104], sel < 155 ? 'N' : 'I');
            if (gCssBackgroundScan)
                strcat(p, "\nSearching");
            else if (gIsInSubMenu && id == MENU_R_TONE)
                strcat(p, "\n* finds it");
            break;

        case MENU_OFFSET:
            if (!gIsInSubMenu || gInputBoxIndex == 0)
                sprintf(p, "%u.%05u\nMHz", sel / 100000, sel % 100000);
            else {
                const char *ascii = INPUTBOX_GetAscii();
                sprintf(p, "%.3s.%.3s\nMHz", ascii, ascii + 3);
            }
            break;

        case MENU_ABR_MIN:
        case MENU_ABR_MAX:
            if (gIsInSubMenu)
                BACKLIGHT_SetBrightness(c->vals[sel]);
            break;

        case MENU_MEM_CH:
        case MENU_1_CALL:
        case MENU_DEL_CH:
        case MENU_MEM_NAME: {
            const bool valid = RADIO_CheckValidChannel(sel, false, 0);

            if (gAskForConfirmation)
                p += sprintf(p, gAskForConfirmation == 1 ? (id == MENU_DEL_CH ? "Delete %u?" : "Save %u?") : "Wait", sel + 1);
            else
                p += sprintf(p, "Channel %u", sel + 1);
            *p++ = '\n';

            if (!gIsInSubMenu)
                edit_index = -1;
            if (id == MENU_MEM_NAME && edit_index >= 0) {
                sprintf(p, "%s\n", edit);       // the third line is the cursor's
                if (edit_index < 10)
                    UI_PrintString("^", 24 + 8 * edit_index, 0, 5, 8);
                break;
            }
            SETTINGS_FetchChannelName(p, sel);
            if (!*p)
                strcpy(p, valid ? "No name" : "Empty");
            if (valid) {
                const uint32_t frequency = SETTINGS_FetchChannelFrequency(sel);
                sprintf(p + strlen(p), "\n%u.%05u", frequency / 100000, frequency % 100000);
            }
            break;
        }

        case MENU_VOL:
            sprintf(p, "%s\nUV60D\n%u.%02u V  %u%%", Version, gBatteryVoltageAverage / 100, gBatteryVoltageAverage % 100,
                BATTERY_VoltsToPercent(gBatteryVoltageAverage));
            break;

        case MENU_MORE:
            strcpy(p, "Press MENU");
            break;

        case MENU_TX_LOCK:
            if (sel && RADIO_TxAllowed(gTxVfo))
                strcpy(p, "TX allowed");
            break;

        case MENU_RESET:
            if (gAskForConfirmation)
                strcat(p, "\nSure?");
            break;

        case MENU_F_LOCK:
            if (!gIsInSubMenu && gUnlockAllTxConfCnt > 0 && gUnlockAllTxConfCnt < 3)
                strcpy(p, "Press MENU\nagain");
            break;

        case MENU_BATCAL: {
            const uint16_t vol = (uint32_t)gBatteryVoltageAverage * gBatteryCalibration[3] / sel;
            sprintf(p, "%u.%02u V\n%u", vol / 100, vol % 100, sel);
            break;
        }

        case MENU_KEYS ... MENU_KEYS_LAST:
            strcpy(p, gSubMenu_SIDEFUNCTIONS[sel].name);
            break;

        case MENU_SET_CTR:      // shown at once
            gSetting_set_ctr = sel;
            ST7565_ContrastAndInv();
            break;
    }
}

void UI_DisplayMenu(void)
{
    // Browsing: three names and the value below them. Changing: one name, the rest of the screen is the value
    const unsigned int top = gIsInSubMenu ? 1 : 3, rows = 7 - top;
    unsigned int  i;
    char          String[64];

    UI_DisplayClear();

    if (gIsInSubMenu)
        name(gMenuCursor, 0, true);
    else {
        for (i = 0; i < 3; i++)
            name((gMenuCursor + gMenuListCount + i - 1) % gMenuListCount, i, i == 1);
        for (i = 0; i < 128; i += 2)
            gFrameBuffer[3][i] = 1;
    }

    memset(String, 0, sizeof(String));

    /* Brightness is set to max in some entries of this menu. Return it to the configured brightness
       level the "next" time we enter here.I.e., when we move from one menu to another.
       It also has to be set back to max when pressing the Exit key. */

    BACKLIGHT_TurnOn();
    words(String);

    {   // the lines in the middle of what is left, as big as they fit
        unsigned int lines = 1;
        char        *s = String;

        for (i = 0; String[i]; i++)
            if (String[i] == '\n') {
                String[i] = 0;
                lines++;
            }
        const bool big = lines * 2 <= rows;
        unsigned int y = big ? top + (rows - lines * 2) / 2 : top + (rows - lines + 1) / 2;
        while (lines--) {
            if (big) UI_PrintString(s, 0, 127, y, 8);
            else     UI_PrintStringSmallBold(s, 0, 127, y);
            y += 1 + big;
            s += strlen(s) + 1;
        }
    }

    ST7565_BlitFullScreen();
}
