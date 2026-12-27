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

#include "battery.h"
#include "board.h"
#include "bsp/dp32g030/gpio.h"
#include "ARMCM0.h"
#include "driver/gpio.h"
#include "driver/system.h"
#include "driver/backlight.h"
#include "driver/st7565.h"
#include "functions.h"
#include "misc.h"
#include "settings.h"
#include "ui/battery.h"
#include "ui/menu.h"
#include "ui/ui.h"
//#include "debugging.h"

uint16_t          gBatteryCalibration[6];
uint16_t          gBatteryCurrentVoltage;
uint16_t          gBatteryCurrent;
uint16_t          gBatteryVoltages[4];
uint16_t          gBatteryVoltageAverage;
uint8_t           gBatteryDisplayLevel;
bool              gChargingWithTypeC;
bool              gLowBatteryBlink;
bool              gLowBattery;
bool              gLowBatteryConfirmed;
uint16_t          gBatteryCheckCounter;

typedef enum {
    BATTERY_LOW_INACTIVE,
    BATTERY_LOW_ACTIVE,
    BATTERY_LOW_CONFIRMED
} BatteryLow_t;

uint16_t          lowBatteryCountdown;
const uint16_t    lowBatteryPeriod = 30;

volatile uint16_t gPowerSave_10ms;

const uint16_t Voltage2PercentageTable[][7][3] = {
    [BATTERY_TYPE_1600_MAH] = {
        {828, 100},
        {814, 97 },
        {760, 25 },
        {729, 6  },
        {630, 0  },
        {0,   0  },
        {0,   0  },
    },

    [BATTERY_TYPE_2200_MAH] = {
        {832, 100},
        {813, 95 },
        {740, 60 },
        {707, 21 },
        {682, 5  },
        {630, 0  },
        {0,   0  },
    },

    [BATTERY_TYPE_3500_MAH] = {
        {837, 100},
        {826, 95 },
        {750, 50 },
        {700, 25 },
        {620, 5  },
        {600, 0  },
        {0,   0  },
    },
};

static_assert(
    (ARRAY_SIZE(Voltage2PercentageTable[BATTERY_TYPE_1600_MAH]) ==
    ARRAY_SIZE(Voltage2PercentageTable[BATTERY_TYPE_2200_MAH])) &&
    (ARRAY_SIZE(Voltage2PercentageTable[BATTERY_TYPE_2200_MAH]) ==
    ARRAY_SIZE(Voltage2PercentageTable[BATTERY_TYPE_3500_MAH]))
    );

unsigned int BATTERY_VoltsToPercent(const unsigned int voltage_10mV)
{
    const uint16_t (*crv)[3] = Voltage2PercentageTable[gEeprom.BATTERY_TYPE];
    const int mulipl = 1000;
    for (unsigned int i = 1; i < ARRAY_SIZE(Voltage2PercentageTable[BATTERY_TYPE_2200_MAH]); i++) {
        if (voltage_10mV > crv[i][0]) {
            const int a = (crv[i - 1][1] - crv[i][1]) * mulipl / (crv[i - 1][0] - crv[i][0]);
            const int b = crv[i][1] - a * crv[i][0] / mulipl;
            const int p = a * voltage_10mV / mulipl + b;
            return MIN(p, 100);
        }
    }

    return 0;
}

static uint16_t gBatteryMeasured;

// A programming cable lifts what the radio measures from 8.1 V to about 9 V, and the charging sensor from 0 to about 850,
// both unsteady (measured on a real radio). So while the sensor says "charging", the lift is measured once and stays as it
// is: nothing here adds up over time. The value shown follows slowly, so a sudden change isn't seen at all. Called four
// times at the start, then once a second while not transmitting
uint16_t BATTERY_WithoutCable(const uint16_t Measured)
{
    enum { SETTLE = 12 };
    static uint8_t Start = 4 + 5, Settle;
    static bool    bLifted;
    static int     Shown, Lift, Sum;
    const int      Most = gBatteryCalibration[3] * 85u / 76u;       // 8.5 V: more than a full battery can have
    int            Battery = Measured;

    gBatteryMeasured = Measured;

    if (gBatteryCurrent > 500 && !bLifted)
    {
        bLifted = true;
        Settle  = SETTLE;
        Sum     = 0;
        Lift    = 0;
    }
    else if (gBatteryCurrent < 200)
        bLifted = false;

    if (Start)
    {   // the first seconds count anew each time: the voltage may still be rising. 0.88 V is the cable
        Start--;
        Settle = 0;
        Shown  = (Battery > Most) ? Battery - gBatteryCalibration[3] * 11u / 95u : Battery;
        return Shown;
    }

    if (Battery > Most)
        return Shown;                       // the cable, for certain

    if (bLifted)
    {
        if (Settle)
        {
            if (--Settle < 4)
                Sum += Battery;
            if (Settle == 0 && Sum / 4 > Shown)
                Lift = Sum / 4 - Shown;
            return Shown;
        }
        Battery -= Lift;
    }

    Shown += (Battery > Shown + 3) ? 3 : (Battery < Shown - 3) ? -3 : Battery - Shown;      // 0.01 V a second
    return Shown;
}

// Switched off with a programming cable in, the cable can keep the processor half awake. Switched on again, it wouldn't
// start anew. So wait in the dark until the battery is back, and then start properly, with PTT held into the update mode.
// What is measured in that state isn't known: a change of two volts at once is the switch too, whatever the numbers are
void BATTERY_WaitWhileOff(void)
{
    // no battery that runs the radio is below 5.7 V. The calibration isn't there yet at the start
    const unsigned int Full = gBatteryCalibration[3] ? gBatteryCalibration[3] : 2000;
    const unsigned int Off  = Full * 3 / 4;
    uint16_t Voltage = 0, Current;

    for (unsigned int i = 0; i < 3; i++)
    {
        BOARD_ADC_GetBatteryInfo(&Voltage, &Current);
        const int Change = Voltage - gBatteryMeasured;
        if (Voltage >= Off && (gBatteryMeasured == 0 || (Change < (int)Full / 4 && Change > -(int)Full / 4)))
            return;
        SYSTEM_DelayMs(20);
    }

    BACKLIGHT_SetBrightness(0);
    GPIO_ClearBit(&GPIOC->DATA, GPIOC_PIN_FLASHLIGHT);
    GPIO_ClearBit(&GPIOC->DATA, GPIOC_PIN_AUDIO_PATH);
    while (Voltage < Off + Full / 40)
    {
        SYSTEM_DelayMs(20);
        BOARD_ADC_GetBatteryInfo(&Voltage, &Current);
    }
    SYSTEM_DelayMs(50);
    NVIC_SystemReset();
}

void BATTERY_GetReadings(const bool bDisplayBatteryLevel)
{
    const uint8_t  PreviousBatteryLevel = gBatteryDisplayLevel;
    const uint16_t Voltage              = (gBatteryVoltages[0] + gBatteryVoltages[1] + gBatteryVoltages[2] + gBatteryVoltages[3]) / 4;

    gBatteryVoltageAverage = (Voltage * 760) / gBatteryCalibration[3];

    if(gBatteryVoltageAverage > 890)
        gBatteryDisplayLevel = 7; // battery overvoltage
    else if(gBatteryVoltageAverage < 630 && (gEeprom.BATTERY_TYPE == BATTERY_TYPE_1600_MAH || gEeprom.BATTERY_TYPE == BATTERY_TYPE_2200_MAH))
        gBatteryDisplayLevel = 0; // battery critical
    else if(gBatteryVoltageAverage < 600 && (gEeprom.BATTERY_TYPE == BATTERY_TYPE_3500_MAH))
        gBatteryDisplayLevel = 0; // battery critical
    else {
        gBatteryDisplayLevel = 1;
        const uint8_t levels[] = {5,17,41,65,88};
        uint8_t perc = BATTERY_VoltsToPercent(gBatteryVoltageAverage);
        //char str[64];
        //LogUart("----------\n");
        //sprintf(str, "%d %d %d %d %d %d %d\n", gBatteryVoltages[0], gBatteryVoltages[1], gBatteryVoltages[2], gBatteryVoltages[3], Voltage, gBatteryVoltageAverage, perc);
        //LogUart(str);

        for(uint8_t i = 6; i >= 2; i--){
            //sprintf(str, "%d %d %d\n", perc, levels[i-2], i);
            //LogUart(str);
            if (perc > levels[i-2]) {
                gBatteryDisplayLevel = i;
                break;
            }
        }
    }

    if ((gScreenToDisplay == DISPLAY_MENU) && UI_MENU_GetCurrentMenuId() == MENU_VOL)
        gUpdateDisplay = true;

    if (gBatteryCurrent < 501)
    {
        if (gChargingWithTypeC)
        {
            gUpdateStatus  = true;
            gUpdateDisplay = true;
        }

        gChargingWithTypeC = false;
    }
    else
    {
        if (!gChargingWithTypeC)
        {
            gUpdateStatus  = true;
            gUpdateDisplay = true;
            BACKLIGHT_TurnOn();
        }

        gChargingWithTypeC = true;
    }

    if (PreviousBatteryLevel != gBatteryDisplayLevel)
    {
        if(gBatteryDisplayLevel > 2)
            gLowBatteryConfirmed = false;
        else if (gBatteryDisplayLevel < 2)
        {
            gLowBattery = true;
        }
        else
        {
            gLowBattery = false;

            if (bDisplayBatteryLevel)
                UI_DisplayBattery(gBatteryDisplayLevel, gLowBatteryBlink);
        }

        if(!gLowBatteryConfirmed)
            gUpdateDisplay = true;

        lowBatteryCountdown = 0;
    }
}

void BATTERY_TimeSlice500ms(void)
{
    if (!gLowBattery) {
        return;
    }

    gLowBatteryBlink = ++lowBatteryCountdown & 1;

    UI_DisplayBattery(0, gLowBatteryBlink);

    if (gCurrentFunction == FUNCTION_TRANSMIT) {
        return;
    }

    // not transmitting

    if (lowBatteryCountdown < lowBatteryPeriod) {
        if (lowBatteryCountdown == lowBatteryPeriod-1 && !gChargingWithTypeC && !gLowBatteryConfirmed) {
            AUDIO_PlayBeep(BEEP_500HZ_60MS_DOUBLE_BEEP);
        }
        return;
    }

    lowBatteryCountdown = 0;

    if (gChargingWithTypeC) {
        return;
    }

    // not on charge
    if (!gLowBatteryConfirmed) {
        AUDIO_PlayBeep(BEEP_500HZ_60MS_DOUBLE_BEEP);
    }

    if (gBatteryDisplayLevel != 0) {
        return;
    }

    gReducedService = true;

    FUNCTION_Select(FUNCTION_POWER_SAVE);

    ST7565_HardwareReset();

    if (gEeprom.BACKLIGHT_TIME < 61) {
        BACKLIGHT_TurnOff();
    }
}
