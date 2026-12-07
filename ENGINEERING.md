# COOKED engineering results

The hardware measurements and host gameplay checks below cover [V16 North & South Deli](https://github.com/kuljot-singh/arduino-cooking-game/tree/0242f6020ce37cd2659e9ac3450d917592c86156/OvercookedSketch_V16). The team demonstrated the later classic V18 build at the Columbia Engineering Symposium, which drew 300+ attendees across the event.

## Final board and firmware

| Measurement | Result | How it was established |
| --- | ---: | --- |
| Board occupancy | 117 cells | 82 connected floor tiles, 25 plain counters and 10 station tiles in the [9 × 13 map](OvercookedSketch_V16/BoardLayout.h). All 10 stations have adjacent floor access. |
| Strand utilization | 88 of 100 addresses routed | The physical kitchen has 88 installed LEDs, with 82 visible floor pixels and 6 dark crossings. The trimmed tail (addresses 88–99) remains in the firmware’s 100-address frame. |
| Program flash | 24,944 / 32,256 B | Compiled for Arduino Uno with the toolchain and library versions in the [build instructions](README.md#build-and-play-on-hardware). |
| Static SRAM | 957 / 2,048 B | The linker leaves 1,091 B for runtime allocations and stack combined. The RGB pixel buffer alone requires 300 B at runtime. |
| Input filtering | 40 ms directional settle, 25 ms ACT debounce | V16 firmware settings. Holding the joystick repeats a step every 150 ms. |
| Display load | Two 16 × 2 LCDs and six active numeric digits | Two independent LCD buses allow matching addresses. The shift register drives both clock and score. |
| Physical V16 upload | 24,944 B verified | AVRDUDE verified the image after programming. At 115200 baud the Uno reported the E6 start, 3:00 remaining and zero points. |

## Host gameplay checks

The recorded V16 harness drove the firmware with simulated joystick and button inputs. Starting on each walkable tile, it tried each of the four directions and checked the resulting position, facing and chef LED. All **328** checks passed. It also exercised chopping from G12 and checked the six hidden and twelve spare addresses throughout the simulation.

For full rounds, a route generator chose walking paths between ingredient pickup, preparation, plating and service. Each run covered a different two-topping pair. The harness checked the state at the deadline after the sixth order.

| Scripted run | Orders served | Walking steps | Simulated time at six orders | Score |
| --- | ---: | ---: | ---: | ---: |
| 1 | 6 | 362 | 80.720 s | 190 |
| 2 | 6 | 350 | 78.920 s | 190 |
| 3 | 6 | 346 | 79.600 s | 200 |

These times describe scripted play in the host model. The [earlier bench log](TEAM-HANDOFF.md) separately records physical tests of the joystick, ACT button, strand, LCDs and numeric panel. The [display diagnostics](DisplayTests) isolate three display packages for segment-by-segment checks.

## Browser and expo builds

Both browser views use the classic V18 expo rules and its North & South Deli board. The simulator matched the compiled classic V18 sketch across 2,357 snapshots taken during scripted play. Each comparison covered gameplay state, four LCD rows and all 100 RGB address fields. A separate [LED regression test](tests/expo-led-patterns.cjs) checks 28,260 frames of 100 RGB address fields each against recorded outputs from the sketch, covering the idle wave, countdown, cooking, chopping, scoring, Last Call and the repeating game-over scroll. Run it with `node tests/expo-led-patterns.cjs`. Keyboard and touch checks exercised the [3D simulator](https://kuljot-singh.github.io/arduino-cooking-game/play.html) and [flat board](https://kuljot-singh.github.io/arduino-cooking-game/flat.html).

The [public V18 branch](https://github.com/kuljot-singh/arduino-cooking-game/tree/codex/v18-last-call) records the first Last Call build. The subsequent **expo build** added an idle demo, countdown, speed bonus and joystick tuning. Its compiled image used **28,534 B of flash and 994 B of static SRAM** out of the Uno’s 2,048 B SRAM capacity. The static figure is measured at link time, before heap allocations and stack usage. Flash readback verified the expo image on the physical Uno. The classic V18 expo firmware remains unpublished.
