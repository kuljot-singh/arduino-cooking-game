# Website media

## Homepage image sources

Documentary sources below use paths relative to the supplied `COOKED_Media/` archive. Times are presentation times from the start of each named video, in minutes, seconds and milliseconds. Crops use pixels in the upright source, measured from the top-left corner. Build log thumbnails use a consistent crop. The full originals remain in this directory.

| Placement | Website file and dimensions | Original basename | Original folder | Time | Crop and purpose |
| --- | --- | --- | --- | --- | --- |
| Kitchen floor | `illuminated-kitchen.webp` · 1536 × 864 | `IMG_1796.mov` | `Additional_Footage/` | 00:09.500 | Full frame. Rotate the upright phone view 90° counterclockwise to put the player edge at the bottom. The colored floor and raised stations show the finished physical board. |
| Native film poster | `film-at-the-symposium.jpg` · 1280 × 720 | `IMG_0522.mov` | `Original_Videos/` | 00:41.900 | Full landscape frame. A visitor operates the joystick behind the lit board. |
| Additional construction photo | `strand-in-lattice.webp` · 1120 × 630 | `IMG_0512.mov` | `Additional_Footage/` | 00:14.000 | Full landscape frame. The uncovered lattice shows loops of wire passing through the notches. |
| Control panel | `joystick-console.webp` · 489 × 432 | `IMG_0519.mov` | `Original_Videos/` | 00:01.000 | 489 × 432 from (231, 708) in the 720 × 1280 view. The whole console face, including the joystick, Serve button and both LCDs, fits in one close-up. |
| Kitchen layout | `layout-sketch.webp` · 840 × 540 | `IMG_3342.jpeg` | `Recovered_From_Messages/Photos/` | Still | Full 1009 × 649 sketch. Four circled work areas show the early layout. |
| Printing the counters | `printing-counters.webp` · 840 × 540 | `IMG_1726.mov` | `Recovered_From_Messages/Videos/` | 00:01.100 | 1680 × 1080 from (120, 0) in the 1920 × 1080 frame. The print head sits above a batch of blue counter blocks. |
| Threading the floor | `threading-the-board.webp` · 840 × 540 | `IMG_1786.mov` | `Additional_Footage/` | 00:04.400 | 1680 × 1080 from (40, 0) in the 1920 × 1080 frame. The wide workbench view shows hands routing the strand in the open grid. |
| Bench-testing the displays | `display-bench.webp` · 960 × 720 | `IMG_3424.HEIC` | `Recovered_From_Messages/Photos/` | Still | Full photo, turned 90° clockwise from upright to read the three-minute clock. A powered LCD and loose digits show the panel electronics before mounting. |
| Live at the symposium | `symposium-player.webp` · 960 × 720 | `IMG_0522.mov` | `Original_Videos/` | 00:00.000 | 960 × 720 from (120, 0) in the 1280 × 720 frame. The visitor, the controller and the whole lit board share the frame. |
| Simulator preview | `cooked-simulator-preview.webp` · 1200 × 610 | `cooked-expo-gameplay.png` | Repository [media/](../../media/cooked-expo-gameplay.png) | Still | Full screenshot. The 3D game shows a green order-completion flash and 30 points. |
| Wiring diagram | Inline SVG in [index.html](../index.html) | `BoardLayout.h`, `game.js` | Repository [OvercookedSketch_V16/](../../OvercookedSketch_V16/BoardLayout.h) and [docs/](../game.js) | Diagram | Full player-facing 9 × 13 map. All 88 installed addresses run in order from I6 (0) to B12 (87), including six dark crossings. |

## Homepage artwork

The [hero illustration](arcade.webp) is a 1500 × 1410 Blender rendering of the 13 × 9 kitchen described by the [simulator grid](../game.js). The render uses the team’s [counter blocks, plain counters and ten station tops](../../hardware/kitchen-board/printed) at a 40 mm pitch, with a 523 × 363 mm board. The [compact enclosure](../../hardware/control-box/variants/compact%20box%20print%20face%20down.stl) matches the layout of the photographed controller. The exact revision used at the symposium is unconfirmed. The print texture is exaggerated slightly for visibility at homepage size. The controls, display readouts, wiring, support, paint and lighting are modeled from the [control panel](joystick-console.webp), [overhead board photo](illuminated-kitchen.webp) and [symposium footage](cooked-showcase.mp4#t=37). [Showcase JavaScript](../showcase.js) projects the player-facing SVG strand coordinates onto the render for the LED sweep, excluding the six hidden bulbs. The [floor mask](led-floor.webp) uses the same Blender camera to keep animated light behind raised counters. The [wordmark](cooked.svg) and [toque](toque.svg) are original vector drawings. The [social preview](cooked-share.jpg) pairs the illustration with the wordmark.

## Film

`cooked-showcase.mp4` is the `COOKED-Showcase-Alternate-v3.mp4` export (73,230,686 bytes). It runs for 60.133 seconds and contains 1080p H.264 video with on-screen captions and stereo AAC audio.

SHA-256 for the MP4 is `92c3603c625ac4d680436069488b89ed29906fef754d579453971e4ad9f4a530`.

“Order Up” is an original instrumental made for this edit. The score ends before the final serve and team huddle.

## Other existing image assets

| Website file | Original and relative location | Time | Crop and purpose |
| --- | --- | --- | --- |
| `cooked-poster.jpg` · 1280 × 720 | `outputs/COOKED-Showcase-Easy-Lemon.mp4` in the film workspace (the [earlier showcase cut](https://github.com/kuljot-singh/arduino-cooking-game/blob/e10126c66fb56ba3ff2f8228de60569779f8a07a/docs/media/README.md#film)) | 00:02.000 | Full 16:9 title frame for the repository README. |
| `fitting-the-grid.webp` · 1080 × 608 | `Additional_Footage/IMG_0512.mov` | 00:11.700 | Full frame showing hands at the lattice. Previous homepage build detail. |
| `printed-stove.webp` · 590 × 787 | `Recovered_From_Messages/Photos/81785036152__157E49DF-F26B-4FBE-A889-C110F690A107.heic` | Still | Full photo of an orange burner on a blue block. Previous homepage station detail. |
| `serve-panel.webp` · 760 × 1014 | `Recovered_From_Messages/Photos/IMG_2236.HEIC` | Still | Full portrait of the Serve panel. Previous homepage display detail. |

The homepage serves [Shrikhand](../fonts/Shrikhand-OFL.txt), [Lilita One](../fonts/LilitaOne-OFL.txt), [Caveat](../fonts/Caveat-OFL.txt) and [Inter](../fonts/Inter-OFL.txt) locally under the SIL Open Font License. The [icon license](lucide-license.txt) includes Lucide ISC and Feather MIT notices.
