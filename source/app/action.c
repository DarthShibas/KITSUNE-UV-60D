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

#include <assert.h>
#include <string.h>

#include "app/action.h"
#include "app/spectrum.h"
#include "app/app.h"
#include "app/chFrScanner.h"
#include "app/common.h"
#include "app/dtmf.h"
    #include "app/flashlight.h"
    #include "app/fm.h"
#include "app/main.h"
#include "app/scanner.h"
#include "audio.h"
#include "bsp/dp32g030/gpio.h"
    #include "driver/bk1080.h"
#include "driver/bk4819.h"
#include "driver/gpio.h"
#include "driver/backlight.h"
#include "functions.h"
#include "misc.h"
#include "settings.h"
#include "ui/inputbox.h"
#include "ui/menu.h"
#include "ui/ui.h"

inline static void ACTION_ScanRestart() { ACTION_Scan(true); };

// ---------------- what KITSUNE adds, for any button ----------------
static void ShowSide(uint8_t channel)
{
    gEeprom.ScreenChannel[gEeprom.TX_VFO] = channel;
    gRequestSaveVFO   = true;
    gVfoConfigureMode = VFO_CONFIGURE_RELOAD;
}

static void ACTION_Finder(bool tone)
{
    if (tone && IS_NOAA_CHANNEL(gTxVfo->CHANNEL_SAVE)) {
        gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
        return;
    }
    gBackup_CROSS_BAND_RX_TX = gEeprom.CROSS_BAND_RX_TX;
    gEeprom.CROSS_BAND_RX_TX = CROSS_BAND_OFF;
    gUpdateStatus            = true;
    SCANNER_Start(tone);
    gRequestDisplayScreen = DISPLAY_SCANNER;
}
static void ACTION_CopyFrequency(void) { ACTION_Finder(false); }
static void ACTION_FindTone(void)      { ACTION_Finder(true); }

// To the weather channels, and back to the channel or VFO from before. EXIT goes back too
void ACTION_Weather(void)
{
    static uint8_t before[2] = { 0xFF, 0xFF };      // 0xFF: switched on with the weather
    const uint8_t v = gEeprom.TX_VFO, now = gEeprom.ScreenChannel[v];

    if (IS_NOAA_CHANNEL(now))
        ShowSide(before[v] == 0xFF ? gEeprom.MrChannel[v] : before[v]);
    else {
        before[v] = now;
        gNoaaStay = false;
        ShowSide(gEeprom.NoaaChannel[v]);
    }
}

static void ACTION_Reverse(void)
{
    gTxVfo->FrequencyReverse = !gTxVfo->FrequencyReverse;
    gVfoConfigureMode = VFO_CONFIGURE;
}

static void ACTION_CallChannel(void)
{
    if (RADIO_CheckValidChannel(gEeprom.CHAN_1_CALL, false, 0)) {
        gEeprom.MrChannel[gEeprom.TX_VFO] = gEeprom.CHAN_1_CALL;
        ShowSide(gEeprom.CHAN_1_CALL);
    } else
        gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
}

static void ACTION_Dtmf(void)
{
    if (IS_NOAA_CHANNEL(gTxVfo->CHANNEL_SAVE))
        return;
    memcpy(gDTMF_InputBox, gDTMF_String, MIN(sizeof(gDTMF_InputBox), sizeof(gDTMF_String) - 1));
    gDTMF_InputBox_Index  = 0;
    gDTMF_InputMode       = true;
    gKeyInputCountdown    = key_input_timeout_500ms;
    gRequestDisplayScreen = DISPLAY_MAIN;
}

static void ACTION_Zones(void)      // the menu, right at the choice
{
    gMenuCursor = MENU_S_LIST;
    GUI_SelectNextDisplay(DISPLAY_MENU);
    gIsInSubMenu        = true;
    gFlagRefreshSetting = true;
}

// These neither end a scan nor need the main screen. A locked radio does the ones in the second list only
#define FN(x) (1u << ACTION_OPT_##x)
#define ANYTIME (FN(NONE) | FN(FLASHLIGHT) | FN(POWER) | FN(MONITOR) | FN(SCAN) | FN(VOX) | FN(KEYLOCK) | FN(BACKLIGHT))
#define LOCKED  (FN(NONE) | FN(FLASHLIGHT) | FN(MONITOR) | FN(KEYLOCK) | FN(BACKLIGHT))
#define NEEDS_MAIN (~(FN(CHANNELS) - 1) | FN(A_B) | FN(VFO_MR) | FN(SWITCH_DEMODUL))

static void (* const action_opt_table[])(void) = {
    [ACTION_OPT_NONE] = &FUNCTION_NOP,
    [ACTION_OPT_POWER] = &ACTION_Power,
    [ACTION_OPT_MONITOR] = &ACTION_Monitor,
    [ACTION_OPT_SCAN] = &ACTION_ScanRestart,
    [ACTION_OPT_KEYLOCK] = &COMMON_KeypadLockToggle,
    [ACTION_OPT_A_B] = &COMMON_SwitchVFOs,
    [ACTION_OPT_VFO_MR] = &COMMON_SwitchVFOMode,
    [ACTION_OPT_SWITCH_DEMODUL] = &ACTION_SwitchDemodul,

    [ACTION_OPT_FLASHLIGHT] = &ACTION_FlashLight,

    [ACTION_OPT_VOX] = &ACTION_Vox,

    [ACTION_OPT_FM] = &ACTION_FM,

    [ACTION_OPT_ALARM] = &FUNCTION_NOP,

    [ACTION_OPT_1750] = &FUNCTION_NOP,

    [ACTION_OPT_BLMIN_TMP_OFF] = &FUNCTION_NOP,

    [ACTION_OPT_SPECTRUM] = &APP_RunSpectrum,
    [ACTION_OPT_RXMODE] = &ACTION_RxMode,
    [ACTION_OPT_MAINONLY] = &ACTION_MainOnly,
    [ACTION_OPT_PTT] = &ACTION_Ptt,
    [ACTION_OPT_WN] = &ACTION_Wn,
    [ACTION_OPT_BACKLIGHT] = &ACTION_BackLight,
    [ACTION_OPT_CHANNELS] = &APP_ChannelList,
    [ACTION_OPT_COPY] = &ACTION_CopyFrequency,
    [ACTION_OPT_TONE] = &ACTION_FindTone,
    [ACTION_OPT_WEATHER] = &ACTION_Weather,
    [ACTION_OPT_REVERSE] = &ACTION_Reverse,
    [ACTION_OPT_CALL] = &ACTION_CallChannel,
    [ACTION_OPT_BAND] = &MAIN_Band,
    [ACTION_OPT_IN_ZONES] = &MAIN_InZones,
    [ACTION_OPT_DTMF] = &ACTION_Dtmf,
    [ACTION_OPT_ZONES] = &ACTION_Zones,
        [ACTION_OPT_MUTE] = &FUNCTION_NOP,
};

static_assert(ARRAY_SIZE(action_opt_table) == ACTION_OPT_LEN);
static_assert(ACTION_OPT_LEN <= 32);

void ACTION_Do(uint8_t function)
{
    const uint32_t bit = 1u << function;
    if ((gEeprom.KEY_LOCK && !(bit & LOCKED)) || (gScreenToDisplay != DISPLAY_MAIN && (bit & NEEDS_MAIN))) {
        gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
        return;
    }
    if (function != ACTION_OPT_NONE)
        gBeepToPlay = BEEP_1KHZ_60MS_OPTIONAL;
    if (gScanStateDir != SCAN_OFF && !(bit & ANYTIME))
        CHFRSCANNER_Stop();
    action_opt_table[function]();
}

void ACTION_Power(void)
{
    gTxVfo->OUTPUT_POWER = (gTxVfo->OUTPUT_POWER + 1) % 3;     // low, medium, high

    gRequestSaveChannel = 1;

    gRequestDisplayScreen = gScreenToDisplay;

}

void ACTION_Monitor(void)
{
    if (gCurrentFunction != FUNCTION_MONITOR) { // enable the monitor
        RADIO_SelectVfos();
        if (IS_NOAA_CHANNEL(gRxVfo->CHANNEL_SAVE) && gIsNoaaMode)
            gNoaaChannel = gRxVfo->CHANNEL_SAVE - NOAA_CHANNEL_FIRST;
        RADIO_SetupRegisters(true);
        APP_StartListening(FUNCTION_MONITOR);
        return;
    }

    gMonitor = false;

    if (gScanStateDir != SCAN_OFF) {
        gScanPauseDelayIn_10ms = scan_pause_delay_in_1_10ms;
        gScheduleScanListen    = false;
        gScanPauseMode         = true;
    }

    if (gEeprom.DUAL_WATCH == DUAL_WATCH_OFF && gIsNoaaMode) {
        gNOAA_Countdown_10ms = NOAA_countdown_10ms;
        gScheduleNOAA        = false;
    }

    RADIO_SetupRegisters(true);

    if (gFmRadioMode) {
        FM_Start();
        gRequestDisplayScreen = DISPLAY_FM;
    }
    else
        gRequestDisplayScreen = gScreenToDisplay;
}

void ACTION_Scan(bool bRestart)
{
    (void)bRestart;

    if (gFmRadioMode) {
        return;
    }

    if (SCANNER_IsScanning()) {
        return;
    }

    // not scanning
    gMonitor = false;

    RADIO_SelectVfos();

    if (IS_NOAA_CHANNEL(gRxVfo->CHANNEL_SAVE)) {
        return;
    }

    GUI_SelectNextDisplay(DISPLAY_MAIN);

    if (gScanStateDir != SCAN_OFF) {
        CHFRSCANNER_Stop();
    } else {
        if (IS_MR_CHANNEL(gRxVfo->CHANNEL_SAVE) && RADIO_FindNextChannel(0, 1, true, gEeprom.SCAN_LIST_DEFAULT) == 0xFF) {
            gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;     // nothing to scan in this zone
            return;
        }
        if(gScanRangeStart == 0) // No ScanRange
        {
            gEeprom.CURRENT_STATE = 1;
        }
        else // ScanRange
        {
            gEeprom.CURRENT_STATE = 2;
        }
        SETTINGS_WriteCurrentState();
        // start scanning
        CHFRSCANNER_Start(true, SCAN_FWD);

        // clear the other vfo's rssi level (to hide the antenna symbol)
        gVFO_RSSI_bar_level[(gEeprom.RX_VFO + 1) & 1U] = 0;

        // let the user see DW is not active
        gDualWatchActive = false;
    }

    gUpdateStatus = true;
}

void ACTION_SwitchDemodul(void)
{
    gRequestSaveChannel = 1;

    gTxVfo->Modulation++;

    if(gTxVfo->Modulation == MODULATION_UKNOWN)
        gTxVfo->Modulation = MODULATION_FM;
}

void ACTION_Handle(KEY_Code_t Key, bool bKeyPressed, bool bKeyHeld)
{
    if (gScreenToDisplay == DISPLAY_MAIN && gDTMF_InputMode){
         // entering DTMF code

        gPttWasReleased = true;

        if (Key != KEY_SIDE1 || bKeyHeld || !bKeyPressed){
            return;
        }

        // side1 btn pressed

        gBeepToPlay = BEEP_1KHZ_60MS_OPTIONAL;
        gRequestDisplayScreen = DISPLAY_MAIN;

        if (gDTMF_InputBox_Index <= 0) {
            // turn off DTMF input box if no codes left
            gDTMF_InputMode = false;
            return;
        }

        // DTMF codes are in the input box
        gDTMF_InputBox[--gDTMF_InputBox_Index] = '-'; // delete one code

        return;
    }

    // a press counts when the key is let go, holding it at once
    if (bKeyHeld == bKeyPressed && (Key == KEY_SIDE1 || Key == KEY_SIDE2))
        ACTION_Do(gEeprom.KEYS[(Key == KEY_SIDE1 ? KEYS_SIDE1 : KEYS_SIDE2) + bKeyHeld]);
}

void ACTION_FM(void)
{
    if (gCurrentFunction != FUNCTION_TRANSMIT && gCurrentFunction != FUNCTION_MONITOR)
    {
        gInputBoxIndex = 0;

        if (gFmRadioMode) {
            FM_TurnOff();
            gFlagReconfigureVfos  = true;
            gRequestDisplayScreen = DISPLAY_MAIN;

            gVoxResumeCountdown = 80;
            return;
        }

        gMonitor = false;

        RADIO_SelectVfos();
        RADIO_SetupRegisters(true);

        FM_Start();

        gRequestDisplayScreen = DISPLAY_FM;
    }
}

void ACTION_Vox(void)
{
    gEeprom.VOX_SWITCH   = !gEeprom.VOX_SWITCH;
    gRequestSaveSettings = true;
    gFlagReconfigureVfos = true;
    gUpdateStatus        = true;

}

void ACTION_Update(void)
{
    gSaveRxMode          = false;
    gFlagReconfigureVfos = true;
    gUpdateStatus        = true;
}

void ACTION_RxMode(void)
{
    static bool cycle = 0;

    switch(cycle) {
        case 0:
            gEeprom.DUAL_WATCH = !gEeprom.DUAL_WATCH;
            cycle = 1;
            break;
        case 1:
            gEeprom.CROSS_BAND_RX_TX = !gEeprom.CROSS_BAND_RX_TX;
            cycle = 0;
            break;
    }

    ACTION_Update();
}

void ACTION_MainOnly(void)
{
    static bool cycle = 0;
    static uint8_t dw = 0;
    static uint8_t cb = 0;

    switch(cycle) {
        case 0:
            dw = gEeprom.DUAL_WATCH;
            cb = gEeprom.CROSS_BAND_RX_TX;

            gEeprom.DUAL_WATCH = 0;
            gEeprom.CROSS_BAND_RX_TX = 0;
            cycle = 1;
            break;
        case 1:
            gEeprom.DUAL_WATCH = dw;
            gEeprom.CROSS_BAND_RX_TX = cb;
            cycle = 0;
            break;
    }

    ACTION_Update();
}

void ACTION_Ptt(void)
{
    gSetting_set_ptt_session = !gSetting_set_ptt_session;
}

void ACTION_Wn(void)
{
        bool narrower = 0;
        if (FUNCTION_IsRx())
        {
            gRxVfo->CHANNEL_BANDWIDTH = (gRxVfo->CHANNEL_BANDWIDTH == 0) ? 1: 0;
            if(gRxVfo->CHANNEL_BANDWIDTH == BANDWIDTH_NARROW && gSetting_set_nfm == 1)
            {
                narrower = 1;
            }

                BK4819_SetFilterBandwidth(gRxVfo->CHANNEL_BANDWIDTH + narrower, true);
        }
        else
        {
            gTxVfo->CHANNEL_BANDWIDTH = (gTxVfo->CHANNEL_BANDWIDTH == 0) ? 1: 0;
            if(gTxVfo->CHANNEL_BANDWIDTH == BANDWIDTH_NARROW && gSetting_set_nfm == 1)
            {
                narrower = 1;
            }

                BK4819_SetFilterBandwidth(gTxVfo->CHANNEL_BANDWIDTH, true);
        }
}

void ACTION_BackLight(void)     // always on, and back to normal
{
    if (gBackLight)
        gEeprom.BACKLIGHT_TIME = gBacklightTimeOriginal;
    else {
        gBacklightTimeOriginal = gEeprom.BACKLIGHT_TIME;
        gEeprom.BACKLIGHT_TIME = 61;
    }
    gBackLight    = !gBackLight;
    gUpdateStatus = true;
    BACKLIGHT_TurnOn();
}

