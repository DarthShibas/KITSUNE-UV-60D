# What KITSUNE changes

Based on F4HWN v4.3. Changed files say so in their first line.

**Transmitting** (`radio.c`, `frequencies.c`): one function decides, `RADIO_TxAllowed`. The default plan is the US amateur bands 144, 222 and
420 MHz plus the 30 GMRS channels.

**Power** (`radio.c`, `RADIO_ConfigureSquelchAndOutputPower`): High is exactly what the factory calibrated; F4HWN's own firmware goes 30 steps
beyond. The others are set between three points: w = 37/64 of the factory's low value, m = 53/64 of its mid value, and High.

| | Below 280 MHz | 280 to 446 MHz | 462.56 MHz and up |
|---|---|---|---|
| Low, from w towards m | 77/128 | 64/128 | 152/128 |
| Medium, from m towards High | 14/64 | 2/64 | 22/64 |

Between 446 and 462.56 MHz they rise evenly. GMRS 8 to 14 get w, and narrow. Measured on one radio, except the last column:

| MHz | w | m | 19/64 | 40/64 | High | Low | Medium, calculated |
|---|---|---|---|---|---|---|---|
| 146.520 | 0.38 W | 1.76 W | 2.68 W | | 4.85 W | 1.08 W | 2.4 W |
| 446.000 | 0.37 W | 2.03 W | 3.00 W | | 4.2 W | 1.01 W | 2.1 W |
| 462.5625 | | 0.70 W | 1.68 W | 2.58 W | 3.6 W | 1.08 W | 1.8 W |
| 467.5625 | 0.26 W | | | | | | |

At 223.5 MHz it is 0.04 to 0.05 W whatever the setting.

**Memory layout** (`misc.h`, `radio.c`, `settings.c`): as in the factory's and egzumer's firmware.
What the buttons do is at 0x1BE0, behind the last name: hold 0 to 9, `*`, hold `*`, EXIT, hold EXIT, a byte of
switches (bit 0 no automatic shift, 1-3 menu time out, 4 no receive lamp, 5 no lamp while scanning, 6 start tone on, 7 start tone
off; neither means as the start picture was set), and `L`, the last of 16 bytes (`K` up to v2.2). Without
it the first start sets the buttons and settings all KITSUNE and MIKA radios share (`settings.c`, `MigrateKeys`).
Side keys and holding M are at 0x0E90 as before.
Channel flags (byte 12): bit 0 reverse, 1 narrow, 2-3 power (low, medium, high; 3 is low too), 4 busy lock, 5-6 unused,
7 may transmit outside the plan. Attributes: bits 0-2 band, 3 zone 3, 4-5 not used (egzumer's compander), 6 zone 2, 7 zone 1.

**First start** (`settings.c`, `Migrate`): time-out, light, scan resume and start picture count in other units in egzumer's firmware
and are converted once. The mark `KITSUNE1` at 0x1FF8 says that it is done. The calibration (0x1E00 to 0x1FEF) is only read.

**Spectrum and channel list** (`app/spectrum.c`): new, instead of fagci's band scope. One scan of the whole band, then the picture stands still.

**Screen** (`ui/menu.c`, `ui/welcome.c`, `ui/helper.c`): the menu, the start picture, bold letters made from the normal ones.

**Keys** (`app/action.c`, `app/main.c`): every button runs a function by number, `ACTION_Do`. It ends a scan first where that is
needed, and a locked radio only does monitor, flashlight, light and unlock. EXIT has a function of its own only when there was
nothing to leave.

**Menu** (`ui/menu.c`, `app/menu.c`): one table has the choices of every item, their texts and where the value is kept.

**Zones** (`radio.c`, `RADIO_NextInZone`): the scan list that is chosen also limits Up, Down and the channel list. An empty one
counts as all channels. Their names are at EEPROM 0x1DD0, 0x1DE0 and 0x1DF0: 10 letters, and `Z` in the last of 16 bytes, because something older
may be there (`settings.c`, `SETTINGS_ZoneName`).

**Scan** (`app/chFrScanner.c`): it ends where it is. **FM radio** (`app/fm.c`, `ui/fmradio.c`): new keys and screen, 40 stations.
1 to 20 are at EEPROM 0x0E40 with their names at 0x1D00, 21 to 40 at 0x1CD0 and 0x1C00, 10 letters each.

**Weather** (`app/action.c`, `app/main.c`): seven channels with names. The button searches once if "Weather alert" is on; the button and EXIT go
back to the channel or VFO from before. There is no detector for the 1050 Hz warning tone.

**Build** (`build.sh`, `source/Makefile`, `tools/`): clang instead of gcc, and none of F4HWN's switches. What they left out is not in the
source any more. `tools/mini.c` has the few library functions that are needed.

**printf** (`external/printf/printf.c`): new, only what is needed.

**Cable** (`app/uart.c`): the receive buffer is aligned for 32-bit reads, which this processor needs. While a computer reads or
writes, `UI_DisplayLink` (`ui/welcome.c`) shows PC LINK, `gPcLink` keeps everything else from drawing (`driver/st7565.c`), and no keys are read.

**Off or left out**: Aircopy, alarm, 1750 Hz tone, DTMF calling, codes and decoder, PTT ID, compander, priority channels, the game, the scrambler (not allowed on amateur bands).

**Battery** (`helper/battery.c`): when the charging sensor comes on, the lift of the voltage is measured once and taken off; above 8.5 V the
value stands still. Below about 5.7 V, or when the voltage changes by 2 V at once, the radio counts as switched off and starts anew.

**Size**: 60,824 of 61,440 bytes.

## Tests (emulator)

The scripts in `emulator/` run the released file. Each says ALL OK at the end.

| Script | What it checks |
|---|---|
| `test.py` | When it transmits |
| `power.py` | The three powers |
| `buttons.py` | Every button |
| `menu.py` | Every menu item, and what the menu changes |
| `battery.py` | The battery reading with a cable in |
| `link.py` | The cable with KITSUNE CPS, and PC LINK on the screen |
| `weather.py` | The weather channels |
| `zones.py` | The names of zones, and a zone with all 200 channels |
| `spectrum.py` | The spectrum: one scan to the end of the band, going from peak to peak, and the level from 0 to 40 dB |

Also done once: the register writes at the start compared with F4HWN's v4.3; spectrum, FM radio, scanning and tone finder; more than an hour
of random keys, also with an empty and with a random memory, without a fault and with the calibration unchanged.
