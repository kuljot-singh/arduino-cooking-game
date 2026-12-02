# Arduino cooking game

V13 runs a three-minute cooking game on an ELEGOO Uno R3. The **parallel LCD** shows the order and plate. The **I²C LCD** shows the chef's hands, stove and chopping progress. A four-digit 5461AS shows the clock as `3.00`, `2.59` … `0.00`, and three 5161AS displays show points. If the kitchen LCD is unavailable, the parallel LCD alternates between the two pages.

**Picking up the physical build?** Both LCDs, the yellow ACT button and joystick movement work. The clock is partially wired. Start with the [December 2 assembly handoff](BUILD-STATUS.md) to see the last confirmed wires and exactly where to resume.

## Build and upload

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
