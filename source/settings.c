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

#include "app/dtmf.h"
    #include "app/fm.h"
#include "driver/bk1080.h"
#include "driver/bk4819.h"
#include "driver/eeprom.h"
#include "misc.h"
#include "settings.h"
#include "ui/menu.h"

EEPROM_Config_t gEeprom = { 0 };

// The buttons as they come, the same on all KITSUNE and MIKA radios. A digit held does what is printed on this one, but 1 scans
static const uint8_t standardKeys[KEYS_N] = {
    ACTION_OPT_POWER, ACTION_OPT_SPECTRUM, ACTION_OPT_WEATHER, ACTION_OPT_MONITOR, ACTION_OPT_CHANNELS,
    ACTION_OPT_FM, ACTION_OPT_SCAN, ACTION_OPT_A_B, ACTION_OPT_VFO_MR, ACTION_OPT_COPY,
    ACTION_OPT_WEATHER, ACTION_OPT_POWER, ACTION_OPT_VOX, ACTION_OPT_REVERSE, ACTION_OPT_CALL,
    ACTION_OPT_SCAN, ACTION_OPT_ZONES, ACTION_OPT_A_B, ACTION_OPT_DTMF
};

static void SaveKeys(void)
{
    uint8_t d[16] = {0};
    memcpy(d, gEeprom.KEYS + 5, KEYS_N - 5);
    d[14] = gEeprom.EXTRA;
    d[15] = 'L';
    EEPROM_WriteBuffer(0x1BE0, d);
    EEPROM_WriteBuffer(0x1BE8, d + 8);
}

// The first start of v2.3: the buttons and settings all KITSUNE and MIKA radios share. 0xFF: this byte stays.
// The squelch, the VFOs, the locks and the stations stay
static void MigrateKeys(void)
{
    static const uint8_t shared[4][8] = {
        { 0xFF, 0xFF, 35, 0, 0, 0, 0xFF, 2 },       // 0E70: 3 minutes, no weather alert, no VOX, microphone 3 of 5
        { 0x1A, 3, 0, 4, 1, 6, 1, 0xFF },           // 0E78: brightness, name and frequency, battery saver, dual watch, 30 s, quiet tail
        { 1, 0xFF, 0xFF, 0xFF, 0xFF, 8, 0, 0xFF },  // 0E90: key beep, scan goes on after the signal, no lock timer
        { 0xFF, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },    // 0EA8: no roger beep
    };
    static const uint8_t at[4] = { 0x70, 0x78, 0x90, 0xA8 };
    uint8_t d[8];
    EEPROM_ReadBuffer(0x1BE8, d, 8);
    if (d[7] == 'L')
        return;
    for (unsigned i = 0; i < 4; i++) {
        EEPROM_ReadBuffer(0x0E00 + at[i], d, 8);
        for (unsigned k = 0; k < 8; k++)
            if (shared[i][k] != 0xFF)
                d[k] = shared[i][k];
        EEPROM_WriteBuffer(0x0E00 + at[i], d);
    }
    EEPROM_ReadBuffer(0x0E90, d, 8);
    memcpy(d + 1, standardKeys, 4);
    d[0] = (d[0] & 1) | ACTION_OPT_CHANNELS << 1;
    EEPROM_WriteBuffer(0x0E90, d);
    EEPROM_ReadBuffer(0x0F18, d, 8);
    d[0] = 5;
    EEPROM_WriteBuffer(0x0F18, d);
    EEPROM_ReadBuffer(0x0E78, d, 8);
    d[7] = (d[7] & 0x0F) | 5 << 4;
    EEPROM_WriteBuffer(0x0E78, d);
    memcpy(gEeprom.KEYS, standardKeys, KEYS_N);
    SaveKeys();
}

// The first start after egzumer's or the factory's firmware: some settings count in other units there
static void Migrate(void)
{
    static const char mark[8] = "KITSUNE1";
    static const uint8_t light[8] = {0, 1, 2, 4, 12, 24, 48, 61}, resume[3] = {81, 8, 0};
    uint8_t d[8];

    EEPROM_ReadBuffer(0x1FF8, d, 8);
    if (memcmp(d, mark, 8) == 0)
        return;

    EEPROM_ReadBuffer(0x0E70, d, 8);
    d[2] = d[2] == 0 ? 5 : d[2] < 11 ? d[2] * 12 - 1 : 35;      // transmit time-out: 3 minutes if unknown
    EEPROM_WriteBuffer(0x0E70, d);

    EEPROM_ReadBuffer(0x0E78, d, 8);
    d[5] = d[5] < 8 ? light[d[5]] : 6;                          // backlight
    d[6] &= 1;
    d[7] &= 1;
    EEPROM_WriteBuffer(0x0E78, d);

    EEPROM_ReadBuffer(0x0E90, d, 8);
    d[5] = d[5] < 3 ? resume[d[5]] : 8;                         // scan resume
    d[7] = d[7] == 0 || d[7] > 3 ? 0 : d[7] + 1;                // start picture
    EEPROM_WriteBuffer(0x0E90, d);

    EEPROM_ReadBuffer(0x1FF0, d, 8);
    d[4] = 1;                                                   // timers on, no automatic switch-off
    d[5] = 10;                                                  // contrast
    d[6] = d[7] = 0;
    EEPROM_WriteBuffer(0x1FF0, d);

    EEPROM_WriteBuffer(0x1FF8, mark);
}

void SETTINGS_InitEEPROM(void)
{
    uint8_t Data[16] = {0};
    Migrate();
    MigrateKeys();
    // 0E70..0E77
    EEPROM_ReadBuffer(0x0E70, Data, 8);
    gEeprom.CHAN_1_CALL          = IS_MR_CHANNEL(Data[0]) ? Data[0] : MR_CHANNEL_FIRST;
    gEeprom.SQUELCH_LEVEL        = (Data[1] < 10) ? Data[1] : 1;
    gEeprom.TX_TIMEOUT_TIMER     = (Data[2] > 4 && Data[2] < 180) ? Data[2] : 11;
        gEeprom.NOAA_AUTO_SCAN   = (Data[3] <  2) ? Data[3] : false;
        gEeprom.KEY_LOCK             = (Data[4] <  2) ? Data[4] : false;
        gEeprom.VOX_SWITCH       = (Data[5] <  2) ? Data[5] : false;
        gEeprom.VOX_LEVEL        = (Data[6] < 10) ? Data[6] : 1;
    gEeprom.MIC_SENSITIVITY      = (Data[7] <  5) ? Data[7] : 4;

    // 0E78..0E7F
    EEPROM_ReadBuffer(0x0E78, Data, 8);
    gEeprom.BACKLIGHT_MAX         = (Data[0] & 0xF) <= 10 ? (Data[0] & 0xF) : 10;
    gEeprom.BACKLIGHT_MIN         = (Data[0] >> 4) < gEeprom.BACKLIGHT_MAX ? (Data[0] >> 4) : 0;
    gEeprom.CHANNEL_DISPLAY_MODE  = (Data[1] < 4) ? Data[1] : MDF_FREQUENCY;    // 4 instead of 3 - extra display mode
    gEeprom.CROSS_BAND_RX_TX      = (Data[2] < 3) ? Data[2] : CROSS_BAND_OFF;
    gEeprom.BATTERY_SAVE          = (Data[3] < 6) ? Data[3] : 4;
    gEeprom.DUAL_WATCH            = (Data[4] < 3) ? Data[4] : DUAL_WATCH_CHAN_A;
    gEeprom.BACKLIGHT_TIME        = (Data[5] < 62) ? Data[5] : 12;
        gEeprom.TAIL_TONE_ELIMINATION = Data[6] & 0x01;
        gSetting_set_nfm = (Data[6] >> 1) & 0x01;

        gEeprom.VFO_OPEN = Data[7] & 0x01;
        gEeprom.CURRENT_STATE = (Data[7] >> 1) & 0x07;
        gEeprom.CURRENT_LIST = (Data[7] >> 4) & 0x07;

    // 0E80..0E87
    EEPROM_ReadBuffer(0x0E80, Data, 8);
    gEeprom.ScreenChannel[0]   = IS_VALID_CHANNEL(Data[0]) ? Data[0] : (FREQ_CHANNEL_FIRST + BAND6_400MHz);
    gEeprom.ScreenChannel[1]   = IS_VALID_CHANNEL(Data[3]) ? Data[3] : (FREQ_CHANNEL_FIRST + BAND6_400MHz);
    gEeprom.MrChannel[0]       = IS_MR_CHANNEL(Data[1])    ? Data[1] : MR_CHANNEL_FIRST;
    gEeprom.MrChannel[1]       = IS_MR_CHANNEL(Data[4])    ? Data[4] : MR_CHANNEL_FIRST;
    gEeprom.FreqChannel[0]     = IS_FREQ_CHANNEL(Data[2])  ? Data[2] : (FREQ_CHANNEL_FIRST + BAND6_400MHz);
    gEeprom.FreqChannel[1]     = IS_FREQ_CHANNEL(Data[5])  ? Data[5] : (FREQ_CHANNEL_FIRST + BAND6_400MHz);
    gEeprom.NoaaChannel[0] = IS_NOAA_CHANNEL(Data[6])  ? Data[6] : NOAA_CHANNEL_FIRST;
    gEeprom.NoaaChannel[1] = IS_NOAA_CHANNEL(Data[7])  ? Data[7] : NOAA_CHANNEL_FIRST;

    {   // 0E88..0E8F
        struct
        {
            uint16_t selFreq;
            uint8_t  selChn;
            uint8_t  isMrMode:1;
            uint8_t  band:2;
            //uint8_t  space:2;
        } __attribute__((packed)) fmCfg;
        EEPROM_ReadBuffer(0x0E88, &fmCfg, 4);

        gEeprom.FM_Band = 0;	// always 87.5 to 108 MHz
        //gEeprom.FM_Space = fmCfg.space;
        gEeprom.FM_SelectedFrequency = 
            (fmCfg.selFreq >= BK1080_GetFreqLoLimit(gEeprom.FM_Band) && fmCfg.selFreq <= BK1080_GetFreqHiLimit(gEeprom.FM_Band)) ? 
                fmCfg.selFreq : BK1080_GetFreqLoLimit(gEeprom.FM_Band);
            
        gEeprom.FM_SelectedChannel = fmCfg.selChn;
        gEeprom.FM_IsMrMode        = fmCfg.isMrMode;
    }

    // 0E40..0E67
    EEPROM_ReadBuffer(0x0E40, gFM_Channels, 40);         // 1 to 20
    EEPROM_ReadBuffer(FM_MORE, gFM_Channels + 20, 40);  // 21 to 40
    FM_ConfigureChannelState();

    // 0E90..0E97
    EEPROM_ReadBuffer(0x0E90, Data, 8);
    gEeprom.BEEP_CONTROL                 = Data[0] & 1;
    gEeprom.KEYS[KEYS_MENU_HOLD]         = Data[0] >> 1;
    memcpy(gEeprom.KEYS, Data + 1, 4);
    gEeprom.SCAN_RESUME_MODE             = (Data[5] < 105)            ? Data[5] : 14;
    gEeprom.AUTO_KEYPAD_LOCK             = (Data[6] < 41)             ? Data[6] : 0;
    gEeprom.POWER_ON_DISPLAY_MODE        = (Data[7] < 6)              ? Data[7] : POWER_ON_DISPLAY_MODE_VOLTAGE;

    EEPROM_ReadBuffer(0x1BE0, gEeprom.KEYS + 5, KEYS_N - 5);
    EEPROM_ReadBuffer(0x1BEE, &gEeprom.EXTRA, 1);
    if (!(gEeprom.EXTRA & EXTRA_TONE))      // the start tone was part of the start picture
        gEeprom.EXTRA |= gEeprom.POWER_ON_DISPLAY_MODE <= POWER_ON_DISPLAY_MODE_SOUND ? EXTRA_TONE_ON : EXTRA_TONE_OFF;
    if (gEeprom.POWER_ON_DISPLAY_MODE == POWER_ON_DISPLAY_MODE_SOUND)
        gEeprom.POWER_ON_DISPLAY_MODE = POWER_ON_DISPLAY_MODE_NONE;
    for (unsigned int i = 0; i < KEYS_N; i++)
        if (gEeprom.KEYS[i] >= ACTION_OPT_LEN)
            gEeprom.KEYS[i] = ACTION_OPT_NONE;

    // 0E98..0E9F

    // 0EA0..0EA7
    EEPROM_ReadBuffer(0x0EA0, Data, 8);
        if((Data[1] < 200 && Data[1] > 90) && (Data[2] < Data[1]-9 && Data[1] < 160  && Data[2] > 50)) {
            gEeprom.S0_LEVEL = Data[1];
            gEeprom.S9_LEVEL = Data[2];
        }
        else {
            gEeprom.S0_LEVEL = 130;
            gEeprom.S9_LEVEL = 76;
        }

    // 0EA8..0EAF
    EEPROM_ReadBuffer(0x0EA8, Data, 8);
    gEeprom.ROGER                          = (Data[1] <  3) ? Data[1] : ROGER_MODE_OFF;
    gEeprom.REPEATER_TAIL_TONE_ELIMINATION = (Data[2] < 11) ? Data[2] : 0;
    gEeprom.TX_VFO                         = (Data[3] <  2) ? Data[3] : 0;
    gEeprom.BATTERY_TYPE                   = (Data[4] < BATTERY_TYPE_UNKNOWN) ? Data[4] : BATTERY_TYPE_1600_MAH;

    // 0ED0..0ED7
    EEPROM_ReadBuffer(0x0ED0, Data, 8);
    gEeprom.DTMF_SIDE_TONE               = (Data[0] <   2) ? Data[0] : true;

    gEeprom.DTMF_PRELOAD_TIME            = (Data[5] < 101) ? Data[5] * 10 : 300;
    gEeprom.DTMF_FIRST_CODE_PERSIST_TIME = (Data[6] < 101) ? Data[6] * 10 : 100;
    gEeprom.DTMF_HASH_CODE_PERSIST_TIME  = (Data[7] < 101) ? Data[7] * 10 : 100;

    // 0ED8..0EDF
    EEPROM_ReadBuffer(0x0ED8, Data, 8);
    gEeprom.DTMF_CODE_PERSIST_TIME  = (Data[0] < 101) ? Data[0] * 10 : 100;
    gEeprom.DTMF_CODE_INTERVAL_TIME = (Data[1] < 101) ? Data[1] * 10 : 100;

    // 0F18..0F1F
    EEPROM_ReadBuffer(0x0F18, Data, 8);
    gEeprom.SCAN_LIST_DEFAULT = (Data[0] < 6) ? Data[0] : 0;  // we now have 'all' channel scan option

    // 0F40..0F47
    EEPROM_ReadBuffer(0x0F40, Data, 8);
    gSetting_F_LOCK            = (Data[0] < F_LOCK_LEN) ? Data[0] : F_LOCK_DEF;
    gSetting_350EN             = (Data[5] < 2) ? Data[5] : true;
    gSetting_ScrambleEnable    = false;

    //gSetting_TX_EN             = (Data[7] & (1u << 0)) ? true : false;
    gSetting_battery_text      = (((Data[7] >> 2) & 3u) <= 2) ? (Data[7] >> 2) & 3 : 2;
        gSetting_mic_bar       = !!(Data[7] & (1u << 4));
    gSetting_backlight_on_tx_rx = (Data[7] >> 6) & 3u;

    if (!gEeprom.VFO_OPEN)
    {
        gEeprom.ScreenChannel[0] = gEeprom.MrChannel[0];
        gEeprom.ScreenChannel[1] = gEeprom.MrChannel[1];
    }

    // 0D60..0E27
    EEPROM_ReadBuffer(0x0D60, gMR_ChannelAttributes, sizeof(gMR_ChannelAttributes));
    for(uint16_t i = 0; i < sizeof(gMR_ChannelAttributes); i++) {
        ChannelAttributes_t *att = &gMR_ChannelAttributes[i];
        if(att->__val == 0xff){
            att->__val = 0;
            att->band = 0x7;
        }
        gMR_ChannelExclude[i] = false;
    }

        // 0F30..0F3F
        EEPROM_ReadBuffer(0x0F30, gCustomAesKey, sizeof(gCustomAesKey));
        bHasCustomAesKey = false;

        // 1FF0..0x1FF7
        EEPROM_ReadBuffer(0x1FF0, Data, 8);
        gSetting_set_ptt = (((Data[7] & 0x0F)) < 2) ? ((Data[7] & 0x0F)) : 0;

        gSetting_set_tot = (((Data[6] & 0xF0) >> 4) < 4) ? ((Data[6] & 0xF0) >> 4) : 0;
        gSetting_set_eot = (((Data[6] & 0x0F)) < 4) ? ((Data[6] & 0x0F)) : 0;

        /*
        int tmp = ((Data[5] & 0xF0) >> 4);

        gSetting_set_inv = (((tmp >> 0) & 0x01) < 2) ? ((tmp >> 0) & 0x01): 0;
        gSetting_set_lck = (((tmp >> 1) & 0x01) < 2) ? ((tmp >> 1) & 0x01): 0;
        gSetting_set_met = (((tmp >> 2) & 0x01) < 2) ? ((tmp >> 2) & 0x01): 0;
        gSetting_set_gui = (((tmp >> 3) & 0x01) < 2) ? ((tmp >> 3) & 0x01): 0;
        gSetting_set_ctr = (((Data[5] & 0x0F)) > 00 && ((Data[5] & 0x0F)) < 16) ? ((Data[5] & 0x0F)) : 10;

        gSetting_set_tmr = ((Data[4] & 1) < 2) ? (Data[4] & 1): 0;
        */

        int tmp = (Data[5] & 0xF0) >> 4;

        gSetting_set_inv = (tmp >> 0) & 0x01;
        gSetting_set_lck = (tmp >> 1) & 0x01;
        gSetting_set_met = (tmp >> 2) & 0x01;
        gSetting_set_gui = (tmp >> 3) & 0x01;

        int ctr_value = Data[5] & 0x0F;
        gSetting_set_ctr = (ctr_value > 0 && ctr_value < 16) ? ctr_value : 10;

        gSetting_set_tmr = Data[4] & 0x01;
        gSetting_set_off = (Data[4] >> 1) > 120 ? 60 : (Data[4] >> 1); 

        // Warning
        // Be aware, Data[3] is use by Spectrum
        // Warning

        // And set special session settings for actions
        gSetting_set_ptt_session = gSetting_set_ptt;
        gEeprom.KEY_LOCK_PTT = gSetting_set_lck;
}

void SETTINGS_LoadCalibration(void)
{
//  uint8_t Mic;

    EEPROM_ReadBuffer(0x1EC0, gEEPROM_RSSI_CALIB[3], 8);
    memcpy(gEEPROM_RSSI_CALIB[4], gEEPROM_RSSI_CALIB[3], 8);
    memcpy(gEEPROM_RSSI_CALIB[5], gEEPROM_RSSI_CALIB[3], 8);
    memcpy(gEEPROM_RSSI_CALIB[6], gEEPROM_RSSI_CALIB[3], 8);

    EEPROM_ReadBuffer(0x1EC8, gEEPROM_RSSI_CALIB[0], 8);
    memcpy(gEEPROM_RSSI_CALIB[1], gEEPROM_RSSI_CALIB[0], 8);
    memcpy(gEEPROM_RSSI_CALIB[2], gEEPROM_RSSI_CALIB[0], 8);

    EEPROM_ReadBuffer(0x1F40, gBatteryCalibration, 12);
    if (gBatteryCalibration[0] >= 5000)
    {
        gBatteryCalibration[0] = 1900;
        gBatteryCalibration[1] = 2000;
    }
    gBatteryCalibration[5] = 2300;
    if (gBatteryCalibration[3] < 1500 || gBatteryCalibration[3] > 3000)     // lost: without it the radio would think its battery is empty
        gBatteryCalibration[3] = 2100;

        EEPROM_ReadBuffer(0x1F50 + (gEeprom.VOX_LEVEL * 2), &gEeprom.VOX1_THRESHOLD, 2);
        EEPROM_ReadBuffer(0x1F68 + (gEeprom.VOX_LEVEL * 2), &gEeprom.VOX0_THRESHOLD, 2);

    //EEPROM_ReadBuffer(0x1F80 + gEeprom.MIC_SENSITIVITY, &Mic, 1);
    //gEeprom.MIC_SENSITIVITY_TUNING = (Mic < 32) ? Mic : 15;
    gEeprom.MIC_SENSITIVITY_TUNING = gMicGain_dB2[gEeprom.MIC_SENSITIVITY];

    {
        struct
        {
            int16_t  BK4819_XtalFreqLow;
            uint16_t EEPROM_1F8A;
            uint16_t EEPROM_1F8C;
            uint8_t  VOLUME_GAIN;
            uint8_t  DAC_GAIN;
        } __attribute__((packed)) Misc;

        // radio 1 .. 04 00 46 00 50 00 2C 0E
        // radio 2 .. 05 00 46 00 50 00 2C 0E
        EEPROM_ReadBuffer(0x1F88, &Misc, 8);

        gEeprom.BK4819_XTAL_FREQ_LOW = (Misc.BK4819_XtalFreqLow >= -1000 && Misc.BK4819_XtalFreqLow <= 1000) ? Misc.BK4819_XtalFreqLow : 0;
        gEEPROM_1F8A                 = Misc.EEPROM_1F8A & 0x01FF;
        gEEPROM_1F8C                 = Misc.EEPROM_1F8C & 0x01FF;
        gEeprom.VOLUME_GAIN          = (Misc.VOLUME_GAIN < 64) ? Misc.VOLUME_GAIN : 58;
        gEeprom.DAC_GAIN             = (Misc.DAC_GAIN    < 16) ? Misc.DAC_GAIN    : 8;

            gEeprom.VOLUME_GAIN_BACKUP   = gEeprom.VOLUME_GAIN;

        BK4819_WriteRegister(BK4819_REG_3B, 22656 + gEeprom.BK4819_XTAL_FREQ_LOW);
//      BK4819_WriteRegister(BK4819_REG_3C, gEeprom.BK4819_XTAL_FREQ_HIGH);
    }
}

uint32_t SETTINGS_FetchChannelFrequency(const int channel)
{
    struct
    {
        uint32_t frequency;
        uint32_t offset;
    } __attribute__((packed)) info;

    EEPROM_ReadBuffer(channel * 16, &info, sizeof(info));

    return info.frequency;
}

void SETTINGS_FetchChannelName(char *s, const int channel)
{
    if (s == NULL)
        return;

    s[0] = 0;

    if (channel < 0)
        return;

    if (!RADIO_CheckValidChannel(channel, false, 0))
        return;

    EEPROM_ReadBuffer(0x0F50 + (channel * 16), s, 10);

    int i;
    for (i = 0; i < 10; i++)
        if (s[i] < 32 || s[i] > 127)
            break;                // invalid char

    s[i--] = 0;                   // null term

    while (i >= 0 && s[i] == 32)  // trim trailing spaces
        s[i--] = 0;               // null term
}

void SETTINGS_FactoryReset(bool bIsAll)
{
    uint16_t i;
    uint8_t  Template[8];

    memset(Template, 0xFF, sizeof(Template));

    //for (i = 0x0C80; i < 0x1E00; i += 8)
    for (i = 0x0000; i < 0x1E00; i += 8)
    {
        if (
            !(i >= 0x0EE0 && i < 0x0F18) &&         // ANI ID + DTMF codes
            !(i >= 0x0F30 && i < 0x0F50) &&         // AES KEY + F LOCK + Scramble Enable
            !(i >= 0x1C00 && i < 0x1E00) &&         // DTMF contacts
            !(i >= 0x0EB0 && i < 0x0ED0) &&         // Welcome strings
            !(i >= 0x0EA0 && i < 0x0EA8) &&         // Voice Prompt
            (bIsAll ||
            (
                !(i >= 0x0D60 && i < 0x0E28) &&     // MR Channel Attributes
                !(i >= 0x0F18 && i < 0x0F30) &&     // Scan List
                !(i >= 0x0F50 && i < 0x1C00) &&     // MR Channel Names
                !(i >= 0x0E40 && i < 0x0E70) &&     // FM Channels
                !(i >= 0x0E88 && i < 0x0E90)        // FM settings
                ))
            )
        {
            EEPROM_WriteBuffer(i, Template);
        }
    }

    EEPROM_WriteBuffer(0x1BE8, Template);       // standard buttons

    if (bIsAll)
    {
        RADIO_InitInfo(gRxVfo, FREQ_CHANNEL_FIRST + BAND6_400MHz, 43350000);

            EEPROM_WriteBuffer(0x1FF0, Template);
            EEPROM_WriteBuffer(0x1FF8, Template);       // the next start sets the defaults
    }
}

void SETTINGS_SaveFM(void)
    {
        union {
            struct {
                uint16_t selFreq;
                uint8_t  selChn;
                uint8_t  isMrMode:1;
                uint8_t  band:2;
                //uint8_t  space:2;
            };
            uint8_t __raw[8];
        } __attribute__((packed)) fmCfg;

        memset(fmCfg.__raw, 0xFF, sizeof(fmCfg.__raw));
        fmCfg.selChn   = gEeprom.FM_SelectedChannel;
        fmCfg.selFreq  = gEeprom.FM_SelectedFrequency;
        fmCfg.isMrMode = gEeprom.FM_IsMrMode;
        fmCfg.band     = gEeprom.FM_Band;
        //fmCfg.space    = gEeprom.FM_Space;
        EEPROM_WriteBuffer(0x0E88, fmCfg.__raw);

        for (unsigned i = 0; i < 10; i++)
            EEPROM_WriteBuffer((i < 5 ? 0x0E40 : FM_MORE - 40) + (i * 8), &gFM_Channels[i * 4]);
    }

void SETTINGS_SaveVfoIndices(void)
{
    uint8_t State[8];

    State[0] = gEeprom.ScreenChannel[0];
    State[1] = gEeprom.MrChannel[0];
    State[2] = gEeprom.FreqChannel[0];
    State[3] = gEeprom.ScreenChannel[1];
    State[4] = gEeprom.MrChannel[1];
    State[5] = gEeprom.FreqChannel[1];
        State[6] = gEeprom.NoaaChannel[0];
        State[7] = gEeprom.NoaaChannel[1];

    EEPROM_WriteBuffer(0x0E80, State);
}

void SETTINGS_SaveSettings(void)
{
    uint8_t  State[8];
    uint8_t tmp = 0;

    State[0] = gEeprom.CHAN_1_CALL;
    State[1] = gEeprom.SQUELCH_LEVEL;
    State[2] = gEeprom.TX_TIMEOUT_TIMER;
        State[3] = gEeprom.NOAA_AUTO_SCAN;

        State[4] = gEeprom.KEY_LOCK;

        State[5] = gEeprom.VOX_SWITCH;
        State[6] = gEeprom.VOX_LEVEL;
    State[7] = gEeprom.MIC_SENSITIVITY;
    EEPROM_WriteBuffer(0x0E70, State);

    State[0] = (gEeprom.BACKLIGHT_MIN << 4) + gEeprom.BACKLIGHT_MAX;
    State[1] = gEeprom.CHANNEL_DISPLAY_MODE;
    State[2] = gEeprom.CROSS_BAND_RX_TX;
    State[3] = gEeprom.BATTERY_SAVE;
    State[4] = gEeprom.DUAL_WATCH;

        if(!gSaveRxMode)
        {
            State[2] = gCB;
            State[4] = gDW;
        }
        if(gBackLight)
        {
            State[5] = gBacklightTimeOriginal;
        }
        else
        {
            State[5] = gEeprom.BACKLIGHT_TIME;
        }

        State[6] = (gEeprom.TAIL_TONE_ELIMINATION & 0x01) | ((gSetting_set_nfm & 0x03) << 1);

        State[7] = (gEeprom.VFO_OPEN & 0x01) | ((gEeprom.CURRENT_STATE & 0x07) << 1) | ((gEeprom.SCAN_LIST_DEFAULT & 0x07) << 4);
    EEPROM_WriteBuffer(0x0E78, State);

    State[0] = gEeprom.BEEP_CONTROL;
    State[0] |= gEeprom.KEYS[KEYS_MENU_HOLD] << 1;
    memcpy(State + 1, gEeprom.KEYS, 4);
    State[5] = gEeprom.SCAN_RESUME_MODE;
    State[6] = gEeprom.AUTO_KEYPAD_LOCK;
    State[7] = gEeprom.POWER_ON_DISPLAY_MODE;
    EEPROM_WriteBuffer(0x0E90, State);
    SaveKeys();

    memset(State, 0xFF, sizeof(State));
    State[1] = gEeprom.S0_LEVEL;
    State[2] = gEeprom.S9_LEVEL;
    EEPROM_WriteBuffer(0x0EA0, State);

        State[0] = false;
    State[1] = gEeprom.ROGER;
    State[2] = gEeprom.REPEATER_TAIL_TONE_ELIMINATION;
    State[3] = gEeprom.TX_VFO;
    State[4] = gEeprom.BATTERY_TYPE;
    EEPROM_WriteBuffer(0x0EA8, State);

    State[0] = gEeprom.DTMF_SIDE_TONE;
    State[5] = gEeprom.DTMF_PRELOAD_TIME / 10U;
    State[6] = gEeprom.DTMF_FIRST_CODE_PERSIST_TIME / 10U;
    State[7] = gEeprom.DTMF_HASH_CODE_PERSIST_TIME / 10U;
    EEPROM_WriteBuffer(0x0ED0, State);

    memset(State, 0xFF, sizeof(State));
    State[0] = gEeprom.DTMF_CODE_PERSIST_TIME / 10U;
    State[1] = gEeprom.DTMF_CODE_INTERVAL_TIME / 10U;
    EEPROM_WriteBuffer(0x0ED8, State);

    EEPROM_ReadBuffer(0x0F18, State, 8);
    State[0] = gEeprom.SCAN_LIST_DEFAULT;
    EEPROM_WriteBuffer(0x0F18, State);

    memset(State, 0xFF, sizeof(State));
    State[0]  = gSetting_F_LOCK;
    State[5]  = gSetting_350EN;
    State[6]  = false;

    //if (!gSetting_TX_EN)             State[7] &= ~(1u << 0);
    State[7] = (State[7] & ~(3u << 2)) | ((gSetting_battery_text & 3u) << 2);
        if (!gSetting_mic_bar)           State[7] &= ~(1u << 4);
    State[7] = (State[7] & ~(3u << 6)) | ((gSetting_backlight_on_tx_rx & 3u) << 6);

    EEPROM_WriteBuffer(0x0F40, State);

    EEPROM_ReadBuffer(0x1FF0, State, sizeof(State));

    //memset(State, 0xFF, sizeof(State));

    /*
    tmp = 0;

    if(gSetting_set_tmr == 1)
        tmp = tmp | (1 << 0);

    State[4] = tmp;

    tmp = 0;

    if(gSetting_set_inv == 1)
        tmp = tmp | (1 << 0);
    if (gSetting_set_lck == 1)
        tmp = tmp | (1 << 1);
    if (gSetting_set_met == 1)
        tmp = tmp | (1 << 2);
    if (gSetting_set_gui == 1)
        tmp = tmp | (1 << 3);
    */

    State[4] = (gSetting_set_off << 1) | (gSetting_set_tmr & 0x01);

    tmp =   (gSetting_set_inv << 0) |
            (gSetting_set_lck << 1) |
            (gSetting_set_met << 2) |
            (gSetting_set_gui << 3);

    State[5] = ((tmp << 4) | (gSetting_set_ctr & 0x0F));
    State[6] = ((gSetting_set_tot << 4) | (gSetting_set_eot & 0x0F));
    State[7] = (gSetting_set_ptt & 0x0F);

    gEeprom.KEY_LOCK_PTT = gSetting_set_lck;

    EEPROM_WriteBuffer(0x1FF0, State);

}

void SETTINGS_SaveChannel(uint8_t Channel, uint8_t VFO, const VFO_Info_t *pVFO, uint8_t Mode)
{
    if (IS_NOAA_CHANNEL(Channel))
        return;

    uint16_t OffsetVFO = Channel * 16;

    if (IS_FREQ_CHANNEL(Channel)) { // it's a VFO, not a channel
        OffsetVFO  = (VFO == 0) ? 0x0C80 : 0x0C90;
        OffsetVFO += (Channel - FREQ_CHANNEL_FIRST) * 32;
    }

    {
        union {
            uint8_t _8[8];
            uint32_t _32[2];
        } State;

        // what the menu changes on a channel is kept. Reverse is not: that is for a moment
        EEPROM_ReadBuffer(OffsetVFO + 8, State._8, 8);
        const uint8_t reverse = Mode == 1 && IS_MR_CHANNEL(Channel) ? State._8[4] & 1 : 0;

        State._32[0] = pVFO->freq_config_RX.Frequency;
        State._32[1] = pVFO->TX_OFFSET_FREQUENCY;
        EEPROM_WriteBuffer(OffsetVFO + 0, State._32);

        State._8[0] =  pVFO->freq_config_RX.Code;
        State._8[1] =  pVFO->freq_config_TX.Code;
        State._8[2] = (pVFO->freq_config_TX.CodeType << 4) | pVFO->freq_config_RX.CodeType;
        State._8[3] = (pVFO->Modulation << 4) | pVFO->TX_OFFSET_FREQUENCY_DIRECTION;
        State._8[4] = 0
            | (pVFO->OUTPUT_POWER << 2)
            | (pVFO->TX_LOCK ? 0 : 1 << 7)
            | (pVFO->BUSY_CHANNEL_LOCK << 4)
            | (pVFO->CHANNEL_BANDWIDTH << 1)
            | (IS_MR_CHANNEL(Channel) ? reverse : pVFO->FrequencyReverse);
        State._8[5] = 0
        ;
        State._8[6] =  pVFO->STEP_SETTING;
        State._8[7] =  0;
        EEPROM_WriteBuffer(OffsetVFO + 8, State._8);

        SETTINGS_UpdateChannel(Channel, pVFO, true, true, true);

        if (IS_MR_CHANNEL(Channel)) {
            if (Mode >= 3) {
                SETTINGS_SaveChannelName(Channel, pVFO->Name);
            }
        }
    }

}

void SETTINGS_SaveBatteryCalibration(const uint16_t * batteryCalibration)
{
    uint16_t buf[4];
    EEPROM_WriteBuffer(0x1F40, batteryCalibration);
    EEPROM_ReadBuffer( 0x1F48, buf, sizeof(buf));
    buf[0] = batteryCalibration[4];
    buf[1] = batteryCalibration[5];
    EEPROM_WriteBuffer(0x1F48, buf);
}

void SETTINGS_SaveChannelName(uint8_t channel, const char * name)
{
    uint16_t offset = channel * 16;
    uint8_t buf[16] = {0};
    memcpy(buf, name, MIN(strlen(name), 10u));
    EEPROM_WriteBuffer(0x0F50 + offset, buf);
    EEPROM_WriteBuffer(0x0F58 + offset, buf + 8);
}

void SETTINGS_UpdateChannel(uint8_t channel, const VFO_Info_t *pVFO, bool keep, bool check, bool save)
{
    if (!IS_NOAA_CHANNEL(channel))
    {
        uint8_t  state[8];
        ChannelAttributes_t  att = {
            .band = 0x7,
            .compander = 0,
            .scanlist1 = 0,
            .scanlist2 = 0,
            .scanlist3 = 0,
            };        // default attributes

        uint16_t offset = 0x0D60 + (channel & ~7u);
        EEPROM_ReadBuffer(offset, state, sizeof(state));

        if (keep) {
            att.band = pVFO->Band;
            att.scanlist1 = pVFO->SCANLIST1_PARTICIPATION;
            att.scanlist2 = pVFO->SCANLIST2_PARTICIPATION;
            att.scanlist3 = pVFO->SCANLIST3_PARTICIPATION;
            if (check && state[channel & 7u] == att.__val)
                return; // no change in the attributes
        }

        state[channel & 7u] = att.__val;

        if(save)
        {
            EEPROM_WriteBuffer(offset, state);
        }

        gMR_ChannelAttributes[channel] = att;

        if (IS_MR_CHANNEL(channel)) {   // it's a memory channel
            if (!keep) {
                // clear/reset the channel name
                SETTINGS_SaveChannelName(channel, "");
            }
        }
    }
}

void SETTINGS_WriteBuildOptions(void)
{
    uint8_t State[8];

    EEPROM_ReadBuffer(0x1FF0, State, sizeof(State));
    
State[0] = 0
    | (1 << 0)
    | (1 << 1)
    | (1 << 3)
;

State[1] = 0
    | (1 << 0)
    | (1 << 1)
    | (1 << 4)
    | (1 << 5)
;
    EEPROM_WriteBuffer(0x1FF0, State);
}

    void SETTINGS_WriteCurrentState(void)
    {
        uint8_t State[8];
        EEPROM_ReadBuffer(0x0E78, State, sizeof(State));
        //State[3] = (gEeprom.CURRENT_STATE << 4) | (gEeprom.BATTERY_SAVE & 0x0F);
        State[7] = (gEeprom.VFO_OPEN & 0x01) | ((gEeprom.CURRENT_STATE & 0x07) << 1) | ((gEeprom.SCAN_LIST_DEFAULT & 0x07) << 4);
        EEPROM_WriteBuffer(0x0E78, State);
    }

void SETTINGS_ResetTxLock(void)
{
    uint8_t State[8];
    for(uint8_t channel = 0; channel < 200; channel++)
    {
        uint16_t OffsetVFO = channel * 16;
        EEPROM_ReadBuffer(OffsetVFO + 8, State, sizeof(State));
        State[4] |= (1 << 6);
        EEPROM_WriteBuffer(OffsetVFO + 8, State);
    }
}
