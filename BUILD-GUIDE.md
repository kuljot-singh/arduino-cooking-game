# COOKED firmware and wiring guide

Use the section that matches the sketch on your Uno. The [project overview](README.md) links to the playable simulator and the measured engineering results.

## V16 North & South Deli edit (2)

Open the [V16 sketch](OvercookedSketch_V16/OvercookedSketch_V16.ino) in Arduino IDE and upload it to the Uno. V16 uses the V15 pin assignments and libraries. For a loose-strand test, use the [existing strand power and data instructions](TONIGHT-BUILD.md#4-connect-the-illuminated-board). The strand can lie on the table.

Thread the strand from **I6 (LED 0)** to **B12 (LED 87)**. At the welcome screen the clock shows **3.00**, the score shows **0**, and the chef at **E6 (LED 44)** is bright white. The other 81 floor bulbs glow dim white. Covered LEDs **4, 15, 26, 40, 43 and 80** and spare LEDs **88–99** stay dark.

Controls follow the player-facing board. Press ACT to start. From **LED 16 (D1)**, push right to reach **LED 23 (D2)**. With a raw tomato or lettuce at **LED 82 (G12)**, push left to face the chopping board at **G11**, then press ACT to use it. To identify the running sketch over USB, send **M** in Serial Monitor at **115200 baud** and look for `V16 North & South Deli edit (2)`.

## V15 for the Arduino Uno

Open the [V15 sketch](OvercookedSketch_V15/OvercookedSketch_V15.ino) with all four companion files in the same folder. In Arduino IDE, install **Arduino AVR Boards** from Boards Manager. From Library Manager, install **Adafruit NeoPixel**, **hd44780 by Bill Perry**, and **SoftwareWire by Testato and Koepel** (tested with 1.6.0). Select **Arduino Uno**.

| Four-pin 5 V LCD | SDA | SCL | Default page |
|---|---|---|---|
| Order | D12 | D13 | Current order and plate |
| Kitchen | A4 | A5 | Chef's hands, stove and chopping board |

Connect both LCDs' VCC to 5V and GND to GND. Each has its own data and clock wires, so both backpacks can use the same address. With one detected LCD, it alternates pages every two seconds during normal play. With both absent, the button, clock, score and game still run. Set `SWAP_LCDS` to `true` to exchange the pages between two screens.

After upload, the timer should show **3.00** and the score **0**. Press ACT to start. One second later, look for **2.59**. The first order is bun and cooked meat, worth **20** points.

The [board layout](OvercookedSketch_V15/BoardLayout.h) uses the provisional 9 × 13 map. LED 0 enters under the edge counter at A2 and stays dark. Addresses 1–67 follow the walkable tiles. The other 32 LEDs stay off. When the team picks a final layout, copy its grid, start coordinates and firmware LED map from the planner export and assemble the strand in the exported order.

## Earlier V13 build

V13 runs a three-minute cooking game on an ELEGOO Uno R3. The **parallel LCD** shows the order and plate. The **I²C LCD** shows the chef's hands, stove and chopping progress. A four-digit 5461AS shows the clock as `3.00`, `2.59` … `0.00`, and three 5161AS displays show points. If the kitchen LCD is unavailable, the parallel LCD alternates between the two pages.

The [V13 assembly notes](BUILD-STATUS.md) record the earlier parallel-LCD wiring and the first clock connections. The [team handoff](TEAM-HANDOFF.md) lists later bench results.

### Build and upload V13

1. **Start with the [V13 build guide](TONIGHT-BUILD.md).** Each stage gives the exact connections and what you should see before moving on. Set out eight 1 kΩ, thirteen 220 Ω, and one 330 Ω resistor. A jumper to ground sets the contrast on the parallel order LCD. The kitchen LCD needs only four wires.
2. Install **Arduino AVR Boards**, **Adafruit NeoPixel**, **LiquidCrystal**, and **hd44780 by Bill Perry** in Arduino IDE. Open the [V13 sketch](OvercookedSketch_V13/OvercookedSketch_V13.ino) from its folder, select **Arduino Uno** and its USB port, then upload. Center the joystick and release ACT while the Uno starts up.
3. For a complete USB-powered playtest, leave the strand disconnected. Open Serial Monitor at **115200 baud** and send **M** to see the kitchen map. Move with the joystick and use ACT at the stations. Use the [physical board map](BOARD-ASSEMBLY.md) when you're ready to lay out the strand.

The [makerspace upgrade tracker](https://github.com/kuljot-singh/arduino-cooking-game/issues/1) lists parts to look for, including the recommended capacitor for the full strand's wall supply. The [individual segment tests](DisplayTests) have separate bench wiring for identifying the raw displays.

## V14 with two four-pin LCDs

Open the [V14 sketch](OvercookedSketch_V14/OvercookedSketch_V14.ino) in Arduino IDE for a build with two 5 V, 16×2 I²C LCDs. Both connect to the same 5 V and ground rails, with SDA on A4 and SCL on A5. Disconnect the parallel LCD wiring and keep the clock and score wiring as shown in the V13 guide.

The two LCDs need different I²C addresses. Use the library's `I2CexpDiag` example to check them. The lower address shows the order by default. Set `SWAP_LCDS` to `true` if the screens are physically reversed.

## Check a complete order

- At startup the timer should read `3.00` and the score should read `0`. Press ACT to start. The first order is bun and cooked meat, shown as `BM`.
- Face the bun crate and press ACT. Face the plating station and press ACT again. Get raw meat and put it on the stove. While you walk, LCD 2 should change from `Cook 5s` to `Ready 5s` after five seconds. Retrieve the meat before ten seconds total and add it to the plate.
- Face the bell and press ACT. Look for a green flash, a new order, and `20` on the score digits. The score panel has three positions and shows up to 999. Game scoring and the final LCD score retain the full value.
- Deposit lettuce or tomato at the chopping board, press ACT five times, then press once more to pick it up. Walk away after two presses and come back to verify the count persists. Holding ACT counts as one press.
- Time one full round while moving and interacting. The clock should stop at `0.00` after 180 seconds; the final points should stay visible. A new high score is saved at round end. Power-cycle and check the best score on the LCD.

The grid and station positions are provisional until checked on the assembled board. The [V12 wiring](DISPLAY-WIRING.md) is for the older two-parallel-LCD harness. The [V11 sketch](OvercookedSketch_V11/OvercookedSketch_V11.ino) is the earlier single-screen build.
