# V12 display wiring and bench tests

**Building with one parallel LCD and one I²C LCD?** Use the [V13 build guide](TONIGHT-BUILD.md). V12 below uses a different harness, including different connections on D11, D13, A4 and A5.

This guide matches [OvercookedSketch_V12](OvercookedSketch_V12/OvercookedSketch_V12.ino) and its [display scanner](OvercookedSketch_V12/TimerDisplays.h) on the ELEGOO UNO R3. The 5461AS shows the three-minute clock as `3.00`, `2.59`, and so on. Three 5161AS digits show the score. The first LCD keeps the order visible. The second shows the held item, cooking or burning state, and chop progress. The KWA-541CVB has its own bench test and is optional for the game.

## 1. Check the parts before wiring

| Use | Parts |
|---|---|
| Finished numeric display | One 5461AS, three 5161AS, one 74HC595 (16-pin DIP pin numbers below), eight **1 kΩ** resistors for the shared segment wires, six more **1 kΩ** resistors for the six active digit commons (14 total), and one **100 nF** ceramic bypass capacitor |
| Game controls and text | Uno R3, USB data cable, two 5 V parallel HD44780-compatible 16×2 LCDs, joystick, momentary normally-open ACT button, jumpers and breadboard. Verify both LCDs have a raw parallel header labeled RS, E and D4–D7. A four-pin SDA/SCL backpack uses different wiring. |
| LCD contrast and backlights | Two **220 Ω** backlight resistors for the wiring below. No contrast knob is needed for the first test. For adjustable-by-substitution contrast, allow one **1 kΩ** and one **100 Ω** fixed resistor per LCD. |
| Testing an isolated display | Eight **1 kΩ** resistors for either numeric display. Fifteen **1 kΩ** resistors for the full alphanumeric test. The original 470 Ω bench value also works. The same resistors can be reused between tests. |
| NeoPixel strand | Team’s 100-pixel strand and labeled **5 V DC, 4000 mA (4 A)** supply, a matching connector, **330–500 Ω** data resistance (two 1 kΩ resistors in parallel give 500 Ω), and **500–1000 µF** electrolytic rated at least **6.3 V** |

Count the passives and identify the LCD connectors on the bench. The supplied inventory confirms the shift register and bare LED models. The game circuit below needs no additional shift register, driver IC or digit transistors. The connector’s screw terminals carry power from the wall adapter. Confirm which is positive with a DC voltmeter before attaching the LED wires.

## 2. Test one bare display at a time

Use an isolated Uno, powered by USB. Disconnect the game harness and its external power supply, including the LCDs and strand. Upload the selected test with the display disconnected, unplug USB, and wire the part. Plug USB back in and open Serial Monitor at **9600 baud**. The test lights a single segment for 800 ms and prints its label. Compare the lit segment with the label. Unplug USB before changing displays or moving a digit-common jumper.

Look at the **front** with the decimal points at bottom right. Bottom pins count upward from left to right. Top pins continue counting from right to left. The rear view is mirrored. In all tables, a number in the **display** column is the physical leg of that LED package.

### Numeric tests

Connect each row through its **own 1 kΩ resistor**. Select only the display under test.

| Segment | Uno | 5161AS display pin | 5461AS display pin |
|---|---|---:|---:|
| A | D2 | 7 | 11 |
| B | D3 | 6 | 7 |
| C | D4 | 4 | 4 |
| D | D5 | 2 | 2 |
| E | D6 | 1 | 1 |
| F | D7 | 9 | 10 |
| G | D8 | 10 | 5 |
| DP | D9 | 5 | 3 |

- **5161AS.** Join its two internally common pins **3 and 8** to Uno GND for this test. Confirm A through G and the dot. [Single-digit test](DisplayTests/Walk5161AS/Walk5161AS.ino) · [XLITX drawing, p. 2](https://www.xlitx.com/datasheet/5161AS.pdf)
- **5461AS.** Ground one common at a time, leaving the other three open. Left to right the commons are **12, 9, 8, 6**. Test all four positions. The installed game uses the rightmost three positions for `M.SS`. [Four-digit test](DisplayTests/Walk5461AS/Walk5461AS.ino) · [XLITX drawing, p. 2](https://www.xlitx.com/datasheet/5461AS.pdf)

### KWA-541CVB alphanumeric test

Use a separate 1 kΩ resistor for **each** segment in the two segment groups below, including separate resistors for G1 and G2. Ground common pin **16** for the left character, then power off and move the jumper to common pin **11** for the right. Leave the other common and pin **3** open. This test exercises diagonals and verticals as well as numeric segments. [Alphanumeric test](DisplayTests/WalkKWA541CVB/WalkKWA541CVB.ino) · [Luckylight package and circuit, pp. 2–3](https://www.luckylight.cn/media/component/data-sheet/KWA-541CVB.pdf)

| Segment | Uno | Display pin | Segment | Uno | Display pin |
|---|---|---:|---|---|---:|
| A | D2 | 12 | H | D10 | 17 |
| B | D3 | 10 | J | D11 | 15 |
| C | D4 | 9 | K | D12 | 14 |
| D | D5 | 7 | L | D13 | 2 |
| E | D6 | 1 | M | A0 | 4 |
| F | D7 | 18 | N | A1 | 5 |
| G1 | D8 | 13 | DP | A2 | 8 |
| G2 | D9 | 6 | | | |

## 3. Rewire for the game with all power unplugged

Remove the bench wiring, **especially the grounded digit-common jumpers**. Load V12 from its own folder with the harness disconnected, then unplug USB before assembling the following circuit. Select **Arduino Uno** in Arduino IDE. The game uses **Adafruit NeoPixel**, **LiquidCrystal**, and the Uno core’s **EEPROM** library.

### Uno pin assignment

| Uno pin | V12 connection |
|---|---|
| D0 / D1 | USB serial RX / TX, respectively. Leave free. |
| D2 | Both LCDs DB7 (header pin 14) |
| D3 | Both LCDs DB6 (pin 13) and 74HC595 latch clock (pin 12) |
| D4 | Both LCDs DB5 (pin 12) and 74HC595 shift clock (pin 11) |
| D5 | Both LCDs DB4 (pin 11) and 74HC595 serial data (pin 14) |
| D6 | NeoPixel data via series resistor at strand |
| D7 | 5461AS minute common via 1 kΩ. Disconnect any V10 or hardware-test buzzer from D7. |
| D8 | 5461AS tens-of-seconds common via 1 kΩ |
| D9 | 5461AS seconds common via 1 kΩ |
| D10 | Score hundreds common via 1 kΩ |
| D11 | **Order** LCD E (header pin 6) |
| D12 | Both LCDs RS (header pin 4) |
| D13 | **Kitchen status** LCD E (header pin 6) |
| A0 | Score tens common via 1 kΩ |
| A1 | ACT switch to GND, internal pull-up |
| A2 / A3 | Joystick X / Y, respectively |
| A4 | Score units common via 1 kΩ |
| A5 | Leave open for V12’s random seed |
| Uno 5V / GND | Logic power and return for the two LCDs, joystick and 74HC595. Share ground with the strand supply. |

### Wire the 74HC595 and numeric packages

Identify the DIP pin-1 notch or dot. With the notch up, pin 1 is at upper left and the pins count counterclockwise. Wire **16 VCC** and **10 SRCLR/MR** to Uno 5V, **8 GND** and **13 OE** to GND. Put the **100 nF** ceramic capacitor (also labeled **0.1 µF** or **104**) directly across 16 and 8. The isolated display tests can be run while sourcing this part; they do not use the shift register. Wire **14 SER to D5**, **11 SRCLK to D4**, **12 RCLK to D3**. Leave **9 QH′** open. [TI 74HC595 pinout and output specifications](https://www.ti.com/lit/ds/symlink/sn74hc595.pdf)

Start each row below with one **1 kΩ resistor immediately after its 595 output**. Split the far end of that resistor to the named display pins. For example, QA → 1 kΩ → 5461AS pin 11 **and** pin 7 on each of the three 5161AS packages. Each row is a separate wire shared only by like-named segments.

| Segment | 595 output | 595 pin | 5461AS pin | Each 5161AS pin |
|---|---|---:|---:|---:|
| A | QA | 15 | 11 | 7 |
| B | QB | 1 | 7 | 6 |
| C | QC | 2 | 4 | 4 |
| D | QD | 3 | 2 | 2 |
| E | QE | 4 | 1 | 1 |
| F | QF | 5 | 10 | 9 |
| G | QG | 6 | 5 | 10 |
| DP | QH | 7 | 3 | Leave pin 5 open on all three score digits |

Then connect **one separate 1 kΩ resistor per active digit** in the following table. If the panel is already wired with six 470 Ω common resistors, those also work with V12. The cathode returns to an Uno pin. A direct GND jumper at any common would defeat digit selection.

| Physical digit, viewed from front | Display common | Series resistor | Uno |
|---|---:|---|---|
| 5461AS far left | 12 | Leave open; always blank | — |
| 5461AS second from left (minute and decimal point) | 9 | 1 kΩ | D7 |
| 5461AS third from left (seconds tens) | 8 | 1 kΩ | D8 |
| 5461AS far right (seconds units) | 6 | 1 kΩ | D9 |
| 5161AS left (score hundreds) | 3 and 8 joined on this package | 1 kΩ | D10 |
| 5161AS center (score tens) | 3 and 8 joined on this package | 1 kΩ | A0 |
| 5161AS right (score units) | 3 and 8 joined on this package | 1 kΩ | A4 |

### LCDs, joystick and ACT

Wire these connections on **each** parallel LCD. Read the header labels before counting pins.

| LCD header | Connect to |
|---|---|
| 1 VSS, 2 VDD | GND, Uno 5V, respectively |
| 3 VO | GND for first contrast test |
| 4 RS, 5 R/W | Uno D12, GND, respectively |
| 6 E | D11 on the order LCD; D13 on the status LCD |
| 7–10 DB0–DB3 | Leave open (4-bit interface) |
| 11, 12, 13, 14 (DB4–DB7) | Uno D5, D4, D3, D2, respectively |
| 15 A and 16 K | Uno 5V → 220 Ω → A; K → GND. Use a separate resistor on each backlight. Check the backlight labels on your module. |

Without a contrast knob, grounding VO gives maximum contrast on a standard 5 V LCD1602. If the background is too dark, power down, remove the VO–GND jumper and try **5V → 1 kΩ → VO → 100 Ω → GND** on that LCD (~0.45 V unloaded). Backlight wiring is separate from VO. Persistent blank text or a row of blocks also warrants checking RS, E, R/W and DB4–DB7. [Arduino LCD wiring and library](https://docs.arduino.cc/learn/electronics/lcd-displays/)

- **Parallax #27800 joystick**: L/R+ and U/D+ both go to Uno 5V, GND to GND, L/R to A2 and U/D to A3. For a 5 V joystick labeled VRx/VRy, use those as X/Y and leave SW open. Keep the stick centered at power-on.
- **ACT**: use two switch contacts that are open at rest and close when pressed. Connect one to A1 and one to GND. On a four-leg tactile switch, check continuity to find the switched pair.

### NeoPixel power

Power the Uno and logic via USB. With all power disconnected, connect the wall adapter’s **verified +5 V** and **negative** directly to the strand’s power and ground through a connector and wiring rated for the load. Connect that negative to Uno GND. Keep the adapter’s positive wire separate from the USB-powered Uno 5V rail. Carry the strand’s load in its power harness, clear of breadboard jumper rails. Put the 500–1000 µF capacitor across the strand supply at entry, stripe toward negative. Connect D6 through 330–500 Ω near the strand’s data connection. If using two 1 kΩ resistors in parallel, connect one end of both to D6 and the other end of both to the strand data input. These two resistors are additional to the 14 used in the numeric panel. [Adafruit NeoPixel power guide](https://learn.adafruit.com/adafruit-neopixel-uberguide/powering-neopixels) · [Power-up order and protection](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices)

For a **confirmed Adafruit #4917**, the copper-red conductor is +5 V, the middle is shared data, and the remaining one is ground. For a different 5 V addressable strand, follow its own markings, including DIN where marked. V12 assumes the provisional 100-pixel V11 layout. When ready, power the strand first, then USB; on shutdown, disconnect USB first. The team’s reported 4 A is the adapter rating. Actual voltage drop and peak load still need a bench check. [Adafruit #4917 identification](https://www.adafruit.com/product/4917)

## 4. How refresh works and what to check

The 595 drives **one segment letter at a time**. For example, while A is high, the Uno sinks only the digit commons whose numbers require A. Each selected Uno pin therefore carries the current of one segment. Its output latch stays LOW: output mode sinks current, input mode releases the cathode with its pull-up disabled. All commons are released before changing segment letters, writing either LCD, or sending each complete NeoPixel frame. LCD writes can change the 595 register because the wires are shared. The scanner latches a fresh one-bit pattern before re-enabling any common.

At a nominal 5 V and 1.8 V LED drop, one active digit draws about **1.6 mA** through 1 kΩ + 1 kΩ. Six digits sharing one illuminated segment letter draw about **2.74 mA total**, roughly **0.46 mA each** if the LEDs match. Thus the 595 sources only a few mA at a time and each Uno pin sinks at most a few mA in normal operation. TI specifies ±6 mA output drive for the HC595 at 5 V. With eight nominal 1 ms segment slots, the uninterrupted scan is about 125 Hz and each segment is lit at most one eighth of the time (~0.06–0.20 mA average in those examples). Shared-source loading, unequal LED drops, and blanking reduce apparent brightness. Verify legibility in the room before mounting displays behind acrylic. [TI 74HC595](https://www.ti.com/product/SN74HC595)

The scan is serviced from the main loop using elapsed microseconds. LCD rows and the LED board are updated when content changes. A 100-pixel RGB transmission takes about 3 ms with interrupts masked on the Uno. V12 retains V11’s free-running Timer1 game clock so round and cooking deadlines advance across those transmissions. Chopping advances on distinct ACT presses. [Adafruit NeoPixel timing](https://adafruit.github.io/Adafruit_NeoPixel/html/class_adafruit___neo_pixel.html)

1. **Before power**, check supply polarity, each resistor, unused display legs, and the absence of shorts between 5V and GND. Confirm the only switched common connections are the six in the table.
2. **Clock and score.** At the start, look for `3.00`, followed by `2.59`, and a score of `0` in the rightmost score digit. The dot belongs to the minute digit. A permanently lit or mirrored digit points to a common wire, pin orientation or leftover bench ground. A wrong stroke in several characters points to the shared segment wire.
3. **Two LCDs.** Confirm the order stays on LCD 1, then pick up an item and verify the change on LCD 2. If both LCDs mirror the same text, inspect the separate E wires. Faint extra segments during LCD updates warrant checking the six open-drain commons, the latch wire, both R/W connections and the shared-ground path.
4. **Under load.** Move while cooking meat and tapping ACT. Check for flicker, brownouts, or unreadable score changes through a board flash. Meat is cooked at 5 s and burnt at 10 s; early retrieval resets it to raw. Chopping needs five presses after deposit. Check clock expiration at 180 s, a score increase after correct submission, and a power-cycle high-score check after finishing a round.
5. **If brightness is inadequate**, keep the resistor network in place and first test with a clear view or a shaded bezel. A dedicated driver gives a stronger and steadier display for demanding lighting. An external MAX7219 supports up to eight common-cathode numeric digits, supplies regulated segment current and scans independently. It requires extra hardware, a current-set resistor, supply bypassing, and a different wiring map and firmware backend. A conventional whole-digit multiplexer with a 595 needs six current-rated low-side transistor channels (one per active common) plus sufficient selection signals or another 595. Both alternatives can preserve the existing gameplay. The installed segment-by-segment circuit above already fits one 595. [MAX7219 specifications](https://www.analog.com/en/products/max7219.html)
