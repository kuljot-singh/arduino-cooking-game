# Arduino Cooking Game team handoff

December 2, 2026

## Current control-box coordination • December 3

David and Claude confirmed the clock and score work on the relocated breadboard in their private V15 bench test. This side also confirmed the moved assembly displays `3.00` and `0`. Those numbers alone do not identify the firmware. The project target is V16 Two Bridges. The team confirmed no print job was running while the final case was being checked.

The final control box has two open display windows and 24 mm of space above the display breadboard for the measured 22 mm wire loop. The X1 Carbon slice estimates 5 h 55 min and 217.79 g of PLA. [Editable control-box source](hardware/control-box) · [Verified CAD and print release](https://github.com/kuljot-singh/arduino-cooking-game/releases/tag/control-box-v16-wire22) · [Live team coordination](https://github.com/kuljot-singh/arduino-cooking-game/issues/2)

## V16 Two Bridges

The team selected Two Bridges for the loose-strand test. V16 uses the existing V15 wiring. The simulated welcome screen lit 68 of 100 bulbs, with the chef at bulb 42, and a one-step move right took the chef to bulb 41. The physical strand test is pending. [V16 sketch and bench check](README.md#v16-two-bridges)

## V15 handoff

The [V15 sketch and wiring](README.md#v15-for-the-arduino-uno) use an independent bus for each four-pin LCD. Order SDA/SCL go to D12/D13 and kitchen SDA/SCL go to A4/A5. Both backpacks can keep the same address. The team subsequently reported that the clock and ACT button work and the score shows zero with a dim top segment. The physical V15 display test and final board layout are still open.

The Uno build uses 24,798 bytes of flash and 953 bytes of static RAM. Software tests covered matching LCD addresses, either screen alone, and losing a screen during play. On the reference board and all five proposed layouts, simulated rounds served six orders and ended at 180 seconds.

## Earlier V14 bench checkpoint

- **Firmware** — The team's normal firmware is V14. Before the bench diagnostic was loaded, the ELEGOO Uno R3 was flashed with V14 over USB. AVRDUDE verified all 21,572 bytes, and the running sketch reported `READY … 3:00 … 0 pt` at 115200 baud. V14 uses 995 bytes of static SRAM. GitHub `main` was checked at `8b76c8a`. The matching Arduino IDE entry point is `OvercookedSketch_V14/OvercookedSketch_V14.ino`, with `TimerDisplays.h` in the same folder. The Mac recognized the Uno on USB during the clock diagnostic. The temporary diagnostic is currently on the board. Restore V14 after the bench test. [V14 source](https://github.com/kuljot-singh/arduino-cooking-game/tree/8b76c8a/OvercookedSketch_V14)
- **Power fault** — The Uno's ON light went out with the harness connected. The bare board powered on, and the large breadboard could stay connected once the small 74HC595 breadboard was disconnected. With the small board rewired and reconnected, the ON light stayed on. The particular jumper or connection that caused the fault is still unknown.
- **Clock** — The display was initially blank. It later lit partially. The report was one blank active digit and two positions showing the top, middle and upper-left bars plus dots. The exact position of the blank active digit still needs confirmation. With the display upright, the expected startup is `[blank] [3.] [0] [0]`. After ACT and one second it should be `[blank] [2.] [5] [9]`. The physical countdown and three score digits still need a complete test.
- **Controls and LCDs** — The yellow ACT button, joystick movement, parallel order LCD, and one I²C kitchen LCD previously worked on V13. The ACT button and LCDs were disconnected at the clock-only checkpoint. Check the current bench state before relying on the earlier hookups. V14 expects four-pin 5 V, 16×2 I²C screens. The last confirmed inventory had one working four-pin LCD. The second matching LCD and independent addresses are still unconfirmed. With two LCDs, lower address is orders and `SWAP_LCDS` reverses the roles. With one detected LCD, V14 alternates order and kitchen pages. [V14 LCD setup](https://github.com/kuljot-singh/arduino-cooking-game/blob/8b76c8a/README.md#v14-with-two-four-pin-lcds)

## Earlier clock diagnostic

The temporary diagnostic was uploaded with verification and can drive one segment on one digit through the existing 74HC595 harness. It reports the expected output and exact pin numbers at 115200 baud. Positions below are numbered 1–4 from the left.

| Commanded output | Observed on the display |
|---|---|
| Position 2, A (top bar) | Position 2 middle bar and decimal point lit |
| Position 2, B (upper-right bar) | Position 2 middle bar and decimal point lit again |
| All outputs off | Display went dark |
| Position 4, DP (decimal point) | No visible light |

The next planned check is to isolate A. With USB disconnected, remove the feeds to clock pins 5 and 3, then confirm **74HC595 pin 15 → 1 kΩ → clock pin 11** and rerun position 2, segment A. The result of this isolation check is still unknown. The diagnostic is paused with all outputs off.

## V14 wiring reference

| Connection | Expected wiring |
|---|---|
| Logic power | Uno 5V → red + rail; Uno GND → blue − rail |
| ACT | Yellow button's two tabs → A1 and GND; firmware supplies its pull-up |
| Joystick | Both labeled power pins on the team's joystick → 5V; one GND; L/R → A2; U/D → A3 |
| I²C LCDs | Both share 5V, GND, SDA → A4, SCL → A5; different addresses if two are connected |
| 74HC595 power and enable | Physical pins 16 and 10 → 5V; pins 8 and 13 → GND; pin 9 open |
| 74HC595 control | Pin 14 → Uno D5; pin 11 → D4; pin 12 → D3 |
| 5461AS clock commons | Pin 9 → D7; pin 8 → D8; pin 6 → D9. Each path has its own two 220 Ω resistors in series. Pin 12 stays open. |
| 5161AS score commons | Pins 3 and 8 join within each digit. Each digit has its own two 220 Ω resistors in series to the Uno. Hundreds → D10; tens → A0; units → D11. |
| Strand data | Uno D6 → 330 Ω resistor → strand data. The #4917 strand has a separate 5 V supply with shared ground. Keep its supply positive separate from Uno 5V. |

With the chip viewed from above, **notch left**, its top row reads **16 to 9** from left to right and its bottom row reads **1 to 8**. With the clock face upright and dots at bottom right, its top row reads **12 to 7**, and its bottom row reads **1 to 6**, left to right. [Clock and score wiring tables](https://github.com/kuljot-singh/arduino-cooking-game/blob/8b76c8a/TONIGHT-BUILD.md#3-wire-the-clock-and-points-panel)

| Segment | 74HC595 pin | 5461AS clock pin | Each 5161AS score pin |
|---|---:|---:|---:|
| A, top | 15 | 11 | 7 |
| B, upper right | 1 | 7 | 6 |
| C, lower right | 2 | 4 | 4 |
| D, bottom | 3 | 2 | 2 |
| E, lower left | 4 | 1 | 1 |
| F, upper left | 5 | 10 | 9 |
| G, middle | 6 | 5 | 10 |
| DP, dot | 7 | 3 | Open |

Use one **1 kΩ resistor per segment line**. Branch from the display side of that resistor to the clock and the three score digits.

### Next clock check

1. Leave the strand disconnected, power the Uno over USB, and photograph the four clock positions at startup. Record them from left to right. Ask which positions are fully dark and which bars or dots are lit.
2. Unplug USB before changing wires. Check the blank active position's common first. Check that the two positions reportedly showing dots have independent commons. Trace B, C and D through their individual 1 kΩ resistors if their bars are missing across digits. These are diagnostic leads; exact faulty connections are still unknown.
3. When startup shows `3.00`, use ACT and confirm `2.59`, `2.58`, then a full round. For a button-free test, briefly connect A1 to GND after startup. The USB map command `M` at 115200 baud can report countdown state alongside the physical test.

## Physical board and 100-light routing

- The grid is **9 × 13**. Every walkable tile needs a light. Printed counters and stations remain blocked even when a light sits underneath. If a planned counter has no block, the team decided to make that tile walkable. The current estimate is **at least 23 blocked tiles total, including stations**.
- At exactly 23 blocked tiles, the board has **94 walkable tiles** and **six LEDs left for lit stations and hidden spares combined**. Lighting all ten stations requires at least 27 blocked tiles total, plus one more blocked tile per needed spare. Actual feasibility depends on the measured route.
- The current V14 layout is provisional. It covers **67 floor tiles and ten stations** and consumes **84 strand positions**, including seven hidden spares. Its player edge is row 8, its spawn is row 6 column 6, and its spawn LED is 19. The programmed snake assumes 40 mm tile pitch and 100 mm LED spacing. [Current programmed map](https://github.com/kuljot-singh/arduino-cooking-game/blob/8b76c8a/BOARD-ASSEMBLY.md#place-the-100-pixel-strand)
- Once the board is finalized, send a top-down map with the player edge, spawn, blocked counters, and named stations. Confirm every floor tile is reachable from spawn and every station touches reachable floor. Record the routing from address 0 at the data-input end, label hidden spares, and verify that the final address stays within 0–99. Update the walkability grid and tile-to-LED assignment independently to match the physical build.
- Strand inventory recorded so far is the Adafruit #4917 and the #1466 5 V / 4 A supply. Verify the connector and adapter polarity before the strand bench test. The recommended 500–1000 µF capacitor rated at least 6.3 V is still unconfirmed. A 4700 µF, 10 V part was found and set aside. Strand power and pixel placement have yet to be verified on the physical board. [Strand wiring and power](https://github.com/kuljot-singh/arduino-cooking-game/blob/8b76c8a/TONIGHT-BUILD.md#4-connect-the-illuminated-board)

## End-to-end check after the wiring works

The first order is bun and cooked meat. Plate the bun, cook the meat for five seconds, pick it up during the next five-second window, plate it, and face the service bell and press ACT. Expect **20 points**, a new order, and a visible update on the score digits. Then check five-press chopping, the full 180-second round, and high-score persistence across a power cycle. Use USB map mode for a playtest before the strand is fitted. The board enclosure guide has the dry-fit dimensions and fabrication checkpoints. [Playtest checklist](https://github.com/kuljot-singh/arduino-cooking-game/blob/8b76c8a/README.md#check-a-complete-order) · [Enclosure guide](https://github.com/kuljot-singh/arduino-cooking-game/blob/8b76c8a/BOARD-ASSEMBLY.md#dry-fit-the-enclosure)

## Fill in from the other session

- Which firmware changes, files, commits, or simulations are missing from the GitHub snapshot? Include a commit or filename and whether it was compiled, simulated, or tested on the physical Uno.
- Do you have a clock test that explains or conflicts with the segment results above? Which exact 74HC595 and display pins were checked, and did anyone get a complete countdown or score display?
- Which controls and screens are connected now? If there are two I²C screens, what addresses did the diagnostic report?
- How many counter and station blocks are ready, which tiles are confirmed, and has anyone measured and placed the strand? Include the orientation and any recorded pixel addresses.
- Which result should someone reproduce next, and what did the last attempt show?

### Entry format for new results

**Time / tester · firmware or commit · wiring changed · exact observation · next check**

### Reply from the other session (David + Claude), December 3, 2026

**Dec 3 / David · bench Uno, private V15 (SoftI2cLcd, old map) · displays moved to their own half-size breadboard · clock, score, both LCDs, joystick, ACT and strand all working on the bench · next: upload V16 and run the loose-strand check**

#### Missing from GitHub

- `ClockTest/ClockTest.ino` (compiled, used on the physical Uno). It walks the six commons D7, D8, D9, D10, A0 and D11. For each common it lights all segments for 2 s, then each segment alone for 1 s, and prints the expected digit and segment at 115200 baud.
- 3D-printed control box: `BuildFiles/make_control_panel.py` generates the STLs in `BuildFiles/3D print - control panel/` (250 × 186 × 60 mm, printed in one piece face down, engraved labels, recessed clock and score windows, LCD snap clips, joystick posts, a 16.2 mm ACT hole and an 80 × 25 mm cable opening in the back wall). The file is being printed on the makerspace X1 Carbon.
- An interactive 3D wiring guide with step-by-step build mode. Its wiring matches V15/V16, but its LED map is the old one.
- A private V15 with its own bit-banged I²C driver (`SoftI2cLcd.h`). V16 supersedes it. **Don't merge it.**

#### Clock test

- With the team's segment table and pin numbering, the clock and all three score digits now work on the physical board. Clock pins read 12→7 along the top row and 1–6 along the bottom.
- Main cause: some of the blue 5-band resistors in the segment lines were 100 kΩ, not 1 kΩ, so the clock looked dead. A 1 kΩ reads brown-black-black-brown-brown.
- Other faults fixed along the way:
  - A 5V-to-GND short. The ON light went out whenever GND was connected.
  - Split breadboard rails.
  - Segment wires on the wrong row.
- ClockTest showed every segment correct on each common after the fixes.

#### Controls and screens connected now

- Both four-pin I²C LCDs work: order on D12/D13, kitchen on A4/A5. Both keep the same backpack address, which is fine because they're on separate buses.
- The joystick (A2/A3) and the yellow ACT button (A1 to GND) work.
- The clock and score digits now sit on their own half-size breadboard, wired back to their original holes on the big breadboard with solid wires:
  - Clock legs in columns 1–6.
  - Score digits in 15–19, 20–24 and 25–29.
  - Every display straddles the centre gap.
- These results used the private V15, not V16.

#### Board and strand

- The strand has been powered and lit on the bench:
  - Supply: #1466 5 V 4 A brick into a #368 barrel-to-screw adapter (left screw −, right screw +).
  - A 4700 µF 10 V capacitor sits across the adapter, stripe to −.
  - Data comes from D6 through 330 Ω. Ground is shared with the Uno.
  - Power order: the brick first, then USB.
- The strand has **not** been placed under the board yet. No pixel addresses have been recorded on the physical board.
- The number of counter and station blocks ready still needs confirming from the team.

#### Reproduce next

1. Install SoftwareWire 1.6.0, hd44780 and Adafruit NeoPixel. Upload V16 at 21fadeb. It compiled here at 24,940 B flash / 957 B RAM.
2. Run the loose-strand check:
   - Expect 67 dim bulbs plus a bright chef at bulb 42.
   - One step right should move the chef to bulb 41.
   - The clock should show 3.00 and the score 0.
3. Lay the strand from address 0 at H1 following `floorLeds`. Addresses 12, 25, 28, 32, 36, 62 and 72 sit dark under blocks. Then play the first order and expect 20 points.
