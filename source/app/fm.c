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

#include "app/action.h"
#include "app/fm.h"
#include "app/generic.h"
#include "audio.h"
#include "bsp/dp32g030/gpio.h"
#include "driver/bk1080.h"
#include "driver/eeprom.h"
#include "driver/gpio.h"
#include "external/printf/printf.h"
#include "functions.h"
#include "misc.h"
#include "settings.h"
#include "ui/inputbox.h"
#include "ui/ui.h"

uint16_t          gFM_Channels[FM_STATIONS];
bool              gFmRadioMode;
uint8_t           gFmRadioCountdown_500ms;
volatile uint16_t gFmPlayCountdown_10ms;
volatile int8_t   gFM_ScanState;
uint16_t          gFM_RestoreCountdown_10ms;
const char       *gFM_Note;		// shown until the next key

static uint8_t    seekCount;
static bool       done;		// this key has done its work

bool FM_CheckValidChannel(uint8_t Channel)
{
    return Channel < FM_STATIONS && gFM_Channels[Channel] >= FM_LOW && gFM_Channels[Channel] <= FM_HIGH;
}

// the first station from here on, 0xFF: there is none
uint8_t FM_FindNextChannel(uint8_t Channel, uint8_t Direction)
{
    for (unsigned i = 0; i < FM_STATIONS; i++) {
        if (Channel == 0xFF)
            Channel = FM_STATIONS - 1;
        else if (Channel >= FM_STATIONS)
            Channel = 0;
        if (FM_CheckValidChannel(Channel))
            return Channel;
        Channel += Direction;
    }

    return 0xFF;
}

// where the frequency is in the list, or -1
int FM_Stored(void)
{
    for (int i = 0; i < FM_STATIONS; i++)
        if (gFM_Channels[i] == gEeprom.FM_FrequencyPlaying)
            return i;
    return -1;
}

// Names 1 to 20 are at 0x1D00, 21 to 40 at 0x1C00, where the DTMF contacts of other firmware were
static uint16_t NameAt(uint8_t Channel)
{
    return Channel < 20 ? FM_NAMES + Channel * FM_NAMELEN : FM_NAMES2 + (Channel - 20) * FM_NAMELEN;
}

void FM_GetName(char *s, uint8_t Channel)
{
    EEPROM_ReadBuffer(NameAt(Channel), s, FM_NAMELEN);
    if (s[0] <= ' ' || s[0] > '~')
        sprintf(s, "Station %u", Channel + 1u);
    s[FM_NAMELEN] = 0;
    for (int i = 0; i < FM_NAMELEN; i++)
        if (s[i] < ' ' || s[i] > '~')
            s[i] = 0;
}

static void ClearName(uint8_t Channel)
{
    uint8_t        b[24];		// the memory takes blocks of 8
    const uint16_t a = NameAt(Channel), from = a & ~7u;
    EEPROM_ReadBuffer(from, b, sizeof(b));
    memset(b + (a - from), 0xFF, FM_NAMELEN);
    for (unsigned i = 0; i < sizeof(b); i += 8)
        EEPROM_WriteBuffer(from + i, b + i);
}

int FM_ConfigureChannelState(void)
{
    gEeprom.FM_FrequencyPlaying = gEeprom.FM_SelectedFrequency;

    if (gEeprom.FM_IsMrMode) {
        const uint8_t Channel = FM_FindNextChannel(gEeprom.FM_SelectedChannel, FM_CHANNEL_UP);
        if (Channel == 0xFF) {
            gEeprom.FM_IsMrMode = false;
            return -1;
        }
        gEeprom.FM_SelectedChannel  = Channel;
        gEeprom.FM_FrequencyPlaying = gFM_Channels[Channel];
    }

    return 0;
}

void FM_TurnOff(void)
{
    gFmRadioMode              = false;
    gFM_ScanState             = FM_SCAN_OFF;
    gFM_RestoreCountdown_10ms = 0;

    AUDIO_AudioPathOff();
    gEnableSpeaker = false;

    BK1080_Init0();

    gUpdateStatus  = true;

        gEeprom.CURRENT_STATE = 0;
        SETTINGS_WriteCurrentState();
}

static void Play(uint16_t Frequency)
{
    gEeprom.FM_FrequencyPlaying = Frequency;
    if (!gEeprom.FM_IsMrMode)
        gEeprom.FM_SelectedFrequency = Frequency;
    BK1080_SetFrequency(Frequency, 0);
    gRequestSaveFM = true;
}

// ---- seek: stations in the US are on odd tenths ----
static void SeekStep(int8_t Step)
{
    uint16_t f = gEeprom.FM_FrequencyPlaying;

    AUDIO_AudioPathOff();
    gEnableSpeaker = false;
    do {
        f += Step;
        if (f < FM_LOW)
            f = FM_HIGH;
        else if (f > FM_HIGH)
            f = FM_LOW;
    } while (!(f & 1));
    gFM_ScanState               = Step;
    gEeprom.FM_FrequencyPlaying = f;
    gScheduleFM                 = false;
    BK1080_SetFrequency(f, 0);
    gFmPlayCountdown_10ms = fm_play_countdown_scan_10ms;
}

static void Seek(int8_t Step)
{
    if (gCurrentFunction == FUNCTION_TRANSMIT || FUNCTION_IsRx())
        return;
    gEeprom.FM_IsMrMode = false;
    seekCount           = 0;
    BK1080_GetFrequencyDeviation(gEeprom.FM_FrequencyPlaying);
    SeekStep(Step);
}

void FM_PlayAndUpdate(void)	// ends the search where it is
{
    gFM_ScanState         = FM_SCAN_OFF;
    gFmPlayCountdown_10ms = 0;
    gScheduleFM           = false;
    Play(gEeprom.FM_FrequencyPlaying);

    AUDIO_AudioPathOn();
    gEnableSpeaker        = true;
}

void FM_Play(void)	// the search has waited long enough on a frequency
{
    const bool found = !FM_CheckFrequencyLock(gEeprom.FM_FrequencyPlaying, FM_LOW);

    if (found || ++seekCount > 103) {	// once around
        if (!found)
            gFM_Note = "No station";
        FM_PlayAndUpdate();
    } else
        SeekStep(gFM_ScanState);

    GUI_SelectNextDisplay(DISPLAY_FM);
}

int FM_CheckFrequencyLock(uint16_t Frequency, uint16_t LowerLimit)
{
    int ret = -1;

    const uint16_t Test2 = BK1080_ReadRegister(BK1080_REG_07);

    // This is supposed to be a signed value, but above function is unsigned
    const uint16_t Deviation = BK1080_REG_07_GET_FREQD(Test2);

    if (BK1080_REG_07_GET_SNR(Test2) <= 2) {
        BK1080_FrequencyDeviation = Deviation;
        BK1080_BaseFrequency      = Frequency;

        return ret;
    }

    const uint16_t Status = BK1080_ReadRegister(BK1080_REG_10);

    if ((Status & BK1080_REG_10_MASK_AFCRL) != BK1080_REG_10_AFCRL_NOT_RAILED || BK1080_REG_10_GET_RSSI(Status) < 10) {
        BK1080_FrequencyDeviation = Deviation;
        BK1080_BaseFrequency      = Frequency;

        return ret;
    }

    //if (Deviation > -281 && Deviation < 280)
    if (Deviation >= 280 && Deviation <= 3815) {
        BK1080_FrequencyDeviation = Deviation;
        BK1080_BaseFrequency      = Frequency;

        return ret;
    }

    // not BLE(less than or equal)
    if (Frequency > LowerLimit && (Frequency - BK1080_BaseFrequency) == 1) {
        if (BK1080_FrequencyDeviation & 0x800 || (BK1080_FrequencyDeviation < 20))
        {
            BK1080_FrequencyDeviation = Deviation;
            BK1080_BaseFrequency      = Frequency;

            return ret;
        }
    }

    // not BLT(less than)

    if (Frequency >= LowerLimit && (BK1080_BaseFrequency - Frequency) == 1) {
        if ((BK1080_FrequencyDeviation & 0x800) == 0 || (BK1080_FrequencyDeviation > 4075))
        {
            BK1080_FrequencyDeviation = Deviation;
            BK1080_BaseFrequency      = Frequency;

            return ret;
        }
    }

    ret = 0;
    BK1080_FrequencyDeviation = Deviation;
    BK1080_BaseFrequency      = Frequency;

    return ret;
}

// ---- keys: the same on all MIKA and KITSUNE radios ----
// UP and DOWN 0.1 MHz, in the list the next station; held: look for a station   * look for the next one up
// # list or frequency   MENU save the station, or take it out   digits a frequency   EXIT off
static void Digit(KEY_Code_t Key)
{
    INPUTBOX_Append(Key);
    if (gInputBoxIndex == 1 && gInputBox[0] > 1) {	// 98.1 has one digit less than 101.1
        gInputBox[1]   = gInputBox[0];
        gInputBox[0]   = 0;
        gInputBoxIndex = 2;
    }
    if (gInputBoxIndex > 3) {
        const uint32_t f = StrToUL(INPUTBOX_GetAscii());
        gInputBoxIndex = 0;
        if (f < FM_LOW || f > FM_HIGH) {
            gFM_Note = "87.5 - 108";
            return;
        }
        gEeprom.FM_IsMrMode = false;
        Play(f);
    }
}

static void Exit(void)
{
    if (!gInputBoxIndex) {
        ACTION_FM();
        return;
    }
    gInputBox[--gInputBoxIndex] = 10;
    if (gInputBoxIndex == 1 && !gInputBox[0])
        gInputBoxIndex = 0;
}

static void SaveOrRemove(void)
{
    int i = FM_Stored();

    if (i >= 0) {
        gFM_Channels[i]     = 0xFFFF;
        gEeprom.FM_IsMrMode = false;
        gFM_Note            = "Removed";
    } else {
        for (i = 0; FM_CheckValidChannel(i); )
            i++;
        if (i >= FM_STATIONS) {
            gFM_Note = "List is full";
            return;
        }
        gFM_Channels[i] = gEeprom.FM_FrequencyPlaying;
        gFM_Note        = "Saved";
    }
    ClearName(i);
    Play(gEeprom.FM_FrequencyPlaying);
}

static void ListOrFrequency(void)
{
    const int i = FM_Stored();

    gEeprom.FM_IsMrMode = !gEeprom.FM_IsMrMode;
    if (i >= 0)
        gEeprom.FM_SelectedChannel = i;
    else if (gEeprom.FM_IsMrMode && FM_ConfigureChannelState())
        gFM_Note = "MENU saves";	// nothing in the list yet
    Play(gEeprom.FM_FrequencyPlaying);
}

static void UpDown(int8_t Step)
{
    if (gEeprom.FM_IsMrMode) {
        const uint8_t Channel = FM_FindNextChannel(gEeprom.FM_SelectedChannel + Step, Step);
        if (Channel == 0xFF)
            return;
        gEeprom.FM_SelectedChannel = Channel;
        Play(gFM_Channels[Channel]);
    } else {
        const uint16_t f = gEeprom.FM_FrequencyPlaying + Step;
        Play(f < FM_LOW ? FM_HIGH : f > FM_HIGH ? FM_LOW : f);
    }
}

void FM_ProcessKeys(KEY_Code_t Key, bool bKeyPressed, bool bKeyHeld)
{
    const int8_t Step = Key == KEY_DOWN ? -1 : 1;

    if (Key == KEY_PTT) {
        GENERIC_Key_PTT(bKeyPressed);
        return;
    }
    gWasFKeyPressed       = false;
    gRequestDisplayScreen = DISPLAY_FM;

    if (bKeyPressed && !bKeyHeld) {
        gBeepToPlay = BEEP_1KHZ_60MS_OPTIONAL;
        gFM_Note    = NULL;
        done        = gFM_ScanState != FM_SCAN_OFF;	// any key ends the search
        if (done)
            FM_PlayAndUpdate();
        return;
    }
    if (done)
        return;
    if (bKeyHeld) {
        done = true;
        if (Key == KEY_F)
            GENERIC_Key_F(bKeyPressed, bKeyHeld);	// locks the keys
        else if (Key == KEY_0)
            ACTION_FM();	// the key that opened it
        else if ((Key == KEY_UP || Key == KEY_DOWN) && !gInputBoxIndex)
            Seek(Step);
        return;
    }
    if (Key <= KEY_9) {
        Digit(Key);
        return;
    }
    if (Key == KEY_EXIT) {
        Exit();
        return;
    }
    if (gInputBoxIndex)
        return;
    switch (Key) {
        case KEY_UP:
        case KEY_DOWN: UpDown(Step); break;
        case KEY_STAR: Seek(1); break;
        case KEY_MENU: SaveOrRemove(); break;
        case KEY_F:    ListOrFrequency(); break;
        default:       break;
    }
}

void FM_Start(void)
{
    gDualWatchActive          = false;
    gFmRadioMode              = true;
    gFM_ScanState             = FM_SCAN_OFF;
    gFM_RestoreCountdown_10ms = 0;

    gFM_Note = NULL;
    done     = true;	// the key that opened it is still down
    BK1080_Init(gEeprom.FM_FrequencyPlaying, 0);

    AUDIO_AudioPathOn();

    gEnableSpeaker       = true;
    gUpdateStatus        = true;

        gEeprom.CURRENT_STATE = 3;
        SETTINGS_WriteCurrentState();
}

