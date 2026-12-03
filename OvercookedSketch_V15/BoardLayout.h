#pragma once
#include <Arduino.h>

const int ROWS = 9, COLS = 13;
const int START_ROW = 6, START_COL = 6;  // G7, initially facing the back
const int NUM_LEDS = 100;
static_assert(NUM_LEDS > 0 && NUM_LEDS <= 128, "LED addresses must fit in int8_t");

// Provisional V15 reference layout. Only '.' is walkable.
// B bun, M meat, T tomato, L lettuce, H cheese, C chop, K stove, P plate, S bell, X trash.
const char grid[ROWS][COLS + 1] PROGMEM = {
  "####BMTLH####",
  "#...........#",
  "#...........#",
  "C...##P##...K",
  "#...##S##...#",
  "#...........#",
  "#...........#",
  "#...........#",
  "######X######"
};

// Physical strand order from the planner at 40 mm tile pitch / 100 mm LED spacing.
// LED 0 enters under the edge counter at A2 and stays off. LEDs 1–67 cover the
// floor from B2 to D10. The remaining 32 stay off. Replace both tables together
// when the team selects its final board. Planner -1 entries always stay dark.
const int8_t floorLeds[ROWS][COLS] PROGMEM = {
  {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
  {-1,  1, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, -1},
  {-1,  2, 33, 56, 55, 54, 53, 52, 51, 50, 49, 22, -1},
  {-1,  3, 34, 57, -1, -1, -1, -1, -1, 67, 48, 21, -1},
  {-1,  4, 35, 58, -1, -1, -1, -1, -1, 66, 47, 20, -1},
  {-1,  5, 36, 59, 60, 61, 62, 63, 64, 65, 46, 19, -1},
  {-1,  6, 37, 38, 39, 40, 41, 42, 43, 44, 45, 18, -1},
  {-1,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, -1},
  {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}
};

inline int8_t floorLedAt(int row, int col) {
  return static_cast<int8_t>(pgm_read_byte(&floorLeds[row][col]));
}
