<img src="images/icon.png" width="128" alt="KITSUNE">

# KITSUNE for the KSUN UV60D

Firmware v1.3 for the KSUN **UV60D**, the same radio as the Quansheng **UV-K5** (the first version, with a DP32G030 processor).
Independent and unofficial: not made or endorsed by KSUN or Quansheng.

> **Tested in an emulator only, not yet on a real radio.** Use at your own risk and make the backup first.

## Install it (Mac)

1. Get **[KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-RT-4D)** 2.3 or later and choose **KSUN UV60D** at the top left.
2. **Firmware > Back up 8 KB**, with the radio switched on normally. Your channels, settings and the calibration are in it.
3. Switch the radio off. Hold **PTT** and switch it on: the lamp at the top lights and the screen stays dark. Let PTT go.
4. **Install KITSUNE v1.3**, and don't touch the cable until it is finished. It takes about half a minute.

[KITSUNE_v1.3_UV60D.bin](firmware/KITSUNE_v1.3_UV60D.bin) is the usual file format, so other UV-K5 update programs take it too.
The update mode is never overwritten: if something goes wrong, repeat from step 3.

**Going back:** install egzumer's or another firmware's .bin the same way. The radio can't be asked for the firmware that is on it.

**Not for** the UV-K1 and the UV-K5 V3, which have another processor. KITSUNE CPS refuses those.

## New in v1.3

- **FM radio** with the same keys as all MIKA and KITSUNE radios (below), 20 stations with names, signal bars and a dial. KITSUNE CPS
  has them on the FM memory page. The automatic scan that erased all stored stations is gone
- **Spectrum**: measures how long the signal meter needs on each band and holds the receiver's gain still, so the bars and the
  dotted line stay put. Up or Down pressed before the first picture is done is remembered
- **Scan**: EXIT or MENU ends it on the station you hear, or else on the channel it is at. Before, it went back to the last station heard

## What it does

- Your channels, names, scan lists, settings and calibration stay as they are, also in CHIRP's order
- **Menus in plain words**, with the value below the name. They close by themselves after 20 seconds
- **Spectrum** of whole bands: 10 m, 6 m, FM radio, air, 2 m, two emergency bands, weather, 1.25 m, 70 cm (420 to 480 MHz), GMRS, 33 cm, 23 cm.
  Up and Down go to the next real signal and listen to it; MENU takes it along
- **Channel list** with the names
- Weather stations, FM radio with memories, FM, AM with corrected gain and SSB receive (USB), 18 to 620 and 840 to 1300 MHz
- Three scan lists; EXIT stays on the station you hear, or on the channel the scan is at
- VOX, tone finder, frequency finder, squelch and step on the keys, five low power steps, timers for receiving and transmitting,
  signal meter in dBm, flashlight, DTMF, roger beep, battery saver, automatic switch-off

## When it transmits

- Amateur bands 144-148, 222-225 and 420-450 MHz: channels and VFO
- GMRS: its 30 channels, also in the VFO
- Anything else only receives, until **TX lock** is switched off for that channel or side, in the menu or in KITSUNE CPS
- Never between 108 and 137 MHz and never on the weather stations

Transmit only where you are licensed to.

## Keys

**F is the # key.** Press F, then:

| | | | |
|---|---|---|---|
| **0** FM radio | **1** copy channel to VFO | **2** other side | **3** VFO or channel |
| **4** find a frequency nearby | **5** spectrum | **6** power | **7** weather |
| **8** light always on | **9** light back to normal | **\*** find a tone | **Up/Down** squelch |

Held down: **0** channel list, **5** scan lists of the channel, **7** VOX, **8** swap transmit and receive frequency,
**9** call channel, **\*** scan, **F** key lock.

In the channel list, a digit jumps: 1 to channel 20, 2 to 40, 9 to 180.

In the spectrum: **2/5** band, **6/9** how strong a signal has to be, **3** FM or AM, **7** go on looking, **MENU** take along,
**EXIT** leave.

In the FM radio: **Up/Down** 0.1 MHz, or the next station of the list; held, they look for a station. **\*** the next station up,
**#** list or frequency, **MENU** saves the station or takes it out, digits type a frequency, **EXIT** off.

Hidden menu items (transmit plan, battery adjustment, reset): hold PTT and side key 1 while switching on.

## Build it

`build.sh`, with clang 18, lld, llvm, make and Python. The result is the same file as the download. `emulator/` has the emulator
it was tested with. [KITSUNE.md](KITSUNE.md) lists what was changed.

## License

Apache License 2.0. This is a changed version of the firmware of
[Armel F4HWN](https://github.com/armel/uv-k5-firmware-custom), which builds on
[egzumer](https://github.com/egzumer/uv-k5-firmware-custom), [OneOfEleven](https://github.com/OneOfEleven/uv-k5-firmware-custom),
[fagci](https://github.com/fagci) and [DualTachyon](https://github.com/DualTachyon/uv-k5-firmware). Thank you all. See `NOTICE.txt`.
