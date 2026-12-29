# Changes: KITSUNE for the KSUN UV60D

Newest first. What the current version does as a whole is on the [front page](README.md).

**December 27, 2026:** the source was cleaned up: about 3,000 lines that nothing used are gone. v2.19 stayed the same file.

## v2.23

- **The spectrum scans the whole band by itself and stops at its end:** when you open it, in another band (2 and 5), and when Up or Down is held.
  A signal doesn't stop it on the way. The screen says SCAN and how far it is, and then how many peaks there are
- **Up and Down go from peak to peak** and play what is there, from the last one on to the first. If a peak has gone silent, it says HOLD and
  waits until it comes back
- **6 and 9 go from 0 to 40 dB above the noise,** 3 dB each; held, they keep going. Before, 6 dB was the lowest. The dotted line moves at once,
  and the number is at the top right for a moment
- 7 makes it silent, and the picture stays
- The spectrum works the same way on every MIKA and KITSUNE radio now
- Tested in an emulator, not on a real radio yet

## v2.22

- **Zones have names,** 10 letters each, such as SHTF or LOCAL. Give them on the Zones page of KITSUNE CPS 2.75. The radio shows them in the
  list of zones (hold `*`), at the top of the main screen and above the channel list. A zone without a name stays Zone 1, 2 or 3
- At the top of the main screen there is room for four letters as large as before, or eight small ones. With VOX on, for four small ones
- **Reset, Everything** clears the names of zones and FM stations and the FM stations 21 to 40 too. They were left before. Reset, Settings keeps them
- **Confirmed on a real radio:** a zone SHTF with 200 channels

## v2.21

- **A and B are on the main screen now,** at the left of each side. The selected one is white on black. Before, there was only an arrow
- **The small 0 in a black box is gone.** It meant that a channel is in no zone. A channel in a zone still shows its number, 1 to 3, at the right
- **Confirmed on a real radio:** installing it, and A and B are easy to read

## v2.20

- **Medium is half of High**, the rule for every MIKA and KITSUNE radio since December 27: about 2.4 W on 2 m, 2.1 W on 70 cm and 1.8 W on GMRS.
  Up to v2.19 it was 2.68, 3.00 and 2.58 W. The new values are calculated from the powers measured before, and wait for a meter
- Low (1 W) and High (all the radio has) stay, and so does half a watt at most on GMRS 8 to 14
- Tried in an emulator, not on a real radio yet

## v2.19

- **EXIT leaves the weather channels.** EXIT and the weather button both go back to the channel or VFO from before. Up to v2.18 the button always
  went to the last channel, also from the VFO
- **Confirmed on a real radio:** the names of the weather channels, Up and Down there, and Low: 1.08 W on 2 m and on GMRS channel 1

## v2.18

- **Weather channels have their names:** NOAA WX1 to WX7 with the frequency below, as on the other radios. The three beyond these are gone
- **Up and Down change the weather channel, always.** With "Weather alert" on, the radio went straight back to the station it had found. Now it
  searches when the weather button is pressed, and what you choose with Up, Down or 1 to 7 stays
- The reception timer no longer prints over the small WX sign at the top left
- "Weather alert" on this radio only searches for a station that is on the air. It doesn't listen for the warning tone
- Tried in an emulator, not on a real radio yet

## v2.17

- **Low is closer to 1 W.** Measured on a real radio, it was 0.84 W on 2 m and, with v2.16, 0.70 W on GMRS channel 1. By these numbers it is about
  1 W on both now. Everything else stays: Medium on GMRS measured 2.58 W, as it should be
- **Confirmed on a real radio:** a frequency shows right while it is typed

## v2.16

- **A typed frequency shows as you type it:** 146.5-- and so on. Up to v2.15 the first three digits were behind the point, and the rest didn't show
- **GMRS, Low and Medium are stronger.** Measured on a real radio with v2.15 on channel 1 (462.5625 MHz): 0.37, 1.68 and 3.6 W. By these numbers
  Low is about 1 W now, and Medium about 2.5 W. High stays, and so do channels 8 to 14 and the levels up to 446 MHz
- **Confirmed on a real radio:** a repeater with its shift and tone, and the switch for the start tone
- **1.25 m has almost no power:** 0.04 W at 223.500 MHz on all three. The radio is made for 2 m and 70 cm

## v2.15

- **Low and Medium are stronger.** Measured on a real radio at 146.520 and 446.000 MHz, v2.14 gave 0.38 and 0.37 W on Low and 1.76 and 2.03 W on
  Medium. By these numbers Low is about 1 W now, and Medium about 2.5 W. High stays as it was: 4.85 and 4.2 W
- **GMRS channels 8 to 14** are a little stronger than before, and still below their half watt
- Measured with v2.15 on the same radio, at 146.520 and 446.000 MHz: Low 0.84 and 1.01 W, Medium 2.68 and 3.00 W. GMRS channel 8: 0.26 W

## v2.14

- **PC LINK says the same as on the other radios:** Reading and writing
- Its FM radio is the model for the other radios now: `#` for the station list, the number at the top right, the name under the frequency
- Tried in an emulator, not on a real radio yet

## v2.13

- **Update mode from the menu is out again.** On a real radio the factory's loader doesn't take it: it only starts when the radio is switched on
  with PTT held. That way stays, and the screen stays dark during an update
- About (menu 34) shows the version, the radio and the battery again, and MENU does nothing there

## v2.12

- **"Start: tone"** (menu 48, under "More settings", and in KITSUNE CPS 2.44) switches the beep at the start on and off. It was hidden in
  "Start picture", which only chooses what is shown now. What you had set stays as it was. The menu numbers from 48 on are one higher
- Update mode from the menu, new in v2.11, still has to be tried on a real radio: About (menu 34), MENU, then hold PTT, with the cable left in.
  If the radio doesn't take it, it simply starts as usual
- Tried in an emulator, with KITSUNE CPS reading and writing the new setting

## v2.11

- **Update mode from the menu, to be tried:** About (menu 34), MENU, then hold PTT. The screen says UPDATE MODE, and the radio starts anew into
  the factory's loader, with the cable left in. Whether the loader takes it, and whether the text stays on the screen, isn't known yet: this was
  tried only in an emulator. If not, the radio simply starts as usual
- **Confirmed on a real radio:** PC LINK while a computer reads, and a battery reading that stays steady with the programming cable in
- The line "Test" in About is gone

## v2.10

- **PC LINK:** while a computer reads or writes, the screen says so, as on the RT-752, with "Reading" or "Writing" below. The light comes on, and the
  keys and PTT do nothing until it is finished. After that the radio starts anew with KITSUNE CPS, or shows the screen from before
  six seconds after the last word from another program
- The battery reading with the cable in is that of v2.9
- Tried in an emulator with KITSUNE CPS reading and writing, not on a real radio yet

## v2.9

- **The battery reading with a programming cable, done differently.** In v2.7 it could run down to "low battery" while the cable was in,
  although the battery was fine. The lift of the cable is measured once now, and nothing adds up over time
- **Switched on with the cable in:** a first reading that is too low doesn't stay any more. Whether the radio starts at all with the cable in
  differs: on the real radio it did sometimes. Switching on first and plugging the cable in second always works
- While it charges over USB-C, the battery can show a little less than before. The right value comes when the charger is unplugged
- **About** (menu 34) keeps the line "Test" for now: what the radio really measures, and its charging sensor
- This way of reading was tried only in an emulator, with the numbers of a real radio

## v2.8

- Never offered in KITSUNE CPS: it had the fault of v2.7 with the battery reading

## v2.7

- **The battery reading with a programming cable, second try.** v2.6 didn't work on the real radio: the cable lifts the reading from 8.12 V
  to as much as 9.0 V, perhaps slowly, and perhaps it looks like a charger. KITSUNE takes the rise off in all these cases now
- While it charges over USB-C, the battery can show a little less than before. The right value comes when the charger is unplugged
- **Switched on with the cable in, second try:** a sudden large change of the voltage counts as the power switch too, and the radio starts anew
- **About** (menu 34) has a line "Test" for now: what the radio really measures, and its charging sensor
- All of this was tried only in an emulator. Plug the cable in after switching on

## v2.6

- **A cable no longer changes the battery reading.** A programming cable lifts the measured voltage by about half a volt (8.12 V became
  8.61 V on a real radio), so the battery showed 100%. KITSUNE takes that sudden rise off again. Charging over USB-C shows as before
- **Switching off and on with the cable in:** KITSUNE notices that the battery is gone, waits in the dark and starts anew when it is back,
  with PTT held into the update mode. This was tried only in an emulator. Until it has proved itself, plug the cable in last
- After the update mode the lamp can still glow dimly while the cable is in: that is the factory's loader. Pull the plug out

## v2.5

- **A new start picture:** the Shiba Inu of all MIKA and KITSUNE radios instead of the fox. Everything else is the same as in v2.4

## v2.4

- **The lamp flashes** green while a computer reads the radio, red while it writes, and green while the radio scans. **Scan lamp** (menu 29, and in
  KITSUNE CPS) switches the last one off
- The menu numbers after 28 are one higher
- During a firmware update the factory's loader runs, not KITSUNE: its lamp stays on and can't be made to flash

## v2.3

- **The buttons and settings of all MIKA and KITSUNE radios are the same now.** Side key 1 power, held spectrum; side key 2 weather, held
  monitor; hold 0 for FM broadcast and 1 to scan; `#` channels or VFO; EXIT goes back, and on the main screen between A and B
- **The first start sets them once**, so buttons and settings you had changed go back to the standard: transmit limit 3 minutes, light
  30 seconds, dual watch on, scan goes on after the signal, key beep on, roger beep, VOX and weather alert off. The squelch,
  your channels and stations stay
- **40 FM stations** instead of 20
- `#` pressed changes between channels and VFO. It used to wait for a second key; squelch, step and the tone finder are in the menu
- Hold 0 in the FM radio to leave it

## v2.2

- **Low, Medium, High, the same on every MIKA and KITSUNE radio, and nothing else:** low 1 W, medium about half of high (2.5 W), high
  what the factory calibrated (about 5 W). User and the five finer low powers are gone; channels that had them are on Low now.
  Low and medium are calculated from the factory's calibration and haven't been measured yet
- GMRS channels 8 to 14 (467.5625 to 467.7125 MHz) always transmit narrow and with half a watt at most, as the FCC's rules ask

## v2.1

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

## v2.0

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

## v1.3

- **FM radio** with the same keys as all MIKA and KITSUNE radios (below), 20 stations with names, signal bars and a dial. KITSUNE CPS
  has them on the FM memory page. The automatic scan that erased all stored stations is gone
- **Spectrum**: measures how long the signal meter needs on each band and holds the receiver's gain still, so the bars and the
  dotted line stay put. Up or Down pressed before the first picture is done is remembered
- **Scan**: EXIT or MENU ends it on the station you hear, or else on the channel it is at. Before, it went back to the last station heard
