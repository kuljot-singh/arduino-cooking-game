# COOKED

A tabletop cooking arcade built on an Arduino Uno. The chef is a single bright pixel in an 88-LED kitchen. Move with the joystick, face a station and press Serve to pick up an ingredient, chop produce or serve a burger. The stove keeps cooking while you walk. You have three minutes to fill as many orders as you can.

**[Play the 3D simulator](https://kuljot-singh.github.io/arduino-cooking-game/)** · [Play the flat version](https://kuljot-singh.github.io/arduino-cooking-game/flat.html) · [Explore the Uno firmware](OvercookedSketch_V16) · [See the control-box CAD](hardware/control-box)

[![Playable 3D model of the LED kitchen and its diner-style control panel](media/cooked-simulator.png)](https://kuljot-singh.github.io/arduino-cooking-game/)

In the browser, move or press **Space** to wake the kitchen, then press **Space** again at “Ready?” to start the count-in. Move with **WASD or the arrow keys** and press **Space** to interact. Cook a patty for four seconds, plate a bun, add the cooked patty and ring the bell. That first burger earns 20 base points plus a speed bonus of up to 10. Select **Show LED strand** to see how the wire runs under the kitchen.

## Inside the cabinet

| Constraint | Implementation |
| --- | --- |
| One continuous strand under a two-dimensional board | A flash-resident map translates a 9 × 13 grid into physical addresses. Each of the 82 walkable tiles has its own LED. Six more bulbs connect the route under blocks and stay dark. The team cut the final 12 bulbs from the original 100-pixel strand. [Board map](OvercookedSketch_V16/BoardLayout.h) |
| A countdown that must keep running during LED updates | Transmitting 100 NeoPixels masks interrupts for about 3 ms. The game samples the Uno’s free-running Timer1 counter so those intervals still count toward the 180-second shift. [Game clock](OvercookedSketch_V16/OvercookedSketch_V16.ino) |
| Two LCD backpacks with the same address | The order ticket and kitchen status each use a 16 × 2 screen on a separate I²C bus. With one screen available, the two pages alternate every two seconds. [Display wiring](BUILD-GUIDE.md#v15-for-the-arduino-uno) |
| Six active numeric digits and one shift register | One 74HC595 selects segment patterns for the three clock digits and three score digits. Eight scheduled 1 ms segment slots form a nominal 8 ms scan. [Display driver](OvercookedSketch_V16/TimerDisplays.h) |
| A control panel that fits an already-wired harness | A 250 × 186 × 60 mm parametric case mounts the populated breadboard as one assembly. The lid allows 24 mm above the board for a measured 22 mm wire loop. [CAD, drawings and print files](hardware/control-box) |

## Verification

The V16 Uno build uses **24,944 of 32,256 bytes of program flash** and **957 of 2,048 bytes of static SRAM**. The firmware was uploaded to an ATmega328P Uno, verified by flash readback and identified over USB serial.

Host simulation checked **328 directional inputs** across the final board, including moves into walls, and confirmed that all 18 covered or spare pixels stayed dark. Three scripted six-order rounds exercised the topping combinations, scoring and round timeout. [Engineering results and test conditions](ENGINEERING.md)

## Build and play on hardware

1. Install Arduino AVR Boards and select **Arduino Uno**. The verified build used AVR core **1.8.8**, Adafruit NeoPixel **1.15.6**, hd44780 **1.3.2** and SoftwareWire **1.6.0**.
2. Open [OvercookedSketch_V16.ino](OvercookedSketch_V16/OvercookedSketch_V16.ino) with its companion files in the same folder. Follow the [V16 board check](BUILD-GUIDE.md#v16-north--south-deli-edit-2) and [strand power and data guide](TONIGHT-BUILD.md#4-connect-the-illuminated-board).
3. Upload with the joystick centered and ACT released. Open Serial Monitor at **115200 baud** and send **M**. Look for `V16 North & South Deli edit (2)`. At the welcome screen, the chef starts at E6, the clock reads 3.00 and the score reads 0.

## Project history

The hardware sketch on the default branch is **V16, North & South Deli**. [V17](https://github.com/kuljot-singh/arduino-cooking-game/tree/codex/v17-cooked-gameover) adds the scrolling game-over display. The [V18 Last Call branch](https://github.com/kuljot-singh/arduino-cooking-game/tree/codex/v18-last-call) introduces an end-of-round scoring window. Both browser views reproduce the later **classic V18 expo build** (`6047fd1`) that ran on the physical Uno.

Earlier versions, wiring differences and the complete first-order playtest are in the [versioned build guide](BUILD-GUIDE.md). The [team bench log](TEAM-HANDOFF.md) records bring-up observations, including how the team diagnosed split power rails and corrected the segment wiring.

Built by [Kuljot Singh](https://github.com/kuljot-singh) and [davidadg08-lab](https://github.com/davidadg08-lab) with contributions documented in the [project history](https://github.com/kuljot-singh/arduino-cooking-game/commits/main/).
