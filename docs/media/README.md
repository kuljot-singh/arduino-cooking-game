# Website media

- `cooked-showcase.mp4` is the `COOKED-Showcase-Easy-Lemon.mp4` export (39,873,516 bytes). It runs for 59.333 seconds and contains 1080p H.264 video with on-screen captions and stereo AAC audio. Location sound is muted for the first four seconds.
- `cooked-poster.jpg` is a still from 2.000 seconds into the same export, scaled to 1280 × 720.
- `cooked-simulator-preview.webp` is a web-sized copy of the repository’s [expo gameplay screenshot](../../media/cooked-expo-gameplay.png).

SHA-256 for the MP4 is `afd6e7f43bf4db1df47ca05fb75fa15ccb8892895ddb5ff063e1a6d3ad8e9c11`.

Music: [“Easy Lemon (60 second)” by Kevin MacLeod](https://www.incompetech.com/music/royalty-free/index.html?isrc=USUAN1200077), under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The track was trimmed, faded and mixed with location audio.

## Homepage photographs and figures

The five-person Art of Engineering team's supplied COOKED_Media collection is the source of the new homepage photographs. The film retains its original edit and the poster used by the repository README remains available.

| Homepage file | Source | What the frame shows |
| --- | --- | --- |
| `film-at-the-symposium.jpg` (1280 × 720) | `Original_Videos/IMG_0522.mov`, 41.900 s | A symposium visitor at the joystick with the lit kitchen in the foreground. This still is the native player poster. |
| `fitting-the-grid.webp` (1080 × 608) | `Additional_Footage/IMG_0512.mov`, 11.700 s | Hands fitting the wooden dividers on the board. |
| `printed-stove.webp` (590 × 787) | `Recovered_From_Messages/Photos/81785036152__157E49DF-F26B-4FBE-A889-C110F690A107.heic` | The orange stove top on a blue block at the workbench. |
| `serve-panel.webp` (760 × 1014) | `Recovered_From_Messages/Photos/IMG_2236.HEIC` | The finished control panel with the Serve button, clock, score and two LCDs. |

The inline board plan shows the installed LED strand in player orientation, from I6 (address 0) to B12 (address 87). The floor addresses follow [BoardLayout.h](../../OvercookedSketch_V16/BoardLayout.h). The [expo simulator](../game.js) also records the six dark LED locations under counters. The first ticket’s bun, meat and 20 base points follow the [expo simulator rules](../game.js).

The site serves Instrument Serif and Inter locally under their [Instrument Serif](../fonts/InstrumentSerif-OFL.txt) and [Inter](../fonts/Inter-OFL.txt) SIL Open Font Licenses. Inline interface icons are from Lucide 1.8.0. The [bundled license](lucide-license.txt) contains the Lucide ISC and Feather MIT notices.
