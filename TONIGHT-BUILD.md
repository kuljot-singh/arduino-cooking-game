# Wire the Uno cooking game

**First time using a breadboard?** The [three-page wiring diagrams](V13-first-wires.pdf) show the first two jumpers, every pin on the order LCD, the contrast jumper, the ACT button, the joystick and the kitchen LCD. Start with page 1 while USB is unplugged.

Use **V13** for this build. The bare 16-pin LCD shows the order. The four-pin I²C LCD shows what the chef holds and what is happening at the stove and chopping board. The 5461AS shows the three-minute game clock, and three single digits show points.

**For tonight, USB powers a complete playable version.** Wire the controls and both screens, then add the clock and points. Your computer can show the kitchen map while the joystick and ACT control the game. The last stage covers the separate wall supply for the physical strand and the capacitor to look for before lighting all 100 pixels.

## Set out these parts

| For | Take from the kit |
|---|---|
| Controller | ELEGOO Uno R3, USB Type-B data cable, both breadboards and jumpers |
| Controls | Analog joystick module, one tactile pushbutton for ACT |
| Text | Parallel LCD1602, one jumper for contrast, 16×2 LCD with its attached I²C backpack |
| Numbers | One 5461AS four-digit display, three 5161AS single digits, one 74HC595 |
| Resistors | **8 × 1 kΩ**, **13 × 220 Ω**, **1 × 330 Ω**. Twelve of the 220s make six pairs. The thirteenth serves the parallel LCD backlight. The 330 goes on the strand data wire. |
| Board lights | Adafruit #4917 strand, Adafruit #1466 5 V / 4 A supply and the female barrel-to-screw adapter, once its polarity and fit are verified |

Count the resistors first. Those totals fit the kit's original quantities. Read from the end away from the tolerance band. On four-band resistors, brown–black–red is 1 kΩ, red–red–brown is 220 Ω, and orange–orange–brown is 330 Ω. On five-band resistors, the corresponding first four bands are brown–black–black–brown, red–red–black–black and orange–orange–black–black.

Power everything off before changing wiring. On a breadboard, the short groups of five holes share a contact. The center trench separates the two sides. Long power rails can be split halfway. Bridge the sections you use. Make one **logic +5 V** rail from Uno **5V** and one **logic ground** rail from Uno **GND**. If you use both breadboards, carry these two rails across. Keep the strand's high-current power leads off these rails.

## 1. Load the game and test the controls with the order LCD

1. With the Uno by itself, connect USB. In Arduino IDE, select **Arduino Uno** and its USB port. In Library Manager install **Adafruit NeoPixel** by Adafruit, **LiquidCrystal** by Arduino/Adafruit, and **hd44780** by Bill Perry. The Uno board package provides Wire and EEPROM. [LCD backpack library](https://github.com/duinoWitchery/hd44780)
2. Open the game sketch in its own folder so Arduino IDE also loads its header. Click **Upload**, wait for completion, then unplug USB. [V13 game sketch](OvercookedSketch_V13/OvercookedSketch_V13.ino)
3. Wire the **bare parallel LCD** by its printed pin labels. Seat its header firmly. If it has only empty plated holes, it needs a fitted header or soldered wires before a reliable breadboard test.

| Parallel LCD pin | Connect to |
|---|---|
| 1 VSS / GND | Logic ground |
| 2 VDD / VCC | Logic +5 V |
| 3 VO / V0 | **B4 → − rail** for maximum contrast. B4 shares the row with LCD pin 3 when VSS is in A2. Use the same ground rail as B2. |
| 4 RS | Uno **D12** |
| 5 R/W | Logic ground |
| 6 E / EN | Uno **D13** |
| 7–10, DB0–DB3 | Leave open |
| 11 DB4, 12 DB5, 13 DB6, 14 DB7 | Uno **D5, D4, D3, D2**, in that order |
| 15 A / LED+ | Logic +5 V → **220 Ω** → A |
| 16 K / LED− | Logic ground |

4. Wire joystick **GND → ground, +5V / VCC → logic +5 V, VRx → A2, VRy → A3**. Leave **SW** open. For ACT, seat the tactile button across the breadboard trench. Connect **A1** to one contact and **GND** to the contact that joins it *only while pressed*. A four-leg button is two internally connected pairs. A diagonally opposite pair on a standard four-leg tact switch works. The sketch supplies its pull-up.
5. Center the stick, release ACT, and reconnect USB. Look for **COOKING GAME** and **1 LCD: press ACT**. Press ACT once. With just this LCD connected, the order and kitchen information take turns appearing every two seconds during play. You can run this test with the strand and numeric displays unplugged. [Arduino parallel LCD wiring](https://docs.arduino.cc/learn/electronics/lcd-displays/)

If the first LCD is unreadably dark, unplug USB. For a lower fixed contrast voltage, remove the B4-to-ground jumper and connect **+ rail → 1 kΩ → B4**, then **another hole in that same group (C4) → 100 Ω → − rail**. If you find the 10 kΩ knob, an adjustable option is to remove the fixed contrast wiring, connect the middle knob leg to B4, and connect its two outer legs to + and −.

### Play with the strand unplugged

Leave the strand power and its D6 data lead disconnected. Open **Tools → Serial Monitor** in Arduino IDE, select **115200 baud**, enter **M**, and click **Send**. Opening the monitor can reset the Uno, so open it before starting your round. Release the stick, then press the physical ACT button to start. The map shows the chef as a facing arrow. Move with the joystick and turn toward a station. The monitor reports where you're standing and what's directly ahead. Send **M** again to redraw the map or **Q** to silence it. Display rows and columns start at zero, matching the [physical placement map](BOARD-ASSEMBLY.md#place-the-100-pixel-strand).

**Your first 20 points.** The first order is `BM` (bun and cooked meat). Stand next to **B** and point the joystick toward it, then press ACT to take a bun. Face **P** and press ACT to plate it. Get meat at **M**, leave it on the stove at **K**, and pick it up while the kitchen page says **Ready**. Plate the cooked meat at **P** and press ACT facing **S**, the service bell. The score should change from 0 to 20.

## 2. Add the kitchen LCD

Unplug USB. Identify the four-pin backpack by the labels soldered to the back of the second screen. Confirm the module is a **5 V HD44780-compatible 16×2** with a supported expander, commonly marked PCF8574, PCF8574A or MCP23008. Follow the **labels** because header order varies by board.

| Backpack pin | Connect to |
|---|---|
| GND | Logic ground |
| VCC on the verified 5 V module | Logic +5 V |
| SDA | **A4** |
| SCL | **A5** |

Reconnect USB with the joystick centered. V13 detects a supported backpack at boot. The first screen should say **ACT to start**, and the second should show the best score and **Face + press ACT**. Adjust the small contrast trimmer on the backpack itself and press ACT. The first LCD should now show **Order** and the second should show **Hand**, **Stove** and **Chop**. On the Uno the header labeled SDA/SCL repeats A4/A5. Each signal needs just one wire.

If only the first screen works, check the backpack's power labels, SDA/SCL and contrast. To test the second screen independently, select **File → Examples → hd44780 → ioClass → hd44780_I2Cexp → I2CexpDiag**, upload it, and open Serial Monitor at **9600 baud**. It tests the address and LCD communication. Re-upload V13 afterward. To play with one screen while troubleshooting, power down, remove the backpack's four wires, and restart. [Backpack diagnostic sketch](https://github.com/duinoWitchery/hd44780/blob/master/examples/ioClass/hd44780_I2Cexp/I2CexpDiag/I2CexpDiag.ino)

## 3. Wire the clock and points panel

Power off. With the red **front** of each display facing you, orient the dots at bottom right. Pin 1 is bottom left. The lower row counts left to right (1–5 on each single digit, 1–6 on the four-digit). The upper row counts back from the right (6–10 and 7–12 respectively). Looking from the rear reverses left and right. Set the three single digits in hundreds, tens, units order. [5161AS drawing, p. 2](https://www.xlitx.com/datasheet/5161AS.pdf) · [5461AS drawing, p. 2](https://www.xlitx.com/datasheet/5461AS.pdf)

```text
5161AS front                5461AS front
10  9  8  7  6              12 11 10  9  8  7
┌────────────┐              ┌─────────────────┐
│      8.    │              │  8.  8.  8.  8. │
└────────────┘              └─────────────────┘
 1  2  3  4  5               1  2  3  4  5  6
```

If the package markings differ or you want to check them first, use the standalone segment walks on an isolated USB-powered Uno. Each sketch's opening comment lists the exact test wires and resistors. Unplug the game harness while running them. Remove **every** bench-test jumper, especially the direct-to-ground digit-common wire, before uploading V13 and wiring the game. [Four-digit walk](DisplayTests/Walk5461AS/Walk5461AS.ino) · [Single-digit walk](DisplayTests/Walk5161AS/Walk5161AS.ino)

### Connect the 74HC595

Place the 16-pin chip across the breadboard trench. Viewed from above with the notch up, its left side counts **1 to 8** downward, and the right side counts **9 to 16** upward. Keep the power and ground connections short.

| 74HC595 physical pin | Connect to |
|---|---|
| 16 VCC and 10 SRCLR / MR | Both to logic +5 V |
| 8 GND and 13 OE | Both to logic ground |
| 14 SER / DS | Uno **D5**, shared with order LCD DB4 |
| 11 SRCLK / SHCP | Uno **D4**, shared with order LCD DB5 |
| 12 RCLK / STCP | Uno **D3**, shared with order LCD DB6 |
| 9 QH′ / Q7S | Leave open |

### Connect eight segment wires

For each row, run the **595 output → one 1 kΩ resistor → all the display legs in that row**. Make the split on the display side of that resistor. For example, pin 15 on the 595 feeds a single 1 kΩ resistor, whose far end goes to clock pin 11 **and** pin 7 on all three singles. Keep each row separate.

| Segment | 595 output (chip pin) | 5461AS clock pin | Pin on each 5161AS score digit |
|---|---|---:|---|
| A (top) | QA (15) | 11 | 7 |
| B (upper right) | QB (1) | 7 | 6 |
| C (lower right) | QC (2) | 4 | 4 |
| D (bottom) | QD (3) | 2 | 2 |
| E (lower left) | QE (4) | 1 | 1 |
| F (upper left) | QF (5) | 10 | 9 |
| G (middle) | QG (6) | 5 | 10 |
| DP (decimal point) | QH (7) | 3 | Leave pin 5 open on each single |

### Connect six digit commons

For each active digit, wire **display common → 220 Ω → 220 Ω → Uno pin**. Two 220s end-to-end give 440 Ω. The joined resistor ends get their own breadboard row, isolated from the other chains. For each single digit, connect its pins 3 and 8 to the *same* chain. Leave the different digits' commons independent.

| Position, seen from front | Display common | Uno pin after its resistor pair |
|---|---|---|
| 5461AS far left | Pin 12 | Leave open. The clock uses the rightmost three places. |
| 5461AS second, minutes and dot | Pin 9 | **D7** |
| 5461AS third, seconds tens | Pin 8 | **D8** |
| 5461AS fourth, seconds units | Pin 6 | **D9** |
| 5161AS left, score hundreds | Pins 3 and 8 | **D10** |
| 5161AS center, score tens | Pins 3 and 8 | **A0** |
| 5161AS right, score units | Pins 3 and 8 | **D11** |

Plug in USB and press ACT. Look for **3.00**, followed by **2.59**, and a single **0** on the right of the score panel. The other score positions light when the score grows. A wrong stroke across several positions points to a shared segment wire. A digit that's always lit points to a grounded common. If the clock looks mirrored, check the front-facing pin numbers and common order.

This circuit drives one segment letter at a time. With just one digit using that letter, its 1 kΩ segment resistor and 440 Ω return limit the current to about **2.2 mA** at 5 V and a typical 1.8 V LED drop. When several digits use it, they share the 1 kΩ source. Try the display in game-room lighting and through your intended cover. Keep all resistors in place. A 100 nF bypass capacitor for the 595 and a display driver for greater brightness are on the team's list. [TI 74HC595 specifications](https://www.ti.com/lit/ds/symlink/sn74hc595.pdf) · [Makerspace upgrade tracker](https://github.com/kuljot-singh/arduino-cooking-game/issues/1)

## 4. Connect the illuminated board

The Uno and the strand have separate positive supplies and share a ground. The included **5 V / 4 A** adapter powers the strand. Its 4 A rating is how much current it can supply. The Uno, LCDs, joystick and shift register continue to run from USB.

```text
Computer USB ─────── Uno USB socket
Uno 5V ───────────── logic +5 V rail
Uno GND ──────────── logic ground rail
Uno D6 ─── 330 Ω ─── strand data (middle wire)

Wall adapter (+) ─── strand +5 V
Wall adapter (−) ─┬─ strand GND
                  └─ Uno GND (shared ground)
```

1. Leave USB and the wall supply unplugged. The supply has a **5.5 × 2.1 mm, center-positive** barrel plug. Identify the female adapter with a matching socket and two screw terminals. Verify which terminal is positive from the adapter markings or a DC voltage measurement with the strand disconnected. If its terminals are unmarked and you cannot determine polarity, finish the USB tests and leave the plug disconnected. [Adafruit #1466 supply](https://www.adafruit.com/product/1466)
2. On the identified #4917 strand, **coppery-red wire → +5 V**, **middle wire → data**, **remaining wire → GND**. With power off, trace the wires through the attached connector to identify each contact. The pixel addresses are fixed and the data line is shared along the whole strand. Use a secure connector or exposed, tinned conductor. The coating on the thin strand wires insulates them. [Adafruit #4917 wiring and connector](https://www.adafruit.com/product/4917)
3. Route the two strand power leads directly to the screw adapter with the strand's own harness or suitably rated power leads. Add a separate ground jumper from the adapter **negative** to Uno **GND**. Put the **330 Ω** resistor between Uno **D6** and the strand's middle/data wire near the strand. Keep the adapter **positive** isolated from the Uno 5V rail. Keep the 9 V battery, breadboard power module and Uno barrel jack out of this circuit.
4. **Before powering the strand**, Adafruit recommends a **500–1000 µF capacitor rated at least 6.3 V** at the strand power entry to absorb voltage transients. Your inventory has no confirmed part in that range. With the listed parts alone, use the USB map for play and leave the strand's power and data disconnected. When you have the capacitor, fit it across the strand supply with its negative stripe toward ground, connect everything with power off, then apply strand power first and USB second. Disconnect USB first at shutdown. [Adafruit power and connection guidance](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices)

## Uno pin checklist

| Uno pin | Connection | Uno pin | Connection |
|---|---|---|---|
| D0 / D1 | Free for USB serial | D9 | Clock seconds units |
| D2 | Order LCD DB7 | D10 | Score hundreds |
| D3 | Order LCD DB6 + 595 latch | D11 | Score units |
| D4 | Order LCD DB5 + 595 shift clock | D12 | Order LCD RS |
| D5 | Order LCD DB4 + 595 data | D13 | Order LCD E |
| D6 | 330 Ω to strand data | A0 | Score tens |
| D7 | Clock minutes | A1 | ACT to ground |
| D8 | Clock seconds tens | A2 / A3 | Joystick X / Y |
| 5V / GND | Logic supply and ground | A4 / A5 | Kitchen LCD SDA / SCL |

All six clock/score selections in this checklist go through their 440 Ω chains. The kit's buzzer, single LEDs, alphanumeric displays and motors can stay in the box for this build.

## Check on the physical board before fastening anything

- **Movement and map.** The joystick calibrates on reset. Start a round with it centered. Pixel **19** is the chef's start. Walk in all four directions. Face the left chopping station (**55**) and right stove (**45**). Check the spare and hidden pixels against the placement drawing. The strand routing is provisional until it matches your board. [Board placement map](BOARD-ASSEMBLY.md#place-the-100-pixel-strand)
- **Screens and game.** Pick up meat. Check the held item on the kitchen LCD and the recipe on the order LCD. On the stove, raw meat cooks after 5 seconds and burns after 10 seconds total. Picking it up early returns raw meat. At the chopping station, deposit a tomato or lettuce and press ACT five more times. Walk away mid-chop and return to verify the count persists. Submit a matching plate and check the score digits.
- **Power and timing.** Check for resets, garbled LCD text, and flicker when a board flash and screen change happen together. Confirm that the clock reaches zero after three minutes. Try a restart and a power cycle after a high-scoring round. If adding the strand causes trouble, power down and repeat the USB-only tests with its data lead disconnected to isolate the problem.
