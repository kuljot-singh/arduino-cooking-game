# COOKED control box

The clock and three score digits share an 82 × 55 × 8.5 mm breadboard. The working harness stays connected while the whole display board mounts behind the panel. The case measures 250 × 186 × 60 mm.

[Download the X1 Carbon print project](https://github.com/kuljot-singh/arduino-cooking-game/releases/download/control-box-v16-wire22/COOKED-V16-recessed-X1C.3mf) · [Download the CAD, print files and drawings](https://github.com/kuljot-singh/arduino-cooking-game/releases/download/control-box-v16-wire22/COOKED-V16-recessed-control-box.zip) · [View the release](https://github.com/kuljot-singh/arduino-cooking-game/releases/tag/control-box-v16-wire22)

![Assembled control box with the clock and three score digits](preview.png)

## Display mount

Clock legs occupy columns 1–6 and score legs occupy 15–19, 20–24 and 25–29. The team observed `3.00` and a right-hand `0` with the displays in these positions. The board surface sits 27 mm below the outer face. The resulting 24 mm gap under the lid gives the measured 22 mm wire loop 2 mm of clearance. The two front posts angle out to meet solid panel material. Both windows open completely through the 3 mm panel. The display faces sit 20.16 mm below the outer face.

## Printing and fit

Open the supplied 3MF as a Bambu Studio project and print the housing directly on the X1 Carbon. Its slice uses a 0.4 mm nozzle, PLA on textured PEI, 0.20 mm layers, three walls and 15% gyroid infill. The housing prints face down with supports and brim off. Bambu Studio estimates 5 h 54 min 44 s and 217.79 g. Both display openings were checked across all 15 layers of the printed face.

On the finished print, rest the wired breadboard on its posts. Before securing it, check that the tallest wire clears the lid and the clock and score are readable from the player's position. The paper fit sheet is optional. If used, print at Actual Size on landscape US Letter and check its 50 mm mark. [Fit sheet](https://github.com/kuljot-singh/arduino-cooking-game/releases/download/control-box-v16-wire22/COOKED-V16-recessed-fit-template.pdf) · [Dimensioned drawings](https://github.com/kuljot-singh/arduino-cooking-game/releases/download/control-box-v16-wire22/COOKED-V16-recessed-drawings.pdf)

## Compact enclosure export

The [compact face-down STL](variants/compact%20box%20print%20face%20down.stl) is a separate team project export with a 174 × 174 × 60 mm bounding box. The released V16 design above measures 250 × 186 × 60 mm and has its own fit and slice records. Which compact revision, if any, was fabricated is unverified.

## Editing

Use Python 3.12 with CadQuery 2.6.1. From this directory run

```sh
python control_box.py build
python control_assembly.py --shell build/control_box.step --output build/control_box_assembled.step
python control_box.py build --panel-only
```

`control_box.py` defines the printable dimensions. The populated STEP includes illustrative hardware and wire routes. The compatible pure-Python generator in `handoff-generator/` produces the team's original STL and SVG formats with the corrected mounts and openings.

[Shared engineering thread](https://github.com/kuljot-singh/arduino-cooking-game/issues/2)
