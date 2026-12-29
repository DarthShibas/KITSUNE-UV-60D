<img src="images/icon.png" width="128" alt="KITSUNE">

# KITSUNE v2.23 for the KSUN UV60D

Free, open-source firmware for the KSUN **UV60D**, the same radio as the Quansheng **UV-K5** (the first version, with a DP32G030
processor). Independent and unofficial: not made or endorsed by KSUN or Quansheng.

**This is a personal project.** Anyone is welcome to use it, at their own risk.

> **Tested in an emulator and on one real radio.** Confirmed there: clear audio on 2 m (146.520 MHz) and 70 cm (446.000 MHz), repeaters, the
> FM radio, the weather channels, the main screen, a zone with 200 channels, PC LINK, the battery reading with a cable in, and installing.
> Low and High are measured. The new way the spectrum works in v2.23 has only run in an emulator. Use it at your own risk and make the
> backup first.

![Receiving with a zone named SHTF, its channel list, spectrum, FM radio, menu and PC LINK](images/screens.png)

## Highlights

- **A menu in plain words:** 34 items instead of 83, in the order of the other radios. What is rarely needed is behind **More settings**
- **Spectrum:** scans one whole band to its end, shows it as a picture and says how many peaks there are. Up and Down go from peak to peak
  and play them. Held, or in another band: a new scan
- **FM broadcast** with 40 stations with names, signal bars and a dial
- **Weather radio:** NOAA WX1 to WX7 with Up, Down or 1 to 7, and EXIT back. And a channel list with names
- **Three zones with names** that keep Up and Down, the channel list and the scan inside a group of channels. Each can hold all 200
- **A frequency stays as it was typed**, and what the menu changes on a channel is kept
- **The same buttons, settings and three powers** as every MIKA and KITSUNE radio. Every button can be changed
- **Hold PTT and switch on** to update. The lamp shows reading, writing and scanning, and the screen says PC LINK
- **200 channels.** Yours stay as they are, with their names and the calibration, also in CHIRP's order. Scan lists become the zones

### Everything else

- Spectrum bands: 10 m, 6 m, FM radio, air, 2 m, two emergency bands, weather, 1.25 m, 70 cm (420 to 480 MHz), GMRS, 33 cm, 23 cm
- FM, AM with corrected gain and SSB receive (USB), 18 to 630 and 840 to 1300 MHz. How well it hears far from 2 m and 70 cm
  has not been measured
- Automatic repeater shift by the US band plan, tone finder, frequency finder, reverse, call channel
- VOX, DTMF sending, roger beep, flashlight, signal meter in dBm
- Timers for receiving and transmitting, battery saver, automatic switch-off, menu time out

## New in v2.23

- **The spectrum scans the whole band by itself and stops at its end:** when you open it, in another band (2 and 5), and when Up or Down is held.
  A signal doesn't stop it on the way. The screen says SCAN and how far it is, and then how many peaks there are
- **Up and Down go from peak to peak** and play what is there, from the last one on to the first. If a peak has gone silent, it says HOLD and
  waits until it comes back
- **6 and 9 go from 0 to 40 dB above the noise,** 3 dB each; held, they keep going. Before, 6 dB was the lowest. The dotted line moves at once,
  and the number is at the top right for a moment
- 7 makes it silent, and the picture stays
- The spectrum works the same way on every MIKA and KITSUNE radio now
- Tested in an emulator, not on a real radio yet

All versions are in [CHANGELOG.md](CHANGELOG.md).

## Install

1. Get [KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-Amateur-Radio-CPS) for the Mac and choose **KSUN UV60D**.
2. Open **Firmware** and choose **Back up 8 KB**, with the radio switched on normally. Your channels, settings and the calibration are
   in it.
3. **Update mode:** pull the cable out of the radio, switch off, hold **PTT**, and switch on. The lamp at the top lights and the screen stays
   dark. Let PTT go, and only then push the plug in. With the cable in first, the radio may not start.
4. Choose **Install KITSUNE v2.23**, and don't touch the cable until it is finished. It takes about half a minute.

[KITSUNE_v2.23_UV60D.bin](firmware/KITSUNE_v2.23_UV60D.bin) is the usual file format, so other UV-K5 update programs take it too.

**If an update broke off:** repeat from step 3. The update mode is never overwritten.

**Going back:** install egzumer's or another firmware's .bin the same way. The radio can't be asked for the firmware that is on it.

**Not for** the UV-K1 and the UV-K5 V3, which have another processor. KITSUNE CPS refuses those.

## Buttons and settings

These are the standard ones. The Buttons page of KITSUNE CPS and “More settings” in the menu change them.

| Key | Press | Hold |
|---|---|---|
| Side key 1, upper | Power | Spectrum |
| Side key 2, lower | Weather | Monitor |
| M | Menu | Channel list |
| Up, Down | Channel or frequency | Keeps going |
| EXIT | Back, also from the weather channels; on the main screen switch between A and B | DTMF code |
| 0-9 | Digit | 0 FM broadcast, 1 scan, 2 switch A/B, 3 channels or VFO, 4 copy frequency, 5 weather, 6 power, 7 VOX, 8 reverse, 9 call channel |
| `*` | Scan | Zones |
| F `#` | Channels or VFO | Lock the keys |

**On the main screen:** A or B at the left, white on black for the selected one. At the top is the name of the zone you chose, or
nothing with all channels. 1, 2 or 3 at the right are the zones of the channel, the lock means receive only.

Zones get their names in KITSUNE CPS, and their channels there or with “Channel's zones” in the menu.

While it scans, 0 to 3 choose the zone (0: all channels) and holding M leaves the channel out until the radio is switched off.
In the channel list, a digit jumps: 1 to channel 20, 2 to 40, 9 to 180.

**In the spectrum:** opening it, or another band with 2 and 5, scans the whole band once, from its lower end to its upper end. A signal doesn't
stop it. Then the picture stays, and Up and Down go from peak to peak and play what is there. If a peak has gone silent, it waits there until
it comes back. Up or Down held scans the whole band again. 6 and 9 raise and lower the dotted line, 3 dB each, from 0 to 40 dB above the noise:
what is above it counts as a peak. 3 FM or AM, 7 silence, MENU takes the peak along, EXIT leaves. 70 cm takes longest, about a quarter of a minute.

**In the FM radio:** Up and Down tune by 0.1 MHz, or go through the list; held, they look for a station. `*` the next one up, `#` list or
frequency, MENU saves or removes, digits type a frequency, EXIT or hold 0 leaves.

All settings are in the radio's menu and in KITSUNE CPS, with the same names. Hidden menu items (transmit plan, 350 MHz band, battery
adjustment and type, reset): hold PTT and side key 1 while switching on.

## Transmit power

| | Low | Medium | High |
|---|---|---|---|
| 2 m, at 146.520 MHz | **1.08 W** | 2.4 W | **4.85 W** |
| 70 cm, at 446.000 MHz | **1.01 W** | 2.1 W | **4.2 W** |
| GMRS, on channel 1 | **1.08 W** | 1.8 W | **3.6 W** |
| 1.25 m, at 223.500 MHz | **0.04 W** | **0.05 W** | **0.04 W** |
| GMRS 8 to 14, on channel 8 | **0.26 W** | **0.26 W** | **0.26 W** |

Low is 1 W, Medium half of High, High all the radio has. They are fixed, there is nothing to set. Bold: measured on one radio with a watt
meter; other radios may differ a little. The others are calculated from measurements. High is what the factory calibrated.
1.25 m is hardly more than nothing whatever is set, because the radio is made for 2 m and 70 cm. GMRS channels 8 to 14
(467.5625 to 467.7125 MHz) always transmit narrow with half a watt at most, as the FCC's rules ask.

## When it transmits

- Amateur bands 144-148, 222-225 and 420-450 MHz: channels and VFO
- GMRS: its 30 channels, also in the VFO
- Anything else only receives, until **TX lock** is switched off for that channel or side, in the menu or in KITSUNE CPS
- Never between 108 and 137 MHz, never on the weather stations, and never in AM or USB

Transmit only where you are licensed to.

## What it can't do

- No more than 200 channels in all, because the memory chip has no room. A long list such as SHTF 200 fills the radio. “Make room” in
  KITSUNE CPS adds as much of a list as you want, in place of other channels
- It doesn't listen for the warning tone of the weather stations. "Weather alert" only searches for a station that is on the air
- It practically only receives on 1.25 m: 0.05 W at most
- No voice prompts
- No RDS: the radio's FM chip has none
- No color themes: the screen has one color
- During a firmware update the factory's loader runs, not KITSUNE: its lamp stays on and can't be made to flash
- The compander, DTMF up and down codes, PTT ID, the DTMF decoder and priority channels are gone

## Build

`build.sh`, with clang 18, lld, llvm, make and Python. The result is the same file as the download, byte for byte. The source has only what
this radio uses. `emulator/` has the emulator it was tested with. [KITSUNE.md](KITSUNE.md) lists what was changed.
`tools/check_page.py` checks that this page belongs to the current version.

## The other radios

| Radio | Firmware |
|---|---|
| The Mac program for all of them | [KITSUNE-Amateur-Radio-CPS](https://github.com/DarthShibas/KITSUNE-Amateur-Radio-CPS) |
| Radtel RT-752 | [MIKA-RT-752](https://github.com/DarthShibas/MIKA-RT-752) |
| Radtel RT-890 | [MIKA-RT-890](https://github.com/DarthShibas/MIKA-RT-890) |
| Radtel RT-4D | [KITSUNE-RT-4D](https://github.com/DarthShibas/KITSUNE-RT-4D) |
| KSUN UV60D (Quansheng UV-K5) | [KITSUNE-UV-60D](https://github.com/DarthShibas/KITSUNE-UV-60D) |
| MIKA ATS25X1, a receiver | [MIKA-ATS25X1](https://github.com/DarthShibas/MIKA-ATS25X1) |

KITSUNE CPS also edits radios that keep their maker's firmware. Its page has the whole list.

## License

Apache License 2.0. This is a changed version of the firmware of
[Armel F4HWN](https://github.com/armel/uv-k5-firmware-custom), which builds on
[egzumer](https://github.com/egzumer/uv-k5-firmware-custom), [OneOfEleven](https://github.com/OneOfEleven/uv-k5-firmware-custom),
[fagci](https://github.com/fagci) and [DualTachyon](https://github.com/DualTachyon/uv-k5-firmware). Thank you all. See `NOTICE.txt`.
