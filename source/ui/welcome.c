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

#include "driver/eeprom.h"
#include "driver/st7565.h"
#include "external/printf/printf.h"
#include "helper/battery.h"
#include "settings.h"
#include "misc.h"
#include "ui/helper.h"
#include "ui/welcome.h"
#include "ui/status.h"
#include "version.h"
#include "bitmaps.h"

void UI_DisplayReleaseKeys(void)
{
    memset(gStatusLine,  0, sizeof(gStatusLine));
        ST7565_ContrastAndInv();
    UI_DisplayClear();

    UI_PrintString("RELEASE", 0, 127, 1, 10);
    UI_PrintString("ALL KEYS", 0, 127, 3, 10);

    ST7565_BlitStatusLine();  // blank status line
    ST7565_BlitFullScreen();
}

// The KITSUNE icon, a Shiba Inu, 40x40
static const uint8_t shiba[5][40] = {
    {0xE0, 0xF8, 0xFC, 0xFE, 0xFE, 0xFF, 0x1F, 0x0F, 0x8F, 0x1F, 0x3F, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0x3F, 0x1F, 0x8F, 0x0F, 0x1F, 0xFF, 0xFE, 0xFE, 0xFC, 0xF8, 0xE0},
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x1F, 0x00, 0x00, 0x3F, 0x1F, 0x0E, 0x0C, 0x00, 0x01, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x01, 0x00, 0x0C, 0x0E, 0x1F, 0x3F, 0x00, 0x00, 0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    {0xFF, 0xFF, 0x7F, 0x6F, 0xC3, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xC3, 0x6F, 0x7F, 0xFF, 0xFF},
    {0xFF, 0xFF, 0xFC, 0xE0, 0xC0, 0x81, 0x01, 0x03, 0x02, 0x02, 0x02, 0x02, 0x00, 0x00, 0x00, 0x00, 0x80, 0x88, 0x9C, 0xFC, 0xFC, 0x9C, 0x88, 0x80, 0x00, 0x00, 0x00, 0x00, 0x02, 0x02, 0x02, 0x02, 0x03, 0x01, 0x81, 0xC0, 0xE0, 0xFC, 0xFF, 0xFF},
    {0x07, 0x1F, 0x3F, 0x7F, 0x7F, 0xFF, 0xFF, 0xFE, 0xFC, 0xFC, 0xF8, 0xF8, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xE1, 0xE0, 0xE0, 0xE1, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xF8, 0xF8, 0xFC, 0xFC, 0xFE, 0xFF, 0xFF, 0x7F, 0x7F, 0x3F, 0x1F, 0x07},
};

void UI_DisplayWelcome(void)
{
    char s[20];
    const uint8_t mode = gEeprom.POWER_ON_DISPLAY_MODE;

    memset(gStatusLine, 0, sizeof(gStatusLine));
    ST7565_ContrastAndInv();
    UI_DisplayClear();

    if (mode != POWER_ON_DISPLAY_MODE_NONE && mode != POWER_ON_DISPLAY_MODE_SOUND) {
        for (unsigned int i = 0; i < 5; i++)
            memcpy(gFrameBuffer[i] + 2, shiba[i], 40);
        UI_PrintString("KITSUNE", 46, 127, 0, 9);
        UI_PrintStringSmallBold(VERSION_STRING_2, 46, 127, 2);
        if (mode != POWER_ON_DISPLAY_MODE_MESSAGE) {
            sprintf(s, "%u.%02uV %u%%", gBatteryVoltageAverage / 100, gBatteryVoltageAverage % 100,
                    BATTERY_VoltsToPercent(gBatteryVoltageAverage));
            UI_PrintStringSmallNormal(s, 46, 127, 4);
        }
        if (mode != POWER_ON_DISPLAY_MODE_VOLTAGE)
            for (unsigned int i = 0; i < 2; i++) {      // the owner's two lines
                EEPROM_ReadBuffer(0x0EB0 + i * 16, s, 16);
                s[16] = 0;
                UI_PrintStringSmallBold(s, 0, 127, 5 + i);
            }
    }
    ST7565_BlitStatusLine();
    ST7565_BlitFullScreen();
}

void UI_DisplayNotice(const char *pBig, const char *pLine1, const char *pLine2)
{
    memset(gStatusLine, 0, sizeof(gStatusLine));
    UI_DisplayClear();
    UI_PrintString(pBig, 0, 127, 1, 10);
    UI_PrintStringSmallNormal(pLine1, 0, 127, 4);
    UI_PrintStringSmallNormal(pLine2, 0, 127, 5);
    ST7565_BlitStatusLine();
    ST7565_BlitFullScreen();
}

// While a computer reads or writes: the same screen as on the RT-752. Nothing else draws until it has gone
void UI_DisplayLink(const char *pWhat)
{
    gPcLink = false;
    UI_DisplayNotice("PC LINK", pWhat, "");
    gPcLink = true;
}
