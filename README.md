# COOKED

**COOKED! is a physical, Arduino-powered recreation of Overcooked.** Five Columbia Engineering first-years built it in five days for Art of Engineering. One LED is your chef. Use a joystick and a Serve button to move through the tabletop kitchen, prep ingredients and get burgers out before the three-minute shift ends.

**[Live project showcase](https://kuljot-singh.github.io/arduino-cooking-game/)** · [Engineering video](https://kuljot-singh.github.io/arduino-cooking-game/#film) · [Play in 3D](https://kuljot-singh.github.io/arduino-cooking-game/play.html) · [Play the flat version](https://kuljot-singh.github.io/arduino-cooking-game/flat.html)

[![The built COOKED arcade at the expo and a close-up of its illuminated kitchen, from the team's engineering showcase.](docs/media/cooked-poster.jpg)](https://kuljot-singh.github.io/arduino-cooking-game/#film)

[Uno firmware](OvercookedSketch_V16/OvercookedSketch_V16.ino) · [Board and station CAD](hardware/kitchen-board) · [Control-box CAD](hardware/control-box) · [Build guide](BUILD-GUIDE.md) · [Engineering results](ENGINEERING.md) · [Browser regression test](tests/expo-led-patterns.cjs)

## Inside the arcade

| What the team built | How it works |
| --- | --- |
| **An 88-LED physical kitchen** | One continuous strand lights all **82 walkable tiles** on a 117-cell wooden board. Six bulbs stay dark where the strand crosses under blocks. The C++ lookup table translates joystick moves to the right LED, even where adjacent squares are far apart along the wire. [Final board map](OvercookedSketch_V16/BoardLayout.h#L11-L40) · [Wooden enclosure assembly](BOARD-ASSEMBLY.md#dry-fit-the-enclosure) |
| **A round clock that keeps time during LED updates** | The firmware configures 100 NeoPixel addresses, and sending a full frame masks interrupts for about 3 ms. A free-running AVR Timer1 counter keeps counting through each update so the round clock can recover that elapsed time. [C++ clock implementation](OvercookedSketch_V16/OvercookedSketch_V16.ino#L163-L186) |
| **A diner-style control panel** | Two separate I²C buses let identical-address LCDs show the order and kitchen status. A single 74HC595 scans six numeric clock and score digits. The printable case fits the wired breadboard and clears the measured 22 mm wire loop. [LCD driver](OvercookedSketch_V16/OrderLcd.cpp#L5-L20) · [Digit scan](OvercookedSketch_V16/TimerDisplays.h#L48-L74) · [Parametric CAD](hardware/control-box/control_box.py) · [CAD preview and print files](hardware/control-box) |

[![Engineering drawing of the team’s 3D-printable control panel, showing the joystick, Serve button, two LCDs, and recessed clock and score displays.](hardware/control-box/preview.png)](hardware/control-box)

## Expo build

The team demonstrated the physical arcade at the Columbia Engineering Symposium, an event attended by **300+ people**. The expo firmware used **994 bytes of static SRAM** on the Uno, which has 2 KB of SRAM in total. Flash readback verified the programmed image. A host test of the V16 board map used at the expo checked all **328 directional inputs** from the 82 playable squares, including moves into counters. [Measurements and test conditions](ENGINEERING.md)

## Build and play on hardware

The default branch contains the buildable **[V16 North & South Deli sketch](OvercookedSketch_V16/OvercookedSketch_V16.ino)**. The [V17 branch](https://github.com/kuljot-singh/arduino-cooking-game/tree/codex/v17-cooked-gameover) adds the scrolling game-over display. The [public V18 Last Call branch](https://github.com/kuljot-singh/arduino-cooking-game/tree/codex/v18-last-call) captures an earlier iteration. Both browser views reproduce the later **classic V18 expo build** that ran on the physical Uno. That final firmware is unpublished.

1. In the Arduino IDE, install Arduino AVR Boards and select **Arduino Uno**. The verified V16 build used AVR core **1.8.8**, Adafruit NeoPixel **1.15.6**, hd44780 **1.3.2** and SoftwareWire **1.6.0**.
2. Open the V16 sketch with its companion files in the same folder. Follow the [V16 board check](BUILD-GUIDE.md#v16-north--south-deli-edit-2), [LCD and display wiring](BUILD-GUIDE.md#v15-for-the-arduino-uno) and [strand power and data guide](TONIGHT-BUILD.md#4-connect-the-illuminated-board).
3. Upload with the joystick centered and ACT released. Open Serial Monitor at **115200 baud** and send **M**. Look for `V16 North & South Deli edit (2)`, then check for the chef at E6, **3.00** on the clock and **0** on the score display.

The [versioned build guide](BUILD-GUIDE.md) includes earlier sketches and a complete first-order playtest. See the [team bench log](TEAM-HANDOFF.md) for bring-up, including the diagnosis of split power rails and the segment wiring fix.

## Try a round online

Open the [3D arcade](https://kuljot-singh.github.io/arduino-cooking-game/play.html) or [flat board](https://kuljot-singh.github.io/arduino-cooking-game/flat.html). Press **Space** to wake it and again to start the count-in. Use **WASD** or the **arrow keys** to move, then face a station and press **Space**. On touchscreens, drag the joystick and tap **Serve**. Select **Show LED strand** in the 3D view to see the physical route under the kitchen.

[![The simulator showing the green LED flash, order confirmation and 30-point score after serving the first burger.](media/cooked-expo-gameplay.png)](https://kuljot-singh.github.io/arduino-cooking-game/play.html)

The browser edition shares a [game loop](docs/game.js#L328-L406) and [LED renderer](docs/game.js#L408-L488) across both views. Its [regression checks](tests/expo-led-patterns.cjs) run with `node tests/expo-led-patterns.cjs`.

The five-person team built the arcade together. The [repository history](https://github.com/kuljot-singh/arduino-cooking-game/commits/main/) includes contributions from [Kuljot Singh](https://github.com/kuljot-singh) and [davidadg08-lab](https://github.com/davidadg08-lab).
