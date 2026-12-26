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

#ifdef ENABLE_FMRADIO

#include <string.h>

#include "app/fm.h"
#include "driver/bk1080.h"
#include "driver/st7565.h"
#include "external/printf/printf.h"
#include "misc.h"
#include "settings.h"
#include "ui/fmradio.h"
#include "ui/helper.h"
#include "ui/inputbox.h"
#include "ui/ui.h"

void UI_DisplayFM(void)
{
    char s[20];
    const int i = FM_Stored();

    UI_DisplayClear();
    UI_PrintStringSmallBold("FM RADIO", 1, 0, 0);
    if (gEeprom.FM_IsMrMode) {
        int n = 0, all = 0;
        for (int k = 0; k < FM_STATIONS; k++)
            if (FM_CheckValidChannel(k)) {
                all++;
                n += k <= gEeprom.FM_SelectedChannel;
            }
        sprintf(s, "%2d/%d", n, all);
        UI_PrintStringSmallNormal(s, 90, 0, 0);
    }

    if (gInputBoxIndex) {
        const char *a = INPUTBOX_GetAscii();
        sprintf(s, "%.3s.%.1s", a, a + 3);
    } else
        sprintf(s, "%3d.%d", gEeprom.FM_FrequencyPlaying / 10, gEeprom.FM_FrequencyPlaying % 10);
    UI_DisplayFrequency(s, 24, 1, gInputBoxIndex == 0);

    s[0] = 0;
    if (gFM_ScanState != FM_SCAN_OFF)
        strcpy(s, "Seeking");
    else if (gFM_Note)
        strcpy(s, gFM_Note);
    else if (i >= 0)
        FM_GetName(s, i);
    UI_PrintString(s, 0, 127, 3, 8);

    // how strong the station is
    if (gFmRadioMode && gFM_ScanState == FM_SCAN_OFF) {
        const int v = ((int)BK1080_REG_10_GET_RSSI(BK1080_ReadRegister(BK1080_REG_10)) - 6) / 4;
        for (int k = 0; k < 8; k++)
            for (int x = 0; x < 3; x++)
                gFrameBuffer[2][96 + k * 4 + x] = k < v ? 0xFF << (7 - k) : 0x80;
    }
    for (int x = 0; x < 128; x++)
        gFrameBuffer[5][x] |= x % 6 ? 0x04 : 0x07;		// the dial, 87.5 to 108
    const int x = (gEeprom.FM_FrequencyPlaying - 875) * 125 / 205;
    for (int k = 0; k < 3; k++)
        gFrameBuffer[5][x + k] |= 0x3F;
    GUI_DisplaySmallest(gEeprom.FM_IsMrMode ? "#:FREQ  *:SEEK  MENU:REMOVE" : i >= 0 ? "#:LIST  *:SEEK  MENU:REMOVE" : "#:LIST  *:SEEK  MENU:SAVE", 2, 50, false, true);
    ST7565_BlitFullScreen();
}

#endif
