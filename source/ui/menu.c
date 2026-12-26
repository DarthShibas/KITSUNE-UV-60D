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
#ifdef ENABLE_FEAT_F4HWN
    #include "../version.h"
#endif
#include "helper.h"
#include "inputbox.h"
#include "menu.h"
#include "ui.h"


// The names, one after the other, and what each one is
static const char menuNames[] =
    "Squelch\0"
    "Step\0"
    "Power\0"
    "Bandwidth\0"
    "Mode\0"
    "RX CTCSS\0"
    "RX DCS\0"
    "TX CTCSS\0"
    "TX DCS\0"
    "Repeater shift\0"
    "Shift offset\0"
    "Save to channel\0"
    "Channel name\0"
    "Delete channel\0"
    "TX lock\0"
    "Compander\0"
    "In zone 1\0"
    "In zone 2\0"
    "In zone 3\0"
    "Zone\0"
    "Zone 1 first\0"
    "Zone 2 first\0"
    "Zone 3 first\0"
    "Scan resumes\0"
    "Dual watch\0"
    "Weather alert\0"
    "Call channel\0"
    "Busy lock\0"
    "Quiet tail\0"
    "Repeater tail\0"
    "TX time limit\0"
    "Time limit alert\0"
    "End of TX alert\0"
    "User power\0"
    "PTT mode\0"
    "VOX\0"
    "Microphone\0"
    "Mic level bar\0"
    "Roger beep\0"
    "DTMF up code\0"
    "DTMF down code\0"
    "DTMF PTT ID\0"
    "DTMF sidetone\0"
    "DTMF delay\0"
    "DTMF decoder\0"
    "Light\0"
    "Brightness\0"
    "Standby light\0"
    "Light on TX RX\0"
    "Contrast\0"
    "Invert screen\0"
    "Signal meter\0"
    "Digits\0"
    "RX TX timer\0"
    "Channels show\0"
    "Start picture\0"
    "Battery text\0"
    "Key beep\0"
    "Battery saver\0"
    "Switch off\0"
    "Narrow width\0"
    "Key lock\0"
    "Lock covers\0"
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
    "About\0"
    "TX plan\0"
    "350-400 MHz\0"
    "Battery adjust\0"
    "Battery type\0"
    "Reset\0"
    "";
static const uint8_t menuIds[] = {
    MENU_SQL,
    MENU_STEP,
    MENU_TXP,
    MENU_W_N,
    MENU_AM,
    MENU_R_CTCS,
    MENU_R_DCS,
    MENU_T_CTCS,
    MENU_T_DCS,
    MENU_SFT_D,
    MENU_OFFSET,
    MENU_MEM_CH,
    MENU_MEM_NAME,
    MENU_DEL_CH,
    MENU_TX_LOCK,
    MENU_COMPAND,
    MENU_S_ADD1,
    MENU_S_ADD2,
    MENU_S_ADD3,
    MENU_S_LIST,
    MENU_SLIST1,
    MENU_SLIST2,
    MENU_SLIST3,
    MENU_SC_REV,
    MENU_TDR,
    MENU_NOAA_S,
    MENU_1_CALL,
    MENU_BCL,
    MENU_STE,
    MENU_RP_STE,
    MENU_TOT,
    MENU_SET_TOT,
    MENU_SET_EOT,
    MENU_SET_PWR,
    MENU_SET_PTT,
    MENU_VOX,
    MENU_MIC,
    MENU_MIC_BAR,
    MENU_ROGER,
    MENU_UPCODE,
    MENU_DWCODE,
    MENU_PTT_ID,
    MENU_D_ST,
    MENU_D_PRE,
    MENU_D_LIVE_DEC,
    MENU_ABR,
    MENU_ABR_MAX,
    MENU_ABR_MIN,
    MENU_ABR_ON_TX_RX,
    MENU_SET_CTR,
    MENU_SET_INV,
    MENU_SET_MET,
    MENU_SET_GUI,
    MENU_SET_TMR,
    MENU_MDF,
    MENU_PONMSG,
    MENU_BAT_TXT,
    MENU_BEEP,
    MENU_SAVE,
    MENU_SET_OFF,
    MENU_SET_NFM,
    MENU_AUTOLK,
    MENU_SET_LCK,
    MENU_F1SHRT,
    MENU_F1LONG,
    MENU_F2SHRT,
    MENU_F2LONG,
    MENU_MLONG,
    MENU_MLONG + 1,
    MENU_MLONG + 2,
    MENU_MLONG + 3,
    MENU_MLONG + 4,
    MENU_MLONG + 5,
    MENU_MLONG + 6,
    MENU_MLONG + 7,
    MENU_MLONG + 8,
    MENU_MLONG + 9,
    MENU_MLONG + 10,
    MENU_MLONG + 11,
    MENU_MLONG + 12,
    MENU_MLONG + 13,
    MENU_MLONG + 14,
    MENU_VOL,
    MENU_F_LOCK,
    MENU_350EN,
    MENU_BATCAL,
    MENU_BATTYP,
    MENU_RESET,
};

static const char *menuName(unsigned int i)
{
    const char *s = menuNames;
    while (i--)
        s += strlen(s) + 1;
    return s;
}

const uint8_t FIRST_HIDDEN_MENU_ITEM = MENU_F_LOCK;

const char gSubMenu_TXP[][6] =
{
    "USER",
    "LOW 1",
    "LOW 2",
    "LOW 3",
    "LOW 4",
    "LOW 5",
    "MID",
    "HIGH"
};

const char gSubMenu_SFT_D[][4] =
{
    "OFF",
    "+",
    "-"
};

const char gSubMenu_W_N[][7] =
{
    "WIDE",
    "NARROW"
};

const char gSubMenu_OFF_ON[][4] =
{
    "OFF",
    "ON"
};

const char gSubMenu_NA[4] =
{
    "N/A"
};

const char* const gSubMenu_RXMode[] =
{
    "OFF",       // TX and RX on main only
    "ON, ANSWER\nWHERE HEARD", // Watch both and respond
    "CROSS BAND",      // TX on main, RX on secondary
    "ON, TX ON\nMAIN SIDE"  // always TX on main, but RX on both
};

#ifdef ENABLE_VOICE
    const char gSubMenu_VOICE[][4] =
    {
        "OFF",
        "CHI",
        "ENG"
    };
#endif

const char* const gSubMenu_MDF[] =
{
    "FREQ",
    "NUMBER",
    "NAME",
    "NAME + FREQ"
};

#ifdef ENABLE_ALARM
    const char gSubMenu_AL_MOD[][5] =
    {
        "SITE",
        "TONE"
    };
#endif

#ifdef ENABLE_DTMF_CALLING
const char gSubMenu_D_RSP[][11] =
{
    "DO\nNOTHING",
    "RING",
    "REPLY",
    "BOTH"
};
#endif

const char* const gSubMenu_PTT_ID[] =
{
    "OFF",
    "UP CODE",
    "DOWN CODE",
    "UP+DOWN CODE",
    "APOLLO BEEPS"
};

const char gSubMenu_PONMSG[][8] =
{
#ifdef ENABLE_FEAT_F4HWN
    "ALL",
    "SOUND",
#else
    "FULL",
#endif
    "MESSAGE",
    "VOLTAGE",
    "NONE"
};

const char gSubMenu_ROGER[][6] =
{
    "OFF",
    "ROGER",
    "MDC"
};

const char gSubMenu_RESET[][4] =
{
    "VFO",
    "ALL"
};

const char * const gSubMenu_F_LOCK[] =
{
    "US HAM\nAND GMRS",
    "US HAM\n144 AND 420",
#ifdef ENABLE_FEAT_F4HWN_CA
    "CA HAM\n144-148\n430-450",
#endif
    "EU HAM\n144 AND 430",
    "GB HAM\n144 AND 430",
    "137-174\n400-430",
    "137-174\n400-438",
#ifdef ENABLE_FEAT_F4HWN_PMR
    "PMR 446",
#endif
#ifdef ENABLE_FEAT_F4HWN_GMRS_FRS_MURS
    "GMRS\nFRS\nMURS",
#endif
    "TX OFF",
    "ALL",
};

const char gSubMenu_RX_TX[][6] =
{
    "OFF",
    "TX",
    "RX",
    "TX/RX"
};

const char gSubMenu_BAT_TXT[][8] =
{
    "NONE",
    "VOLTAGE",
    "PERCENT"
};

const char gSubMenu_BATTYP[][9] =
{
    "1600mAh",
    "2200mAh",
    "3500mAh"
};

#ifndef ENABLE_FEAT_F4HWN
const char gSubMenu_SCRAMBLER[][7] =
{
    "OFF",
    "2600Hz",
    "2700Hz",
    "2800Hz",
    "2900Hz",
    "3000Hz",
    "3100Hz",
    "3200Hz",
    "3300Hz",
    "3400Hz",
    "3500Hz"
};
#endif

#ifdef ENABLE_FEAT_F4HWN
    const char gSubMenu_SET_PWR[][6] =
    {
        "< 20m",
        "125m",
        "250m",
        "500m",
        "1",
        "2",
        "5"
    };

    const char gSubMenu_SET_PTT[][8] =
    {
        "CLASSIC",
        "ONEPUSH"
    };

    const char gSubMenu_SET_TOT[][7] =  // Use by SET_EOT too
    {
        "OFF",
        "SOUND",
        "VISUAL",
        "ALL"
    };

    const char gSubMenu_SET_LCK[][9] =
    {
        "KEYS",
        "KEYS+PTT"
    };

    const char gSubMenu_SET_MET[][8] =
    {
        "TINY",
        "CLASSIC"
    };

    #ifdef ENABLE_FEAT_F4HWN_NARROWER
        const char gSubMenu_SET_NFM[][9] =
        {
            "NARROW",
            "NARROWER"
        };
    #endif

    #ifdef ENABLE_FEAT_F4HWN_RESCUE_OPS
        const char gSubMenu_SET_KEY[][9] =
        {
            "KEY_MENU",
            "KEY_UP",
            "KEY_DOWN",
            "KEY_EXIT",
            "KEY_STAR"
        };
    #endif
#endif

const t_sidefunction gSubMenu_SIDEFUNCTIONS[] =
{
    {"NONE",            ACTION_OPT_NONE},
#ifdef ENABLE_FLASHLIGHT
    {"FLASHLIGHT",    ACTION_OPT_FLASHLIGHT},
#endif
    {"POWER",           ACTION_OPT_POWER},
    {"MONITOR",         ACTION_OPT_MONITOR},
    {"SCAN",            ACTION_OPT_SCAN},
#ifdef ENABLE_VOX
    {"VOX",             ACTION_OPT_VOX},
#endif
#ifdef ENABLE_ALARM
    {"ALARM",           ACTION_OPT_ALARM},
#endif
#ifdef ENABLE_FMRADIO
    {"FM RADIO",        ACTION_OPT_FM},
#endif
#ifdef ENABLE_TX1750
    {"1750Hz",          ACTION_OPT_1750},
#endif
#ifdef ENABLE_REGA
    {"REGA\nALARM",     ACTION_OPT_REGA_ALARM},
    {"REGA\nTEST",      ACTION_OPT_REGA_TEST},
#endif
    {"KEY LOCK",    ACTION_OPT_KEYLOCK},
    {"SWITCH A/B",    ACTION_OPT_A_B},
    {"CHANNEL/VFO",        ACTION_OPT_VFO_MR},
    {"MODE",            ACTION_OPT_SWITCH_DEMODUL},
    {"SPECTRUM",        ACTION_OPT_SPECTRUM},
    {"CHANNEL LIST",    ACTION_OPT_CHANNELS},
    {"ZONES",           ACTION_OPT_ZONES},
    {"IN ZONES",        ACTION_OPT_IN_ZONES},
    {"COPY FREQ",       ACTION_OPT_COPY},
    {"FIND TONE",       ACTION_OPT_TONE},
    {"WEATHER",         ACTION_OPT_WEATHER},
    {"REVERSE",         ACTION_OPT_REVERSE},
    {"CALL CHANNEL",    ACTION_OPT_CALL},
    {"BAND",            ACTION_OPT_BAND},
    {"DTMF CODE",       ACTION_OPT_DTMF},
    {"LIGHT",           ACTION_OPT_BACKLIGHT},
#ifdef ENABLE_BLMIN_TMP_OFF
    {"BLMIN\nTMP OFF",  ACTION_OPT_BLMIN_TMP_OFF},      //BackLight Minimum Temporay OFF
#endif
#ifdef ENABLE_FEAT_F4HWN
    {"DUAL WATCH",        ACTION_OPT_RXMODE},
    {"ONE SIDE",       ACTION_OPT_MAINONLY},
    {"PTT MODE",             ACTION_OPT_PTT},
    {"WIDE/NARROW",    ACTION_OPT_WN},
    #if !defined(ENABLE_SPECTRUM) || !defined(ENABLE_FMRADIO)
    {"MUTE",            ACTION_OPT_MUTE},
    #endif
    #ifdef ENABLE_FEAT_F4HWN_RESCUE_OPS
        {"POWER\nHIGH",    ACTION_OPT_POWER_HIGH},
        {"REMOVE\nOFFSET",  ACTION_OPT_REMOVE_OFFSET},
    #endif
#endif
};

const uint8_t gSubMenu_SIDEFUNCTIONS_size = ARRAY_SIZE(gSubMenu_SIDEFUNCTIONS);

bool    gIsInSubMenu;
uint8_t gMenuCursor;
int UI_MENU_GetCurrentMenuId() { return menuIds[gMenuCursor]; }

uint8_t UI_MENU_GetMenuIdx(uint8_t id)
{
    uint8_t i = 0;
    while (menuIds[i] != id && i < ARRAY_SIZE(menuIds) - 1)
        i++;
    return i;
}

void UI_MENU_Count(void)    // the last items only show after switching on with PTT and side key 1 held
{
    gMenuListCount = gF_LOCK ? ARRAY_SIZE(menuIds) : UI_MENU_GetMenuIdx(FIRST_HIDDEN_MENU_ITEM);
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
    UI_PrintStringSmallNormal(menuName(i), 1, 0, line);
    if (!chosen)
        return;
    sprintf(n, "%2u", i + 1);
    UI_PrintStringSmallNormal(n, 113, 0, line);
    for (i = 0; i < 128; i++)
        gFrameBuffer[line][i] ^= 0x7F;
}

void UI_DisplayMenu(void)
{
    // Browsing: three names and the value below them. Changing: one name, the rest of the screen is the value
    const unsigned int top = gIsInSubMenu ? 1 : 3, rows = 7 - top;
    const uint8_t id = UI_MENU_GetCurrentMenuId();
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

    switch (UI_MENU_GetCurrentMenuId())
    {
        case MENU_SQL:
            sprintf(String, "%d", gSubMenuSelection);
            break;

        case MENU_MIC:
            {   // display the mic gain in actual dB rather than just an index number
                const uint8_t mic = gMicGain_dB2[gSubMenuSelection];
                sprintf(String, "+%u.%01udB", mic / 2, mic % 2);
            }
            break;

        case MENU_MIC_BAR:
            #ifdef ENABLE_AUDIO_BAR
                strcpy(String, gSubMenu_OFF_ON[gSubMenuSelection]);
            #else
                strcpy(String, gSubMenu_NA);
            #endif
            break;

        case MENU_STEP: {
            uint16_t step = gStepFrequencyTable[FREQUENCY_GetStepIdxFromSortedIdx(gSubMenuSelection)];
            sprintf(String, "%d.%02ukHz", step / 100, step % 100);
            break;
        }

        case MENU_TXP:
            if(gSubMenuSelection == 0)
            {
                strcpy(String, gSubMenu_TXP[gSubMenuSelection]);
            }
            else
            {
                sprintf(String, "%s\n%sW", gSubMenu_TXP[gSubMenuSelection], gSubMenu_SET_PWR[gSubMenuSelection - 1]);
            }
            break;

        case MENU_R_DCS:
        case MENU_T_DCS:
            if (gSubMenuSelection == 0)
                strcpy(String, gSubMenu_OFF_ON[0]);
            else if (gSubMenuSelection < 105)
                sprintf(String, "D%03oN", DCS_Options[gSubMenuSelection -   1]);
            else
                sprintf(String, "D%03oI", DCS_Options[gSubMenuSelection - 105]);
            break;

        case MENU_R_CTCS:
        case MENU_T_CTCS:
        {
            if (gSubMenuSelection == 0)
                strcpy(String, gSubMenu_OFF_ON[0]);
            else
                sprintf(String, "%u.%uHz", CTCSS_Options[gSubMenuSelection - 1] / 10, CTCSS_Options[gSubMenuSelection - 1] % 10);
            break;
        }

        case MENU_SFT_D:
            strcpy(String, gSubMenu_SFT_D[gSubMenuSelection]);
            break;

        case MENU_OFFSET:
            if (!gIsInSubMenu || gInputBoxIndex == 0)
                sprintf(String, "%u.%05u\nMHz", gSubMenuSelection / 100000, gSubMenuSelection % 100000);
            else
            {
                const char * ascii = INPUTBOX_GetAscii();
                sprintf(String, "%.3s.%.3s\nMHz", ascii, ascii + 3);
            }
            break;

        case MENU_W_N:
            strcpy(String, gSubMenu_W_N[gSubMenuSelection]);
            break;

#ifndef ENABLE_FEAT_F4HWN
        case MENU_SCR:
            strcpy(String, gSubMenu_SCRAMBLER[gSubMenuSelection]);
            #if 1
                if (gSubMenuSelection > 0 && gSetting_ScrambleEnable)
                    BK4819_EnableScramble(gSubMenuSelection - 1);
                else
                    BK4819_DisableScramble();
            #endif
            break;
#endif

        case MENU_VOX:
            #ifdef ENABLE_VOX
                sprintf(String, gSubMenuSelection == 0 ? gSubMenu_OFF_ON[0] : "%u", gSubMenuSelection);
            #else
                strcpy(String, gSubMenu_NA);
            #endif
            break;

        case MENU_ABR:
            if(gSubMenuSelection == 0)
            {
                strcpy(String, gSubMenu_OFF_ON[0]);
            }
            else if(gSubMenuSelection < 61)
            {
                sprintf(String, "%02dm:%02ds", (((gSubMenuSelection) * 5) / 60), (((gSubMenuSelection) * 5) % 60));
            }
            else
            {
                strcpy(String, "ON");
            }

            // Obsolete ???
            //if(BACKLIGHT_GetBrightness() < 4)
            //    BACKLIGHT_SetBrightness(4);
            break;

        case MENU_ABR_MIN:
        case MENU_ABR_MAX:
            sprintf(String, "%d", gSubMenuSelection);
            if(gIsInSubMenu)
                BACKLIGHT_SetBrightness(gSubMenuSelection);
            // Obsolete ???
            //else if(BACKLIGHT_GetBrightness() < 4)
            //    BACKLIGHT_SetBrightness(4);
            break;

        case MENU_AM:
            strcpy(String, gModulationStr[gSubMenuSelection]);
            break;

        case MENU_AUTOLK:
            if (gSubMenuSelection == 0)
                strcpy(String, gSubMenu_OFF_ON[0]);
            else
            {
                sprintf(String, "%02dm:%02ds", ((gSubMenuSelection * 15) / 60), ((gSubMenuSelection * 15) % 60));
            }
            break;

        case MENU_COMPAND:
        case MENU_ABR_ON_TX_RX:
            strcpy(String, gSubMenu_RX_TX[gSubMenuSelection]);
            break;

        #ifndef ENABLE_FEAT_F4HWN
            #ifdef ENABLE_AM_FIX
                case MENU_AM_FIX:
            #endif
        #endif
        case MENU_BCL:
        case MENU_BEEP:
        case MENU_S_ADD1:
        case MENU_S_ADD2:
        case MENU_S_ADD3:
        case MENU_STE:
        case MENU_D_ST:
#ifdef ENABLE_DTMF_CALLING
        case MENU_D_DCD:
#endif
        case MENU_D_LIVE_DEC:
        #ifdef ENABLE_NOAA
            case MENU_NOAA_S:
        #endif
#ifndef ENABLE_FEAT_F4HWN
        case MENU_350TX:
        case MENU_200TX:
        case MENU_500TX:
#endif
        case MENU_350EN:
#ifndef ENABLE_FEAT_F4HWN
        case MENU_SCREN:
#endif
#ifdef ENABLE_FEAT_F4HWN
        case MENU_SET_TMR:
#endif
            strcpy(String, gSubMenu_OFF_ON[gSubMenuSelection]);
            break;

        case MENU_SLIST1:
        case MENU_SLIST2:
        case MENU_SLIST3:
            if (!IS_MR_CHANNEL(gSubMenuSelection)) {
                strcpy(String, "EMPTY");
                break;
            }
            [[fallthrough]];
        case MENU_MEM_CH:
        case MENU_1_CALL:
        case MENU_DEL_CH:
        case MENU_MEM_NAME:
        {
            const bool valid = RADIO_CheckValidChannel(gSubMenuSelection, false, 0);
            char      *p = String;

            if (gAskForConfirmation)
                p += sprintf(p, gAskForConfirmation == 1 ? "SURE?" : "WAIT!");
            else
                p += sprintf(p, valid ? "CH-%03u" : "%03u", gSubMenuSelection + 1);
            *p++ = '\n';

            if (!gIsInSubMenu)
                edit_index = -1;
            if (id == MENU_MEM_NAME && edit_index >= 0) {
                sprintf(p, "%s\n", edit);       // the third line is the cursor's
                if (edit_index < 10)
                    UI_PrintString("^", 24 + 8 * edit_index, 0, 5, 8);
                break;
            }
            SETTINGS_FetchChannelName(p, gSubMenuSelection);
            if (!*p)
                strcpy(p, "--");
            p += strlen(p);
            if (id >= MENU_SLIST1 && id <= MENU_SLIST3) {
                i = id - MENU_SLIST1;
                if (gEeprom.SCAN_LIST_ENABLED[i])
                    sprintf(p, "\nFIRST %u %u", (uint8_t)(gEeprom.SCANLIST_PRIORITY_CH1[i] + 1), (uint8_t)(gEeprom.SCANLIST_PRIORITY_CH2[i] + 1));
            } else if (valid) {
                const uint32_t frequency = SETTINGS_FetchChannelFrequency(gSubMenuSelection);
                sprintf(p, "\n%u.%05u", frequency / 100000, frequency % 100000);
            }
            break;
        }

        case MENU_SAVE:
            sprintf(String, gSubMenuSelection == 0 ? gSubMenu_OFF_ON[0] : "1:%u", gSubMenuSelection);
            break;

        case MENU_TDR:
            strcpy(String, gSubMenu_RXMode[gSubMenuSelection]);
            break;

        case MENU_TOT:
            sprintf(String, "%02dm:%02ds", (((gSubMenuSelection + 1) * 5) / 60), (((gSubMenuSelection + 1) * 5) % 60));
            break;

        #ifdef ENABLE_VOICE
            case MENU_VOICE:
                strcpy(String, gSubMenu_VOICE[gSubMenuSelection]);
                break;
        #endif

        case MENU_SC_REV:
            if(gSubMenuSelection == 0)
            {
                strcpy(String, "STAY THERE");
            }
            else if(gSubMenuSelection < 81)
            {
                sprintf(String, "%d.%02ds AFTER\nTHE SIGNAL", gSubMenuSelection / 4, gSubMenuSelection % 4 * 25);
            }
            else
            {
                sprintf(String, "AFTER %d:%02d", (((gSubMenuSelection - 80) * 5) / 60), (((gSubMenuSelection - 80) * 5) % 60));
            }
            break;

        case MENU_MDF:
            strcpy(String, gSubMenu_MDF[gSubMenuSelection]);
            break;

        case MENU_RP_STE:
            sprintf(String, gSubMenuSelection == 0 ? gSubMenu_OFF_ON[0] : "%u00 ms", gSubMenuSelection);
            break;

        case MENU_S_LIST:
            if (gSubMenuSelection == 0)
                strcpy(String, "ALL\nCHANNELS");
            else if (gSubMenuSelection < 4)
                sprintf(String, "ZONE %u", gSubMenuSelection);
            else
                strcpy(String, gSubMenuSelection == 4 ? "ZONES\n1, 2 AND 3" : "CHANNELS\nIN NO ZONE");
            break;

        #ifdef ENABLE_ALARM
            case MENU_AL_MOD:
                sprintf(String, gSubMenu_AL_MOD[gSubMenuSelection]);
                break;
        #endif

#ifdef ENABLE_DTMF_CALLING
        case MENU_ANI_ID:
            strcpy(String, gEeprom.ANI_DTMF_ID);
            break;
#endif
        case MENU_UPCODE:
            sprintf(String, "%.16s", gEeprom.DTMF_UP_CODE);
            break;

        case MENU_DWCODE:
            sprintf(String, "%.16s", gEeprom.DTMF_DOWN_CODE);
            break;

#ifdef ENABLE_DTMF_CALLING
        case MENU_D_RSP:
            strcpy(String, gSubMenu_D_RSP[gSubMenuSelection]);
            break;

        case MENU_D_HOLD:
            sprintf(String, "%ds", gSubMenuSelection);
            break;
#endif
        case MENU_D_PRE:
            sprintf(String, "%d0 ms", gSubMenuSelection);
            break;

        case MENU_PTT_ID:
            strcpy(String, gSubMenu_PTT_ID[gSubMenuSelection]);
            break;

        case MENU_BAT_TXT:
            strcpy(String, gSubMenu_BAT_TXT[gSubMenuSelection]);
            break;

#ifdef ENABLE_DTMF_CALLING
        case MENU_D_LIST:
            gIsDtmfContactValid = DTMF_GetContact((int)gSubMenuSelection - 1, Contact);
            if (!gIsDtmfContactValid)
                strcpy(String, "NULL");
            else
                memcpy(String, Contact, 8);
            break;
#endif

        case MENU_PONMSG:
            strcpy(String, gSubMenu_PONMSG[gSubMenuSelection]);
            break;

        case MENU_ROGER:
            strcpy(String, gSubMenu_ROGER[gSubMenuSelection]);
            break;

        case MENU_VOL:
            sprintf(String, "%s\nUV60D\n%u.%02uV %u%%", Version,
                gBatteryVoltageAverage / 100, gBatteryVoltageAverage % 100,
                BATTERY_VoltsToPercent(gBatteryVoltageAverage));
            break;

        case MENU_RESET:
            sprintf(String, gAskForConfirmation ? "%s\nSURE?" : "%s", gSubMenu_RESET[gSubMenuSelection]);
            break;

        case MENU_F_LOCK:
#ifdef ENABLE_FEAT_F4HWN
            if(!gIsInSubMenu && gUnlockAllTxConfCnt>0 && gUnlockAllTxConfCnt<3)
#else
            if(!gIsInSubMenu && gUnlockAllTxConfCnt>0 && gUnlockAllTxConfCnt<10)
#endif
                strcpy(String, "PRESS MENU\nAGAIN");
            else
                strcpy(String, gSubMenu_F_LOCK[gSubMenuSelection]);
            break;

        #ifdef ENABLE_F_CAL_MENU
            case MENU_F_CALI:
                {
                    const uint32_t value   = 22656 + gSubMenuSelection;
                    const uint32_t xtal_Hz = (0x4f0000u + value) * 5;

                    writeXtalFreqCal(gSubMenuSelection, false);

                    sprintf(String, "%d\n%u.%06u\nMHz",
                        gSubMenuSelection,
                        xtal_Hz / 1000000, xtal_Hz % 1000000);
                }
                break;
        #endif

        case MENU_BATCAL:
        {
            const uint16_t vol = (uint32_t)gBatteryVoltageAverage * gBatteryCalibration[3] / gSubMenuSelection;
            sprintf(String, "%u.%02uV\n%u", vol / 100, vol % 100, gSubMenuSelection);
            break;
        }

        case MENU_BATTYP:
            strcpy(String, gSubMenu_BATTYP[gSubMenuSelection]);
            break;

        case MENU_F1SHRT ... MENU_KEYS_LAST:
            strcpy(String, gSubMenu_SIDEFUNCTIONS[gSubMenuSelection].name);
            break;

#ifdef ENABLE_FEAT_F4HWN_SLEEP
        case MENU_SET_OFF:
            if(gSubMenuSelection == 0)
            {
                strcpy(String, gSubMenu_OFF_ON[0]);
            }
            else if(gSubMenuSelection < 121)
            {
                sprintf(String, "%dh:%02dm", (gSubMenuSelection / 60), (gSubMenuSelection % 60));
            }
            break;
#endif

#ifdef ENABLE_FEAT_F4HWN
        case MENU_SET_PWR:
            sprintf(String, "%s\n%sW", gSubMenu_TXP[gSubMenuSelection + 1], gSubMenu_SET_PWR[gSubMenuSelection]);
            break;
    
        case MENU_SET_PTT:
            strcpy(String, gSubMenu_SET_PTT[gSubMenuSelection]);
            break;

        case MENU_SET_TOT:
        case MENU_SET_EOT:
            strcpy(String, gSubMenu_SET_TOT[gSubMenuSelection]); // Same as SET_TOT
            break;

        case MENU_SET_CTR:
            #ifdef ENABLE_FEAT_F4HWN_CTR
                sprintf(String, "%d", gSubMenuSelection);
                gSetting_set_ctr = gSubMenuSelection;
                ST7565_ContrastAndInv();
            #else
                strcpy(String, gSubMenu_NA);
            #endif
            break;

        case MENU_SET_INV:
            #ifdef ENABLE_FEAT_F4HWN_INV
                strcpy(String, gSubMenu_OFF_ON[gSubMenuSelection]);
                ST7565_ContrastAndInv();
            #else
                strcpy(String, gSubMenu_NA);
            #endif
            break;

        case MENU_TX_LOCK:
            if (gTxVfo->TX_LOCK && RADIO_TxAllowed(gTxVfo))
            {
                strcpy(String, "TX ALLOWED");
            }
            else
            {
                strcpy(String, gSubMenu_OFF_ON[gSubMenuSelection]);
            }
            break;

        case MENU_SET_LCK:
            strcpy(String, gSubMenu_SET_LCK[gSubMenuSelection]);
            break;

        case MENU_SET_MET:
        case MENU_SET_GUI:
            strcpy(String, gSubMenu_SET_MET[gSubMenuSelection]); // Same as SET_MET
            break;

        #ifdef ENABLE_FEAT_F4HWN_NARROWER
            case MENU_SET_NFM:
                strcpy(String, gSubMenu_SET_NFM[gSubMenuSelection]);
                break;
        #endif

        #ifdef ENABLE_FEAT_F4HWN_VOL
            case MENU_SET_VOL:
                if(gSubMenuSelection == 0)
                {
                    strcpy(String, gSubMenu_OFF_ON[0]);
                }
                else if(gSubMenuSelection < 64)
                {
                    sprintf(String, "%02u", gSubMenuSelection);
                }
                gEeprom.VOLUME_GAIN = gSubMenuSelection;
                BK4819_WriteRegister(BK4819_REG_48,
                    (11u << 12)                |     // ??? .. 0 ~ 15, doesn't seem to make any difference
                    ( 0u << 10)                |     // AF Rx Gain-1
                    (gEeprom.VOLUME_GAIN << 4) |     // AF Rx Gain-2
                    (gEeprom.DAC_GAIN    << 0));     // AF DAC Gain (after Gain-1 and Gain-2)
                break;
        #endif

        #ifdef ENABLE_FEAT_F4HWN_RESCUE_OPS
            case MENU_SET_KEY:
                strcpy(String, gSubMenu_SET_KEY[gSubMenuSelection]);
                break;                
        #endif
#endif

    }

    if (gCssBackgroundScan && (id == MENU_R_CTCS || id == MENU_R_DCS))
        strcat(String, "\nSCAN");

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
