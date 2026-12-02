# Assembly handoff · December 2, 2026

## Start here

**Unplug USB. Check clock segment C first.** Follow the wire from **pin 2 on the black 74HC595**, through a **1 kΩ resistor**, to **pin 4 on the four-digit clock**. This was the last connection discussed and still needs confirmation. If it's already in place, continue with **chip pin 3 → a new 1 kΩ resistor → clock pin 2**.

The 74HC595 is on the small white breadboard, with its notch pointing left in the wiring instructions. The 5461AS clock is on the big breadboard. The numbers below refer to each part's own legs.

```text
74HC595, notch at left       5461AS, digits upright
top     16 15 14 13 12 11 10  9       top     12 11 10 9 8 7
bottom   1  2  3  4  5  6  7  8       bottom   1  2  3 4 5 6
```

Use one resistor per line. Put its two legs in separate connected groups of holes. A jumper can span the distance between boards. Keep each segment on its own group.

| Clock segment | 74HC595 pin | 5461AS pin | Status |
|---|---:|---:|---|
| A | 15 | 11 | Wired |
| B | 1 | 7 | Wired |
| C | 2 | 4 | Check this first |
| D | 3 | 2 | Next new connection |
| E | 4 | 1 | To do |
| F | 5 | 10 | To do |
| G | 6 | 5 | To do |
| Decimal point | 7 | 3 | To do |

## What already works

- **V13 is on the Uno.** The upload was verified. Use the existing firmware when you reconnect USB.
- **Both LCDs work on USB power.** The order LCD uses a ground jumper at VO and a 220 Ω backlight resistor. The kitchen LCD uses SDA on A4 and SCL on A5.
- **The yellow ACT button starts the round.** Its two rigid tabs go to A1 and the ground rail. The Parallax-style joystick uses L/R on A2, U/D on A3, and both of its labeled power inputs on the + rail. The USB map showed movement from row 6, column 6 to row 5, column 9 and a running countdown.
- **The 74HC595 power and control wires were installed.** Pins 16 and 10 go to the big breadboard's + rail. Pins 8 and 13 go to its − rail. Pins 14, 11 and 12 go to C12, C13 and C14 respectively, sharing the order LCD's Uno D5, D4 and D3 connections. The physical clock still needs its first test.

## After the eight segment wires

1. With USB still unplugged, connect **clock pin 9 → D7**, **clock pin 8 → D8**, and **clock pin 6 → D9**. Give each of these three connections its own **two 220 Ω resistors in series**. Leave clock pin 12 open so the far-left digit stays blank. [Digit wiring table](TONIGHT-BUILD.md#connect-six-digit-commons)
2. Test just the clock on USB. At the welcome screen it should read **3.00**. Press the yellow ACT button and look for **2.59** one second later. If you use Serial Monitor to check timing, select **115200 baud** and send `M`. Reseat the Uno's USB cable if the serial port stops responding. [USB playtest](TONIGHT-BUILD.md#play-with-the-strand-unplugged)
3. Once the clock works, add the **three 5161AS score digits**. Reuse the seven segment lines on the display side of their 1 kΩ resistors, and wire each score digit's common through its own 220 Ω resistor pair. Test for **0** at startup and **20** after the first correct order. [Clock and score wiring](TONIGHT-BUILD.md#3-wire-the-clock-and-points-panel)
4. Finish with the **NeoPixel strand**. Verify the barrel adapter's polarity and find the recommended **500–1000 µF capacitor rated at least 6.3 V** before powering the strand from the wall adapter. A **4700 µF, 10 V** part was found and set aside. [Strand power wiring](TONIGHT-BUILD.md#4-connect-the-illuminated-board) · [Parts tracker](https://github.com/kuljot-singh/arduino-cooking-game/issues/1)
