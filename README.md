# Arduino cooking game

V12 runs a three-minute cooking game on an ELEGOO Uno R3. The four-digit 5461AS shows the round clock as `3.00`, `2.59` … `0.00`. Three 5161AS digits show the score. The first LCD1602 holds the order and plate status. The second shows the chef's hands, stove and chopping board.

## Build and upload

1. Check the [wiring guide](DISPLAY-WIRING.md) before connecting the game. The [board assembly guide](BOARD-ASSEMBLY.md) shows how to place the grid, stations and individual pixels. The layout uses one 74HC595, two **parallel 5 V LCD1602s**, a shared segment bus with eight 1 kΩ resistors, and six more 1 kΩ digit resistors (14 total). Put a 100 nF (0.1 µF) ceramic capacitor across the shift register’s power pins. The first digit of the four-digit package stays blank because the clock uses one digit for minutes.
2. Use the [standalone display tests](DisplayTests) on a separate, USB-powered bench circuit. Each sketch lists its own wiring at the top. Restore the game wiring with power disconnected.
3. Install **Arduino AVR Boards**, **Adafruit NeoPixel**, and **LiquidCrystal** in the Arduino IDE. EEPROM is included with the Uno board package. Open [OvercookedSketch_V12.ino](OvercookedSketch_V12/OvercookedSketch_V12.ino) from its folder so the IDE also loads [TimerDisplays.h](OvercookedSketch_V12/TimerDisplays.h).
4. Select **Arduino Uno** and the Uno's USB port. Click **Verify**, then **Upload**. Release the joystick and the separate ACT button during reset. Keep the pixel supply and Uno USB power connected as described in the wiring guide.

## Check a complete order

- At startup the timer should read `3.00` and the score should read `0`. Press ACT to start. The first order is bun and cooked meat, shown as `BM`.
- Face the bun crate and press ACT. Face the plating station and press ACT again. Get raw meat and put it on the stove. While you walk, LCD 2 should change from `Cook 5s` to `Ready 5s` after five seconds. Retrieve the meat before ten seconds total and add it to the plate.
- Face the bell and press ACT. Look for a green flash, a new order, and `20` on the score digits. The score panel has three positions and shows up to 999. Game scoring and the final LCD score retain the full value.
- Deposit lettuce or tomato at the chopping board, press ACT five times, then press once more to pick it up. Walk away after two presses and come back to verify the count persists. Holding ACT counts as one press.
- Time one full round while moving and interacting. The clock should stop at `0.00` after 180 seconds; the final points should stay visible. A new high score is saved at round end. Power-cycle and check the best score on the LCD.

The [V11 sketch](OvercookedSketch_V11/OvercookedSketch_V11.ino) is the earlier single-LCD build. The game grid and station locations in V12 still use the provisional physical map.
