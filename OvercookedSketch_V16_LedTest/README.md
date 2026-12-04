# COOKED LED strand test

Open `OvercookedSketch_V16_LedTest.ino` in Arduino IDE and select Arduino Uno. Uses the V16 Deli board, pin assignments, and external 5 V / 4 A LED supply.

At the welcome screen, open Serial Monitor at **115200 baud** and send capital **L**. All 100 bulbs cycle through full red, green, and blue. Then groups of 40, 40, and 20 turn full white in strand order. The sequence takes 24 seconds and returns to the welcome pattern. Press **ACT** or send capital **Q** to stop early.

The test includes bulbs under counters and stations and the spare tail. In the V16 game pattern, those bulbs stay dark.
