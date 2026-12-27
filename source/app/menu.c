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

#include <stdlib.h>
#include <string.h>

    #include "ARMCM0.h"
#include "app/dtmf.h"
#include "app/generic.h"
#include "app/menu.h"
#include "app/scanner.h"
#include "audio.h"
#include "board.h"
#include "bsp/dp32g030/gpio.h"
#include "driver/backlight.h"
#include "driver/bk4819.h"
#include "driver/eeprom.h"
#include "driver/gpio.h"
#include "driver/keyboard.h"
#include "driver/st7565.h"
#include "driver/system.h"
#include "frequencies.h"
#include "helper/battery.h"
#include "misc.h"
#include "settings.h"
#include "ui/inputbox.h"
#include "ui/menu.h"
#include "ui/ui.h"
#include "ui/welcome.h"

#ifndef ARRAY_SIZE
    #define ARRAY_SIZE(x) (sizeof(x) / sizeof(x[0]))
#endif

uint8_t gUnlockAllTxConfCnt;

void MENU_StartCssScan(void)
{
    SCANNER_Start(true);
    gUpdateStatus = true;
    gCssBackgroundScan = true;

    gRequestDisplayScreen = DISPLAY_MENU;
}

void MENU_CssScanFound(void)
{
    gMenuCursor = MENU_R_TONE;
    MENU_ShowCurrentSetting();

    gUpdateStatus = true;
    gUpdateDisplay = true;
}

void MENU_StopCssScan(void)
{
    gCssBackgroundScan = false;

    gUpdateDisplay = true;
    gUpdateStatus = true;
}

int MENU_GetLimits(uint8_t menu_id, int32_t *pMin, int32_t *pMax)
{
    const MenuChoice_t *c = UI_MENU_Choices(menu_id);

    *pMin = menu_id == MENU_SET_CTR;
    *pMax = c ? c->n - 1 : MR_CHANNEL_LAST;

    if (menu_id == MENU_R_TONE || menu_id == MENU_T_TONE)
        *pMax = 258;
    else if (menu_id >= MENU_KEYS && menu_id <= MENU_KEYS_LAST)
        *pMax = gSubMenu_SIDEFUNCTIONS_size - 1;
    else if (menu_id == MENU_BATCAL) {
        *pMin = 1600;
        *pMax = 2200;
    }
    return menu_id == MENU_OFFSET || menu_id == MENU_VOL || menu_id == MENU_MORE ? -1 : 0;
}

static void ChannelChanged(void)
{
    SETTINGS_UpdateChannel(gTxVfo->CHANNEL_SAVE, gTxVfo, true, false, true);
    gVfoConfigureMode = VFO_CONFIGURE;
    gFlagResetVfos    = true;
}

void MENU_AcceptSetting(void)
{
    const uint8_t       id = UI_MENU_GetCurrentMenuId();
    const MenuChoice_t *c  = UI_MENU_Choices(id);
    int32_t             Min, Max, v;

    if (!MENU_GetLimits(id, &Min, &Max))
    {
        if (gSubMenuSelection < Min) gSubMenuSelection = Min;
        else
        if (gSubMenuSelection > Max) gSubMenuSelection = Max;
    }
    v = c && c->vals ? c->vals[gSubMenuSelection] : gSubMenuSelection;
    if (c && c->var)
        *c->var = v;

    switch (id)
    {
        // ---- they belong to the channel or the VFO ----
        case MENU_STEP:
            gTxVfo->STEP_SETTING = FREQUENCY_GetStepIdxFromSortedIdx(v);
            goto channel;
        case MENU_TXP:
            gTxVfo->OUTPUT_POWER = v;
            goto channel;
        case MENU_R_TONE:
        case MENU_T_TONE: {
            FREQ_Config_t *p = id == MENU_R_TONE ? &gTxVfo->freq_config_RX : &gTxVfo->freq_config_TX;
            p->CodeType = v == 0 ? CODE_TYPE_OFF : v <= 50 ? CODE_TYPE_CONTINUOUS_TONE : v < 155 ? CODE_TYPE_DIGITAL : CODE_TYPE_REVERSE_DIGITAL;
            p->Code     = v == 0 ? 0 : v <= 50 ? v - 1 : (v - 51) % 104;
            goto channel;
        }
        case MENU_SFT_D:
            gTxVfo->TX_OFFSET_FREQUENCY_DIRECTION = v;
            goto channel;
        case MENU_OFFSET:
            gTxVfo->TX_OFFSET_FREQUENCY = v;
            goto channel;
        case MENU_W_N:
            gTxVfo->CHANNEL_BANDWIDTH = v;
            goto channel;
        case MENU_AM:
            gTxVfo->Modulation = v;
            goto channel;
        case MENU_BCL:
            gTxVfo->BUSY_CHANNEL_LOCK = v;
            goto channel;
        case MENU_TX_LOCK:
            gTxVfo->TX_LOCK = v;
        channel:
            gRequestSaveChannel = 1;
            return;

        case MENU_IN_ZONES:
            gTxVfo->SCANLIST1_PARTICIPATION = v & 1;
            gTxVfo->SCANLIST2_PARTICIPATION = v >> 1 & 1;
            gTxVfo->SCANLIST3_PARTICIPATION = v >> 2;
            ChannelChanged();
            return;

        case MENU_MEM_CH:
            RADIO_KeepAutoShift(gTxVfo);
            gTxVfo->CHANNEL_SAVE = v;
            gEeprom.MrChannel[gEeprom.TX_VFO] = v;
            gEeprom.ScreenChannel[gEeprom.TX_VFO] = v;
            gRequestSaveVFO     = true;
            gRequestSaveChannel = 2;
            gVfoConfigureMode   = VFO_CONFIGURE_RELOAD;
            gFlagResetVfos      = true;
            return;

        case MENU_MEM_NAME:
            for (int i = 9; i >= 0; i--) {
                if (edit[i] != ' ' && edit[i] != '_' && edit[i] != 0x00 && edit[i] != 0xff)
                    break;
                edit[i] = ' ';
            }
            SETTINGS_SaveChannelName(v, edit);
            return;

        case MENU_DEL_CH:
            SETTINGS_UpdateChannel(v, NULL, false, false, true);
            gVfoConfigureMode = VFO_CONFIGURE_RELOAD;
            gFlagResetVfos    = true;
            return;

        // ---- settings that do something at once ----
        case MENU_SQL:
            gVfoConfigureMode = VFO_CONFIGURE;
            break;

        case MENU_ARS:
            gEeprom.EXTRA     = (gEeprom.EXTRA & ~EXTRA_NO_ARS) | (v ? 0 : EXTRA_NO_ARS);
            gVfoConfigureMode = VFO_CONFIGURE_RELOAD;
            gFlagResetVfos    = true;
            break;

        case MENU_LAMP:
            gEeprom.EXTRA = (gEeprom.EXTRA & ~EXTRA_NO_LAMP) | (v ? 0 : EXTRA_NO_LAMP);
            break;

        case MENU_SCAN_LAMP:
            gEeprom.EXTRA = (gEeprom.EXTRA & ~EXTRA_SCAN_DARK) | (v ? 0 : EXTRA_SCAN_DARK);
            break;

        case MENU_START_TONE:
            gEeprom.EXTRA = (gEeprom.EXTRA & ~EXTRA_TONE) | (v ? EXTRA_TONE_ON : EXTRA_TONE_OFF);
            break;

        case MENU_TIME:
            gEeprom.EXTRA = (gEeprom.EXTRA & ~EXTRA_TIME) | v << 1;
            break;

        case MENU_SAVE:
            gEeprom.BATTERY_SAVE = v * 4;
            break;

        case MENU_VOX:
            gEeprom.VOX_SWITCH = v != 0;
            if (v)
                gEeprom.VOX_LEVEL = v - 1;
            [[fallthrough]];
        case MENU_MIC:
            SETTINGS_LoadCalibration();
            [[fallthrough]];
        case MENU_NOAA_S:
            gFlagReconfigureVfos = true;
            gUpdateStatus        = true;
            break;

        case MENU_ABR:
            gBackLight = false;
            break;

        case MENU_ABR_MIN:
            gEeprom.BACKLIGHT_MAX = MAX(v + 1, gEeprom.BACKLIGHT_MAX);
            break;

        case MENU_ABR_MAX:
            gEeprom.BACKLIGHT_MIN = MIN(v - 1, gEeprom.BACKLIGHT_MIN);
            break;

        case MENU_TDR:
            gDW = gEeprom.DUAL_WATCH       = (gEeprom.TX_VFO + 1) * (v & 1);
            gCB = gEeprom.CROSS_BAND_RX_TX = (gEeprom.TX_VFO + 1) * (v >> 1);
            gSaveRxMode          = true;
            gFlagReconfigureVfos = true;
            gUpdateStatus        = true;
            break;

        case MENU_AUTOLK:
            gKeyLockCountdown = v * 30; // 15 seconds step
            break;

        case MENU_S_LIST:
            gRequestDisplayScreen = DISPLAY_MAIN;
            gPttWasReleased       = true;     // the key that is still down does nothing there
            break;

        case MENU_1_CALL:
            gEeprom.CHAN_1_CALL = v;
            break;

        case MENU_SET_INV:
            ST7565_ContrastAndInv();
            break;

        case MENU_SET_PTT:
            gSetting_set_ptt_session = v; // Special for action
            break;

        case MENU_SET_NFM:
            RADIO_SetTxParameters();
            RADIO_SetupRegisters(true);
            break;

        case MENU_KEYS ... MENU_KEYS_LAST:
            gEeprom.KEYS[id - MENU_KEYS] = gSubMenu_SIDEFUNCTIONS[v].id;
            break;

        // ---- hidden ----
        case MENU_F_LOCK:
            if (v == F_LOCK_NONE) {     // has to be chosen three times
                if (++gUnlockAllTxConfCnt < 3)
                    return;
            } else
                gUnlockAllTxConfCnt = 0;
            gSetting_F_LOCK = v;
            if (v == F_LOCK_ALL)
                SETTINGS_ResetTxLock();
            break;

        case MENU_350EN:
            gVfoConfigureMode = VFO_CONFIGURE_RELOAD;
            gFlagResetVfos    = true;
            break;

        case MENU_BATCAL:
            gBatteryCalibration[3] = v;
            SETTINGS_SaveBatteryCalibration(gBatteryCalibration);
            return;

        case MENU_RESET:
            SETTINGS_FactoryReset(v);
            return;

        default:
            if (!c || !c->var)
                return;
    }

    gRequestSaveSettings = true;
}

static void MENU_ClampSelection(int8_t Direction)
{
    int32_t Min;
    int32_t Max;

    if (!MENU_GetLimits(UI_MENU_GetCurrentMenuId(), &Min, &Max))
    {
        int32_t Selection = gSubMenuSelection;
        if (Selection < Min) Selection = Min;
        else
        if (Selection > Max) Selection = Max;
        gSubMenuSelection = NUMBER_AddWithWraparound(Selection, Direction, Min, Max);
    }
}

void MENU_ShowCurrentSetting(void)
{
    const uint8_t       id = UI_MENU_GetCurrentMenuId();
    const MenuChoice_t *c  = UI_MENU_Choices(id);
    int32_t             v  = c && c->var ? *c->var : 0;

    switch (id)
    {
        case MENU_STEP:    v = FREQUENCY_GetSortedIdxFromStepIdx(gTxVfo->STEP_SETTING); break;
        case MENU_TXP:     v = gTxVfo->OUTPUT_POWER; break;
        case MENU_SFT_D:   v = gTxVfo->TX_OFFSET_FREQUENCY_DIRECTION; break;
        case MENU_OFFSET:  v = gTxVfo->TX_OFFSET_FREQUENCY; break;
        case MENU_W_N:     v = gTxVfo->CHANNEL_BANDWIDTH; break;
        case MENU_AM:      v = gTxVfo->Modulation; break;
        case MENU_BCL:     v = gTxVfo->BUSY_CHANNEL_LOCK; break;
        case MENU_TX_LOCK: v = gTxVfo->TX_LOCK; break;

        case MENU_R_TONE:
        case MENU_T_TONE: {
            const FREQ_Config_t *p = id == MENU_R_TONE ? &gTxVfo->freq_config_RX : &gTxVfo->freq_config_TX;
            DCS_CodeType_t type = p->CodeType;
            uint8_t        code = p->Code;
            if (gScanUseCssResult) {
                gScanUseCssResult = false;
                type = gScanCssResultType;
                code = gScanCssResultCode;
            }
            v = type == CODE_TYPE_OFF ? 0 : code + (type == CODE_TYPE_CONTINUOUS_TONE ? 1 : type == CODE_TYPE_DIGITAL ? 51 : 155);
            break;
        }

        case MENU_IN_ZONES:
            v = gTxVfo->SCANLIST1_PARTICIPATION | gTxVfo->SCANLIST2_PARTICIPATION << 1 | gTxVfo->SCANLIST3_PARTICIPATION << 2;
            break;

        case MENU_MEM_CH:       // the first free one
            while (v < MR_CHANNEL_LAST && RADIO_CheckValidChannel(v, false, 0))
                v++;
            break;

        case MENU_MEM_NAME:
        case MENU_DEL_CH:
            v = RADIO_FindNextChannel(gEeprom.MrChannel[gEeprom.TX_VFO], 1, false, 0);
            break;

        case MENU_1_CALL: v = gEeprom.CHAN_1_CALL; break;
        case MENU_ARS:    v = !(gEeprom.EXTRA & EXTRA_NO_ARS); break;
        case MENU_LAMP:   v = !(gEeprom.EXTRA & EXTRA_NO_LAMP); break;
        case MENU_SCAN_LAMP: v = !(gEeprom.EXTRA & EXTRA_SCAN_DARK); break;
        case MENU_START_TONE: v = !!(gEeprom.EXTRA & EXTRA_TONE_ON); break;
        case MENU_TIME:   v = (gEeprom.EXTRA & EXTRA_TIME) >> 1; break;
        case MENU_SAVE:   v = gEeprom.BATTERY_SAVE != 0; break;
        case MENU_VOX:    v = gEeprom.VOX_SWITCH ? gEeprom.VOX_LEVEL + 1 : 0; break;
        case MENU_TDR:    v = (gEeprom.DUAL_WATCH != DUAL_WATCH_OFF) + (gEeprom.CROSS_BAND_RX_TX != CROSS_BAND_OFF) * 2; break;
        case MENU_F_LOCK: v = gSetting_F_LOCK; break;
        case MENU_BATCAL: v = gBatteryCalibration[3]; break;
        case MENU_ABR:
            if (gBackLight)
                v = gBacklightTimeOriginal;
            break;

        case MENU_KEYS ... MENU_KEYS_LAST:
            for (int i = 0; i < gSubMenu_SIDEFUNCTIONS_size; i++)
                if (gSubMenu_SIDEFUNCTIONS[i].id == gEeprom.KEYS[id - MENU_KEYS])
                    v = i;
            break;
    }

    if (c && c->vals) {     // the choice that comes closest
        int best = 1000;
        for (unsigned int i = 0, n = 0; i < c->n; i++) {
            const int d = abs(c->vals[i] - v);
            if (d < best) {
                best = d;
                n    = i;
            }
            gSubMenuSelection = n;
        }
        return;
    }
    gSubMenuSelection = v;
}

uint8_t MENU_Time(void)     // in half seconds. 0: it stays
{
    static const uint8_t t[8] = {40, 60, 120, 0, 20, 40, 40, 40};
    return t[(gEeprom.EXTRA & EXTRA_TIME) >> 1];
}

static void MENU_Key_0_to_9(KEY_Code_t Key, bool bKeyPressed, bool bKeyHeld)
{
    uint8_t  Offset;
    int32_t  Min;
    int32_t  Max;
    uint16_t Value = 0;

    if (bKeyHeld || !bKeyPressed)
        return;

    gBeepToPlay = BEEP_1KHZ_60MS_OPTIONAL;

    if (UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME && edit_index >= 0)
    {   // currently editing the channel name

        if (edit_index < 10)
        {
            if (Key <= KEY_9)
            {
                edit[edit_index] = '0' + Key - KEY_0;

                if (++edit_index >= 10)
                {   // exit edit
                    gFlagAcceptSetting  = false;
                    gAskForConfirmation = 1;
                }

                gRequestDisplayScreen = DISPLAY_MENU;
            }
        }

        return;
    }

    INPUTBOX_Append(Key);

    gRequestDisplayScreen = DISPLAY_MENU;

    if (!gIsInSubMenu)
    {
        switch (gInputBoxIndex)
        {
            case 2:
                gInputBoxIndex = 0;

                Value = (gInputBox[0] * 10) + gInputBox[1];

                if (Value > 0 && Value <= gMenuListCount)
                {
                    gMenuCursor         = Value - 1;
                    gFlagRefreshSetting = true;
                    return;
                }

                if (Value <= gMenuListCount)
                    break;

                gInputBox[0]   = gInputBox[1];
                gInputBoxIndex = 1;
                [[fallthrough]];
            case 1:
                Value = gInputBox[0];
                if (Value > 0 && Value <= gMenuListCount)
                {
                    gMenuCursor         = Value - 1;
                    gFlagRefreshSetting = true;
                    return;
                }
                break;
        }

        gInputBoxIndex = 0;

        gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
        return;
    }

    if (UI_MENU_GetCurrentMenuId() == MENU_OFFSET)
    {
        uint32_t Frequency;

        if (gInputBoxIndex < 6)
        {   // invalid frequency
            return;
        }

        Frequency = StrToUL(INPUTBOX_GetAscii())*100;
        gSubMenuSelection = FREQUENCY_RoundToStep(Frequency, gTxVfo->StepFrequency);

        gInputBoxIndex = 0;
        return;
    }

    if (UI_MENU_GetCurrentMenuId() == MENU_MEM_CH ||
        UI_MENU_GetCurrentMenuId() == MENU_DEL_CH ||
        UI_MENU_GetCurrentMenuId() == MENU_1_CALL ||
        UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME)
    {   // enter 3-digit channel number

        if (gInputBoxIndex < 3)
        {
            gRequestDisplayScreen = DISPLAY_MENU;
            return;
        }

        gInputBoxIndex = 0;

        Value = ((gInputBox[0] * 100) + (gInputBox[1] * 10) + gInputBox[2]) - 1;

        if (IS_MR_CHANNEL(Value))
        {
            gSubMenuSelection = Value;
            return;
        }

        gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
        return;
    }

    if (MENU_GetLimits(UI_MENU_GetCurrentMenuId(), &Min, &Max))
    {
        gInputBoxIndex = 0;
        gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
        return;
    }

    Offset = (Max >= 100) ? 3 : (Max >= 10) ? 2 : 1;

    /*
    switch (gInputBoxIndex)
    {
        case 1:
            Value = gInputBox[0];
            break;
        case 2:
            Value = (gInputBox[0] *  10) + gInputBox[1];
            break;
        case 3:
            Value = (gInputBox[0] * 100) + (gInputBox[1] * 10) + gInputBox[2];
            break;
    }
    */

    for (uint8_t i = 0; i < gInputBoxIndex; i++) {
        Value = (Value * 10) + gInputBox[i];
    }

    if (Offset == gInputBoxIndex)
        gInputBoxIndex = 0;

    if (Value <= Max)
    {
        gSubMenuSelection = Value;
        return;
    }

    gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
}

static void MENU_Key_EXIT(bool bKeyPressed, bool bKeyHeld)
{
    if (bKeyHeld || !bKeyPressed)
        return;

    gBeepToPlay = BEEP_1KHZ_60MS_OPTIONAL;

    if (!gCssBackgroundScan)
    {
        /* Backlight related menus set full brightness. Set it back to the configured value,
           just in case we are exiting from one of them. */
        BACKLIGHT_TurnOn();

        if (gIsInSubMenu)
        {
            if (gInputBoxIndex == 0 || UI_MENU_GetCurrentMenuId() != MENU_OFFSET)
            {
                gAskForConfirmation = 0;
                gIsInSubMenu        = false;
                gInputBoxIndex      = 0;
                gFlagRefreshSetting = true;

            }
            else
                gInputBox[--gInputBoxIndex] = 10;

            // ***********************

            gRequestDisplayScreen = DISPLAY_MENU;
            return;
        }

        gRequestDisplayScreen = DISPLAY_MAIN;

        if (gEeprom.BACKLIGHT_TIME == 0) // backlight set to always off
        {
            BACKLIGHT_TurnOff();    // turn the backlight OFF
        }
    }
    else
    {
        MENU_StopCssScan();

        gRequestDisplayScreen = DISPLAY_MENU;
    }

    gPttWasReleased = true;
}

// Into the update mode without switching off: the loader looks at PTT when the radio starts anew. It has no screen of its
// own, so what is shown here last may stay. If the loader doesn't take it, the radio simply starts. Nothing transmits here
static void UpdateMode(void)
{
    UI_DisplayNotice("UPDATE MODE", "Hold PTT to start", "EXIT leaves");
    BACKLIGHT_TurnOn();
    for (unsigned int i = 0; i < 6000; i++)
    {
        SYSTEM_DelayMs(10);
        if (!GPIO_CheckBit(&GPIOC->DATA, GPIOC_PIN_PTT))
        {
            UI_DisplayNotice("UPDATE MODE", "See the computer", "");
            SYSTEM_DelayMs(200);
            NVIC_SystemReset();
        }
        if (KEYBOARD_Poll() == KEY_EXIT)
            break;
    }
    while (KEYBOARD_Poll() != KEY_INVALID)
        SYSTEM_DelayMs(20);
    gUpdateStatus  = true;
    gUpdateDisplay = true;
}

static void MENU_Key_MENU(const bool bKeyPressed, const bool bKeyHeld)
{
    if (bKeyHeld || !bKeyPressed)
        return;

    gBeepToPlay           = BEEP_1KHZ_60MS_OPTIONAL;
    gRequestDisplayScreen = DISPLAY_MENU;

    if (!gIsInSubMenu)
    {
        if (UI_MENU_GetCurrentMenuId() == MENU_VOL) {
            UpdateMode();
            return;
        }
        if (UI_MENU_GetCurrentMenuId() == MENU_MORE) {
            UI_MENU_Count(true);
            gMenuCursor++;
            gFlagRefreshSetting = true;
            return;
        }
            if (UI_MENU_GetCurrentMenuId() == MENU_DEL_CH || UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME)
                if (!RADIO_CheckValidChannel(gSubMenuSelection, false, 0))
                    return;  // invalid channel

        gAskForConfirmation = 0;
        gIsInSubMenu        = true;

//      if (UI_MENU_GetCurrentMenuId() != MENU_D_LIST)
        {
            gInputBoxIndex      = 0;
            edit_index          = -1;
        }

        return;
    }

    if (UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME)
    {
        if (edit_index < 0)
        {   // enter channel name edit mode
            if (!RADIO_CheckValidChannel(gSubMenuSelection, false, 0))
                return;

            SETTINGS_FetchChannelName(edit, gSubMenuSelection);

            // pad the channel name out with '_'
            edit_index = strlen(edit);
            while (edit_index < 10)
                edit[edit_index++] = '_';
            edit[edit_index] = 0;
            edit_index = 0;  // 'edit_index' is going to be used as the cursor position

            // make a copy so we can test for change when exiting the menu item
            memcpy(edit_original, edit, sizeof(edit_original));

            return;
        }
        else
        if (edit_index >= 0 && edit_index < 10)
        {   // editing the channel name characters

            if (++edit_index < 10)
                return; // next char

            // exit
            gFlagAcceptSetting  = false;
            gAskForConfirmation = 0;
            if (memcmp(edit_original, edit, sizeof(edit_original)) == 0) {
                // no change - drop it
                gIsInSubMenu = false;
            }
        }
    }

    // exiting the sub menu

    if (gIsInSubMenu)
    {
        if (UI_MENU_GetCurrentMenuId() == MENU_RESET  ||
            UI_MENU_GetCurrentMenuId() == MENU_MEM_CH ||
            UI_MENU_GetCurrentMenuId() == MENU_DEL_CH ||
            UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME)
        {
            switch (gAskForConfirmation)
            {
                case 0:
                    gAskForConfirmation = 1;
                    break;

                case 1:
                    gAskForConfirmation = 2;

                    UI_DisplayMenu();

                    if (UI_MENU_GetCurrentMenuId() == MENU_RESET)
                    {

                        MENU_AcceptSetting();

                            NVIC_SystemReset();
                    }

                    gFlagAcceptSetting  = true;
                    gIsInSubMenu        = false;
                    gAskForConfirmation = 0;
            }
        }
        else
        {
            gFlagAcceptSetting = true;
            gIsInSubMenu       = false;
        }
    }

    SCANNER_Stop();

    gInputBoxIndex = 0;
}

static void MENU_Key_STAR(const bool bKeyPressed, const bool bKeyHeld)
{
    if (bKeyHeld || !bKeyPressed)
        return;

    gBeepToPlay = BEEP_1KHZ_60MS_OPTIONAL;

    if (UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME && edit_index >= 0)
    {   // currently editing the channel name

        if (edit_index < 10)
        {
            edit[edit_index] = '-';

            if (++edit_index >= 10)
            {   // exit edit
                gFlagAcceptSetting  = false;
                gAskForConfirmation = 1;
            }

            gRequestDisplayScreen = DISPLAY_MENU;
        }

        return;
    }

    RADIO_SelectVfos();

        if (!IS_NOAA_CHANNEL(gRxVfo->CHANNEL_SAVE) && gRxVfo->Modulation == MODULATION_FM)
    {
        if (UI_MENU_GetCurrentMenuId() == MENU_R_TONE && gIsInSubMenu)
        {   // scan CTCSS or DCS to find the tone/code of the incoming signal
            if (!SCANNER_IsScanning())
                MENU_StartCssScan();
            else
                MENU_StopCssScan();
        }

        gPttWasReleased = true;
        return;
    }

    gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
}

static void MENU_Key_UP_DOWN(bool bKeyPressed, bool bKeyHeld, int8_t Direction)
{
    uint8_t Channel;

    if (UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME && gIsInSubMenu && edit_index >= 0)
    {   // change the character
        if (bKeyPressed && edit_index < 10 && Direction != 0)
        {
            const char   unwanted[] = "$%&!\"':;?^`|{}";
            char         c          = edit[edit_index] + Direction;
            unsigned int i          = 0;
            while (i < sizeof(unwanted) && c >= 32 && c <= 126)
            {
                if (c == unwanted[i++])
                {   // choose next character
                    c += Direction;
                    i = 0;
                }
            }
            edit[edit_index] = (c < 32) ? 126 : (c > 126) ? 32 : c;

            gRequestDisplayScreen = DISPLAY_MENU;
        }
        return;
    }

    if (!bKeyHeld)
    {
        if (!bKeyPressed)
            return;

        gBeepToPlay = BEEP_1KHZ_60MS_OPTIONAL;

        gInputBoxIndex = 0;
    }
    else
    if (!bKeyPressed)
        return;

    if (SCANNER_IsScanning()) {
        return;
    }

    if (!gIsInSubMenu)
    {
        gMenuCursor = NUMBER_AddWithWraparound(gMenuCursor, -Direction, 0, gMenuListCount - 1);

        gFlagRefreshSetting = true;

        gRequestDisplayScreen = DISPLAY_MENU;

        if (UI_MENU_GetCurrentMenuId() != MENU_ABR
            && UI_MENU_GetCurrentMenuId() != MENU_ABR_MIN
            && UI_MENU_GetCurrentMenuId() != MENU_ABR_MAX
            && gEeprom.BACKLIGHT_TIME == 0) // backlight always off and not in the backlight menu
        {
            BACKLIGHT_TurnOff();
        }

        return;
    }

    if (UI_MENU_GetCurrentMenuId() == MENU_OFFSET)
    {
        int32_t Offset = (Direction * gTxVfo->StepFrequency) + gSubMenuSelection;
        if (Offset < 99999990)
        {
            if (Offset < 0)
                Offset = 99999990;
        }
        else
            Offset = 0;

        gSubMenuSelection     = FREQUENCY_RoundToStep(Offset, gTxVfo->StepFrequency);
        gRequestDisplayScreen = DISPLAY_MENU;
        return;
    }

    switch (UI_MENU_GetCurrentMenuId())
    {
        case MENU_DEL_CH:
        case MENU_1_CALL:
        case MENU_MEM_NAME:
            break;

        default:
            MENU_ClampSelection(Direction);
            gRequestDisplayScreen = DISPLAY_MENU;
            return;
    }

    Channel = RADIO_FindNextChannel(gSubMenuSelection + Direction, Direction, false, 0);
    if (Channel != 0xFF)
        gSubMenuSelection = Channel;

    gRequestDisplayScreen = DISPLAY_MENU;
}

void MENU_ProcessKeys(KEY_Code_t Key, bool bKeyPressed, bool bKeyHeld)
{
    switch (Key)
    {
        case KEY_0:
        case KEY_1:
        case KEY_2:
        case KEY_3:
        case KEY_4:
        case KEY_5:
        case KEY_6:
        case KEY_7:
        case KEY_8:
        case KEY_9:
            MENU_Key_0_to_9(Key, bKeyPressed, bKeyHeld);
            break;
        case KEY_MENU:
            MENU_Key_MENU(bKeyPressed, bKeyHeld);
            break;
        case KEY_UP:
            MENU_Key_UP_DOWN(bKeyPressed, bKeyHeld,  1);
            break;
        case KEY_DOWN:
            MENU_Key_UP_DOWN(bKeyPressed, bKeyHeld, -1);
            break;
        case KEY_EXIT:
            MENU_Key_EXIT(bKeyPressed, bKeyHeld);
            break;
        case KEY_STAR:
            MENU_Key_STAR(bKeyPressed, bKeyHeld);
            break;
        case KEY_F:
            if (UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME && edit_index >= 0)
            {   // currently editing the channel name
                if (!bKeyHeld && bKeyPressed)
                {
                    gBeepToPlay = BEEP_1KHZ_60MS_OPTIONAL;
                    if (edit_index < 10)
                    {
                        edit[edit_index] = ' ';
                        if (++edit_index >= 10)
                        {   // exit edit
                            gFlagAcceptSetting  = false;
                            gAskForConfirmation = 1;
                        }
                        gRequestDisplayScreen = DISPLAY_MENU;
                    }
                }
                break;
            }

            GENERIC_Key_F(bKeyPressed, bKeyHeld);
            break;
        case KEY_PTT:
            GENERIC_Key_PTT(bKeyPressed);
            break;
        default:
            if (!bKeyHeld && bKeyPressed)
                gBeepToPlay = BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL;
            break;
    }

    if (gScreenToDisplay == DISPLAY_MENU)
    {
        if (UI_MENU_GetCurrentMenuId() == MENU_VOL ||
            UI_MENU_GetCurrentMenuId() == MENU_BATCAL)
        {
            gMenuCountdown = menu_timeout_long_500ms;
        }
        else
        {
            gMenuCountdown = MENU_Time();
        }
    }
}
