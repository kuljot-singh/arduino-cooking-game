# Assemble the kitchen board

Use the [electronics wiring guide](DISPLAY-WIRING.md) for V12. Bench-test the displays before fastening the board. The map below comes from the firmware; use it as a placement template until the real strand has been checked.

## Dry-fit the enclosure

1. Measure the imported bottom panel in the cutter software. It should be **523 × 363 mm**. Use the team's fabrication files at their original millimetre scale. Cut a fit-test comb in the actual 3 mm stock to choose the slot that fits snugly by hand.
2. Set the wooden bottom on the bench. For the version with an integrated perimeter, interlock **10 long walls** (523 × 20 mm, slots opening up) with **14 short walls** (363 × 20 mm, slots opening down). The design has 40 mm pitch, 10 mm slot depth, and small wire gaps at the bottom. If the perimeter is separate, use eight long and twelve short internal walls. Check the wall pattern against the actual sheet.
3. Mark the front edge where the player, joystick and ACT button will sit. Leave access to the Uno's USB connector, the LED power connector and the back of both LCDs. Keep the acrylic top removable while testing.
4. Place the 3 mm acrylic over the grid for a dry fit. On top, align the 36 × 36 × 28 mm countertop blocks and 39 × 39 mm station tops to the map. Test a bow-tie connector in a pair of blocks before attaching the rest. Check light visibility through a sample block and top in the demo room.

## Place the 100-pixel strand

Viewed from above, row 0 is the back and row 8 is the player side. Column 0 is the player's left. Each number below is a physical pixel address. A letter gives the station at that address. A dash pair marks a counter or wall without its own visible pixel.

```
 r/c     0   1   2   3   4   5   6   7   8   9  10  11  12
  0     --  --  --  -- 79B 80M 81T 82L 83H  --  --  --  --
  1     --  77  76  75  74  73  72  71  70  69  68  67  --
  2     --  56  57  58  59  60  61  62  63  64  65  66  --
  3    55C  54  53  52  --  -- 50P  --  --  48  47  46 45K
  4     --  36  37  38  --  -- 40S  --  --  42  43  44  --
  5     --  35  34  33  32  31  30  29  28  27  26  25  --
  6     --  14  15  16  17  18  19  20  21  22  23  24  --
  7     --  13  12  11  10   9   8   7   6   5   4   3  --
  8     --  --  --  --  --  --  0X  --  --  --  --  --  --
```

- **Stations:** B bun, M meat, T tomato, L lettuce, H cheese, C chopping, K cooking, P plating, S submission bell, X trash. The bell is a station marker; the electrical input is the player's ACT button.
- Start at **0** under the front-center trash station. Tuck **1 and 2** below the surface as spacers. Put **3** in the next row at column 11, and work left to **13**. Follow the remaining rows in the order of their addresses. Give the conductors slack at the wall gaps and protect the insulation from sharp edges.
- The seven internal spares are **1, 2, 39, 41, 49, 51 and 78**. Secure and insulate the unused tail **84–99**. The provisional V11/V12 routing assumes 100 mm between pixels. Measure yours. If it takes a different number of pixels to cross a gap, record the observed route and revise the map before gluing.
- With the game uploaded, the chef should start at **19** (row 6, column 6). Move from the start in all four directions. Walk each row, checking for skips or a reversed row. Check that facing an ingredient or functional station lights or identifies the intended tile. Verify that **45** is the stove at the right edge and **55** is the chopping board at the left edge.
- Fasten only after the timer/score are readable, a full round passes, and the buttons and order stations work with the acrylic in place. Strain-relieve the external power and USB leads at the enclosure. Keep the game electronics accessible for servicing.

For the V11/V12 fixed-address strand assumption, one shared data wire and the wire-color convention are specific to Adafruit product 4917. Check the actual model before using that convention. [Adafruit strand identification](https://www.adafruit.com/product/4917)
