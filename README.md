# COOKED

**A tabletop cooking arcade built by five students for Columbia’s Art of Engineering.** One LED is your chef. Use a joystick and a Serve button to move through a physical kitchen, prep ingredients and get burgers out before the three-minute shift ends.

**[▶ Play the 3D arcade](https://kuljot-singh.github.io/arduino-cooking-game/)** · [Play the flat board](https://kuljot-singh.github.io/arduino-cooking-game/flat.html) · [Explore the firmware](OvercookedSketch_V16/OvercookedSketch_V16.ino) · [Build the hardware](#build-and-play-on-hardware)

[![Live 3D gameplay after serving the first burger. The kitchen LEDs flash green, the status LCD reads CORRECT! +30, and the numeric display shows a score of 30.](media/cooked-expo-gameplay.png)](https://kuljot-singh.github.io/arduino-cooking-game/)

Press **Space** twice to wake the cabinet and start the count-in. Move with **WASD** or **arrow keys**, then face a station and press **Space** to interact. On touch, use the on-screen joystick and Serve button. For the first ticket, plate a bun, cook a patty for four seconds, add it to the plate and ring the bell. In 3D, turn on **Show LED strand** to see the wiring under the board.

## Inside the arcade

| What the team built | How it works |
| --- | --- |
| **An 88-LED physical kitchen** | A flash-resident map routes a single strand through a 9 × 13 board. All **82 walkable tiles** have their own LED. Six installed LEDs stay dark where the wire crosses under blocks. [C++ board map](OvercookedSketch_V16/BoardLayout.h#L11-L40) · [Board assembly](BOARD-ASSEMBLY.md) |
| **A round clock that keeps time during LED updates** | The firmware configures 100 NeoPixel addresses, and sending a full frame masks interrupts for about 3 ms. A free-running AVR Timer1 counter keeps counting through each update so the round clock can recover that elapsed time. [C++ clock implementation](OvercookedSketch_V16/OvercookedSketch_V16.ino#L163-L186) |
| **A diner-style control panel** | Two separate I²C buses let identical-address LCDs show the order and kitchen status. A single 74HC595 scans six numeric clock and score digits. The printable case fits the wired breadboard and clears the measured 22 mm wire loop. [LCD driver](OvercookedSketch_V16/OrderLcd.cpp#L5-L20) · [Digit scan](OvercookedSketch_V16/TimerDisplays.h#L48-L74) · [Parametric CAD](hardware/control-box/control_box.py) · [CAD preview and print files](hardware/control-box) |
| **A playable browser port** | The 3D and flat views share the expo edition’s JavaScript game loop and LED renderer, including the idle wave, speed bonuses and Last Call. [Game loop](docs/game.js#L328-L406) · [LED renderer](docs/game.js#L408-L488) |

## What we verified

- **On the Uno.** The team gave a live demo at the Columbia Engineering Symposium, which drew **300+ attendees** across the event. Flash readback verified the classic V18 expo image. Its build used **994 B of static SRAM** out of the Uno’s **2,048 B** capacity, before runtime allocations and stack.
- **Against the compiled sketch.** The browser port matched **2,357 gameplay snapshots** from the compiled classic V18 sketch across game state, four LCD rows and all **100 RGB address fields**.
- **LED regression.** A separate check compares **28,260 frames**, each with 100 RGB address fields, against recorded sketch output. Run [the Node.js test](tests/expo-led-patterns.cjs) with `node tests/expo-led-patterns.cjs`. [Full engineering results](ENGINEERING.md)

## Build and play on hardware

The default branch contains the buildable **[V16 North & South Deli sketch](OvercookedSketch_V16/OvercookedSketch_V16.ino)**. The [V17 branch](https://github.com/kuljot-singh/arduino-cooking-game/tree/codex/v17-cooked-gameover) adds the scrolling game-over display. The [public V18 Last Call branch](https://github.com/kuljot-singh/arduino-cooking-game/tree/codex/v18-last-call) captures an earlier iteration. Both browser views reproduce the later **classic V18 expo build** that ran on the physical Uno. That final firmware is unpublished.

1. In the Arduino IDE, install Arduino AVR Boards and select **Arduino Uno**. The verified V16 build used AVR core **1.8.8**, Adafruit NeoPixel **1.15.6**, hd44780 **1.3.2** and SoftwareWire **1.6.0**.
2. Open the V16 sketch with its companion files in the same folder. Follow the [V16 board check](BUILD-GUIDE.md#v16-north--south-deli-edit-2), [LCD and display wiring](BUILD-GUIDE.md#v15-for-the-arduino-uno) and [strand power and data guide](TONIGHT-BUILD.md#4-connect-the-illuminated-board).
3. Upload with the joystick centered and ACT released. Open Serial Monitor at **115200 baud** and send **M**. Look for `V16 North & South Deli edit (2)`, then check for the chef at E6, **3.00** on the clock and **0** on the score display.

The [versioned build guide](BUILD-GUIDE.md) includes earlier sketches and a complete first-order playtest. See the [team bench log](TEAM-HANDOFF.md) for bring-up, including the diagnosis of split power rails and the segment wiring fix.

The five-person team built the arcade together. The [repository history](https://github.com/kuljot-singh/arduino-cooking-game/commits/main/) includes contributions from [Kuljot Singh](https://github.com/kuljot-singh) and [davidadg08-lab](https://github.com/davidadg08-lab).
