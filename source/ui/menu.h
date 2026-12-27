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

#ifndef UI_MENU_H
#define UI_MENU_H

#include <stdbool.h>
#include <stdint.h>

#include "audio.h"     // VOICE_ID_t
#include "settings.h"

// What an item is for. The order on the screen is in ui/menu.c
enum {
    MENU_SQL, MENU_STEP, MENU_TXP, MENU_W_N, MENU_AM, MENU_R_TONE, MENU_T_TONE, MENU_SFT_D, MENU_OFFSET, MENU_ARS,
    MENU_MEM_CH, MENU_MEM_NAME, MENU_DEL_CH, MENU_IN_ZONES, MENU_S_LIST, MENU_SC_REV, MENU_TDR, MENU_NOAA_S, MENU_BCL,
    MENU_STE, MENU_TOT, MENU_VOX, MENU_MIC, MENU_ROGER, MENU_ABR_MAX, MENU_ABR, MENU_ABR_MIN, MENU_LAMP, MENU_SCAN_LAMP, MENU_BEEP,
    MENU_TIME, MENU_SAVE, MENU_MDF, MENU_VOL, MENU_MORE,
    // behind "More settings"
    MENU_TX_LOCK, MENU_1_CALL, MENU_AUTOLK, MENU_SET_LCK, MENU_SET_CTR, MENU_SET_INV, MENU_ABR_ON_TX_RX, MENU_SET_MET,
    MENU_SET_GUI, MENU_SET_TMR, MENU_BAT_TXT, MENU_PONMSG, MENU_START_TONE, MENU_MIC_BAR, MENU_SET_TOT, MENU_SET_EOT,
    MENU_SET_PTT, MENU_D_ST, MENU_SET_OFF, MENU_SET_NFM,
    MENU_KEYS, MENU_KEYS_LAST = MENU_KEYS + KEYS_N - 1,
    // only after switching on with PTT and side key 1 held
    MENU_F_LOCK, MENU_350EN, MENU_BATCAL, MENU_BATTYP, MENU_RESET,
    MENU_N
};

typedef struct {
    uint8_t        id;
    uint8_t        n;       // how many choices
    const char    *text;    // the choices, one after the other. One with % in it is for all of them
    const uint8_t *vals;    // the value of each choice; without this it is its number
    uint8_t       *var;     // where it is kept
} MenuChoice_t;

const MenuChoice_t *UI_MENU_Choices(uint8_t id);    // NULL: something else than a choice
void UI_MENU_Count(bool more);

typedef struct {char* name; uint8_t id;} t_sidefunction;
extern const uint8_t         gSubMenu_SIDEFUNCTIONS_size;
extern const t_sidefunction gSubMenu_SIDEFUNCTIONS[];

extern bool              gIsInSubMenu;
                         
extern uint8_t           gMenuCursor;

extern int32_t           gSubMenuSelection;
                         
extern char              edit_original[17];
extern char              edit[17];
extern int               edit_index;

void UI_DisplayMenu(void);
int UI_MENU_GetCurrentMenuId();

#endif
