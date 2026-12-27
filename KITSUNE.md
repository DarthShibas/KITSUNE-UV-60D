# What KITSUNE changes

Based on F4HWN v4.3. Changed files say so in their first line.

**Transmitting** (`radio.c`, `frequencies.c`): one function decides, `RADIO_TxAllowed`. The default plan is the US amateur bands
plus the 30 GMRS channels. High power is what the factory calibrated; F4HWN adds 30 steps to it.
With w = 37/64 of the factory's low value and m = 53/64 of its mid one, low is halfway from w to m (77/128 on 2 m), and medium 19/64 of the way from m to high.
Measured at 146.52 / 446.00 MHz: w 0.38 / 0.37 W, m 1.76 / 2.03 W, high 4.85 / 4.2 W. GMRS 8 to 14 get w, and narrow.
Measured with v2.15: low 0.84 / 1.01 W, medium 2.68 / 3.00 W, GMRS channel 8 0.26 W. With v2.17: low 1.08 W at 146.52 and 462.5625 MHz. At 462.5625 MHz: 0.37 / 1.68 / 3.6 W. So from 446 to 462.5 MHz low goes up to 152/128
of the way to m (at m it was 0.70 W), and
medium to 40/64 of the way to high (2.58 W). At 223.5 MHz: 0.04 W whatever the bias.

**Memory layout** (`misc.h`, `radio.c`, `settings.c`): as in the factory's and egzumer's firmware.
What the buttons do is at 0x1BE0, behind the last name: hold 0 to 9, `*`, hold `*`, EXIT, hold EXIT, a byte of
switches (bit 0 no automatic shift, 1-3 menu time out, 4 no receive lamp, 5 no lamp while scanning), and `L`, the last of 16 bytes (`K` up to v2.2). Without
it the first start sets the buttons and settings all KITSUNE and MIKA radios share (`settings.c`, `MigrateKeys`).
Side keys and holding M are at 0x0E90 as before.
Channel flags (byte 12): bit 0 reverse, 1 narrow, 2-3 power (low, medium, high; 3 is low too), 4 busy lock, 5-6 unused,
7 may transmit outside the plan. Attributes: bits 0-2 band, 3 scan list 3, 4-5 compander, 6 scan list 2, 7 scan list 1.

**First start** (`settings.c`, `Migrate`): time-out, light, scan resume and start picture count in other units in egzumer's firmware
and are converted once. The mark `KITSUNE1` at 0x1FF8 says that it is done. The calibration (0x1E00 to 0x1FEF) is only read.

**Spectrum and channel list** (`app/spectrum.c`): new, instead of fagci's band scope.

**Screen** (`ui/menu.c`, `ui/welcome.c`, `ui/helper.c`): the menu, the start picture, bold letters made from the normal ones.

**Keys** (`app/action.c`, `app/main.c`): every button runs a function by number, `ACTION_Do`. It ends a scan first where that is
needed, and a locked radio only does monitor, flashlight, light and unlock. EXIT has a function of its own only when there was
nothing to leave.

**Menu** (`ui/menu.c`, `app/menu.c`): one table has the choices of every item, their texts and where the value is kept.

**Zones** (`radio.c`, `RADIO_NextInZone`): the scan list that is chosen also limits Up, Down and the channel list. An empty one
counts as all channels.

**Scan** (`app/chFrScanner.c`): it ends where it is. **FM radio** (`app/fm.c`, `ui/fmradio.c`): new keys and screen, 40 stations.
1 to 20 are at EEPROM 0x0E40 with their names at 0x1D00, 21 to 40 at 0x1CD0 and 0x1C00, 10 letters each.

**printf** (`external/printf/printf.c`): new, only what is needed.

**Cable** (`app/uart.c`): the receive buffer is aligned for 32-bit reads, which this processor needs. While a computer reads or writes, `UI_DisplayLink` (`ui/welcome.c`)
shows PC LINK, `gPcLink` keeps everything else from drawing (`driver/st7565.c`), and no keys are read.

**Off or left out**: Aircopy, alarm, 1750 Hz tone, DTMF calling, codes and decoder, PTT ID, compander, priority channels, the game, the scrambler (not allowed on amateur bands).

**Battery** (`helper/battery.c`): when the charging sensor comes on, the lift of the voltage is measured once and taken off; above 8.5 V the
value stands still. Below about 5.7 V, or when the voltage changes by 2 V at once, the radio counts as switched off and starts anew.

**Size**: 60,612 of 61,440 bytes.

## Tests (emulator)

Start-up register writes compared with F4HWN's own v4.3 release; every menu item; every button (`emulator/buttons.py`); what the menu changes (`emulator/menu.py`); when it transmits (`emulator/test.py`); the battery reading
with a cable in (`emulator/battery.py`); spectrum,
FM radio, weather, scanning, tone finder; the cable with KITSUNE CPS
and the screen meanwhile (`emulator/link.py`); the weather channels (`emulator/weather.py`); more than an hour of random keys, also with an empty and with a random
memory, without a fault and with the calibration unchanged.
