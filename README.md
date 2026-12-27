<img src="images/icon.png" width="128" alt="KITSUNE">

# KITSUNE for the KSUN UV60D

Firmware v2.4 for the KSUN **UV60D**, the same radio as the Quansheng **UV-K5** (the first version, with a DP32G030 processor).
Independent and unofficial: not made or endorsed by KSUN or Quansheng.

> **Tested in an emulator. On a real radio, only the FM radio of v2.0 has been confirmed so far.** Use at your own risk and make the backup first.

## New in v2.4

- **The lamp flashes** green while a computer reads the radio, red while it writes, and green while the radio scans. **Scan lamp** (menu 29, and in
  KITSUNE CPS) switches the last one off
- The menu numbers after 28 are one higher
- During a firmware update the factory's loader runs, not KITSUNE: its lamp stays on and can't be made to flash

## New in v2.3

- **The buttons and settings of all MIKA and KITSUNE radios are the same now.** Side key 1 power, held spectrum; side key 2 weather, held
  monitor; hold 0 for FM broadcast and 1 to scan; `#` channels or VFO; EXIT goes back, and on the main screen between A and B
- **The first start sets them once**, so buttons and settings you had changed go back to the standard: transmit limit 3 minutes, light
  30 seconds, dual watch on, scan goes on after the signal, key beep on, roger beep, VOX and weather alert off. The squelch,
  your channels and stations stay
- **40 FM stations** instead of 20
- `#` pressed changes between channels and VFO. It used to wait for a second key; squelch, step and the tone finder are in the menu
- Hold 0 in the FM radio to leave it

## New in v2.2

- **Low, Medium, High, the same on every MIKA and KITSUNE radio, and nothing else:** low 1 W, medium about half of high (2.5 W), high
  what the factory calibrated (about 5 W). User and the five finer low powers are gone; channels that had them are on Low now.
  Low and medium are calculated from the factory's calibration and haven't been measured yet
- GMRS channels 8 to 14 (467.5625 to 467.7125 MHz) always transmit narrow and with half a watt at most, as the FCC's rules ask

## New in v2.1

- **The menu of the other KITSUNE and MIKA radios:** the same order, names and plain values, 34 items instead of 83. What is rarely
  needed is behind **More settings**
- RX and TX tone are one item each, CTCSS first, then DCS. In RX tone, `*` finds the tone of the station you hear
- **What the menu changes on a channel is kept.** Up to v2.0 power, tones and the like were lost with the next channel
- **A frequency stays as it was typed.** It used to be moved to the step: 146.520 could become 146.51875
- **Automatic repeater shift** in the VFO by the US band plan, receive lamp, menu time out
- Power is Low, Mid, High, or User for a finer level from the menu (until v2.2)
- Save to channel starts at the first free channel and takes the automatic shift along
- Gone: the compander, DTMF up and down codes, PTT ID, the DTMF decoder and priority channels. Cross band and sending DTMF codes stay
- 5,000 lines of code for things this radio doesn't have are out of the source

Your settings, buttons and channels from v2.0 stay.

## New in v2.0

It works like the other KITSUNE and MIKA radios now:

- **Each key held down does what is printed on it**, and F then the key does the same
- `*` scans, EXIT changes between channels and VFO, holding M opens the channel list, holding `*` the spectrum
- **Every button can be changed**, in the radio's menu or on the Buttons page of KITSUNE CPS. All settings are in the CPS too
- **Zones:** the three scan lists now keep Up and Down, the channel list and the scan inside a group of channels. No channel has to
  be in one, and All channels is always there. The top line shows the zone, for example Z1
- **A scan ends where it is:** EXIT stays on the station that is heard, or else on the channel it is at. Up and Down go on in that
  direction. Before, it could jump back
- The menu has the names and the order of the other radios

The first start sets the standard buttons and All channels. Your channels and other settings stay.

## New in v1.3

- **FM radio** with the same keys as all MIKA and KITSUNE radios (below), 20 stations with names, signal bars and a dial. KITSUNE CPS
  has them on the FM memory page. The automatic scan that erased all stored stations is gone
- **Spectrum**: measures how long the signal meter needs on each band and holds the receiver's gain still, so the bars and the
  dotted line stay put. Up or Down pressed before the first picture is done is remembered
- **Scan**: EXIT or MENU ends it on the station you hear, or else on the channel it is at. Before, it went back to the last station heard

## Install it (Mac)

1. Get **[KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-RT-4D)** 2.34 or later and choose **KSUN UV60D** at the top left.
2. **Firmware > Back up 8 KB**, with the radio switched on normally. Your channels, settings and the calibration are in it.
3. Switch the radio off. Hold **PTT** and switch it on: the lamp at the top lights and the screen stays dark. Let PTT go.
4. **Install KITSUNE v2.4**, and don't touch the cable until it is finished. It takes about half a minute.

[KITSUNE_v2.4_UV60D.bin](firmware/KITSUNE_v2.4_UV60D.bin) is the usual file format, so other UV-K5 update programs take it too.
The update mode is never overwritten: if something goes wrong, repeat from step 3.

**Going back:** install egzumer's or another firmware's .bin the same way. The radio can't be asked for the firmware that is on it.

**Not for** the UV-K1 and the UV-K5 V3, which have another processor. KITSUNE CPS refuses those.

## What it does

- Your channels, names, scan lists, settings and calibration stay as they are, also in CHIRP's order
- **Menus in plain words**, with the value below the name. They close by themselves after 20 seconds
- **Spectrum** of whole bands: 10 m, 6 m, FM radio, air, 2 m, two emergency bands, weather, 1.25 m, 70 cm (420 to 480 MHz), GMRS, 33 cm, 23 cm.
  Up and Down go to the next real signal and listen to it; MENU takes it along
- **Channel list** with the names, of the zone that is chosen
- Weather stations, FM radio with memories, FM, AM with corrected gain and SSB receive (USB), 18 to 620 and 840 to 1300 MHz
- Three zones, which are also the scan lists
- VOX, tone finder, frequency finder, timers for receiving and transmitting,
  signal meter in dBm, flashlight, DTMF, roger beep, battery saver, automatic switch-off

## When it transmits

- Amateur bands 144-148, 222-225 and 420-450 MHz: channels and VFO
- GMRS: its 30 channels, also in the VFO
- Anything else only receives, until **TX lock** is switched off for that channel or side, in the menu or in KITSUNE CPS
- Never between 108 and 137 MHz and never on the weather stations

Transmit only where you are licensed to.

## Keys

These are the standard ones. The Buttons page of KITSUNE CPS and “More settings” in the menu change them.

| Key | Press | Hold |
|---|---|---|
| Side key 1, upper | Power | Spectrum |
| Side key 2, lower | Weather | Monitor |
| M | Menu | Channel list |
| Up, Down | Channel or frequency | Keeps going |
| EXIT | Back; switch between A and B | DTMF code |
| 1 Band | Digit | Scan |
| 2 A/B | Digit | Other side |
| 3 VFO/MR | Digit | Channels or VFO |
| 4 FC | Digit | Copies a frequency nearby |
| 5 NOAA | Digit | Weather |
| 6 H/M/L | Digit | Power |
| 7 VOX | Digit | VOX |
| 8 R | Digit | Swaps transmit and receive frequency |
| 9 Call | Digit | Call channel |
| 0 FM | Digit | FM radio |
| `*` Scan | Scan | Zones |
| F `#` | Channels or VFO | Lock the keys |

While it scans, 0 to 3 choose the zone (0: all channels) and holding M leaves the channel out until the radio is switched off.

In the channel list, a digit jumps: 1 to channel 20, 2 to 40, 9 to 180.

In the spectrum: **2/5** band, **6/9** how strong a signal has to be, **3** FM or AM, **7** go on looking, **MENU** take along,
**EXIT** leave.

In the FM radio: **Up/Down** 0.1 MHz, or the next station of the list; held, they look for a station. **\*** the next station up,
**#** list or frequency, **MENU** saves the station or takes it out, digits type a frequency, **EXIT** or hold 0 off.

Hidden menu items (transmit plan, battery adjustment, reset): hold PTT and side key 1 while switching on.

## Build it

`build.sh`, with clang 18, lld, llvm, make and Python. The result is the same file as the download. `emulator/` has the emulator
it was tested with. [KITSUNE.md](KITSUNE.md) lists what was changed.

## License

Apache License 2.0. This is a changed version of the firmware of
[Armel F4HWN](https://github.com/armel/uv-k5-firmware-custom), which builds on
[egzumer](https://github.com/egzumer/uv-k5-firmware-custom), [OneOfEleven](https://github.com/OneOfEleven/uv-k5-firmware-custom),
[fagci](https://github.com/fagci) and [DualTachyon](https://github.com/DualTachyon/uv-k5-firmware). Thank you all. See `NOTICE.txt`.
