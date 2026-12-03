#pragma once
#include <Arduino.h>

const int ROWS = 9, COLS = 13;
const int START_ROW = 6, START_COL = 6;  // G7, initially facing the back
const int NUM_LEDS = 100;
static_assert(NUM_LEDS > 0 && NUM_LEDS <= 128, "LED addresses must fit in int8_t");

// Two Bridges. Only '.' is walkable. The two crossings are C7 and G7.
// B bun, M meat, T tomato, L lettuce, H cheese, C chop, K stove, P plate, S bell, X trash.
const char grid[ROWS][COLS + 1] PROGMEM = {
  "##T#######M##",
  "#.....#.....#",
  "#.#B.....##.#",
  "#.....#.....X",
  "..#C..#..K#..",
  "......#......",
  "..#P.....H#..",
  "......#......",
  "##S#L########"
};

// Planner route at 40 mm tile pitch and 100 mm LED spacing. Address 0 is H1
// on the left edge and address 74 is F3. Seven intervening addresses pass under
// blocks and stay dark. Addresses 75-99 are unused. All addresses are zero-based.
const int8_t floorLeds[ROWS][COLS] PROGMEM = {
  {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
  {-1, 67, 66, 65, 64, 63, -1, 61, 60, 59, 58, 57, -1},
  {-1, 68, -1, -1, 47, 48, 49, 50, 51, -1, -1, 56, -1},
  {-1, 69, 70, 71, 46, 33, -1, 31, 52, 53, 54, 55, -1},
  { 3,  4, -1, -1, 45, 34, -1, 30, 29, -1, -1, 22, 21},
  { 2,  5, 74, 73, 44, 35, -1, 37, 38, 27, 26, 23, 20},
  { 1,  6, -1, -1, 43, 42, 41, 40, 39, -1, -1, 24, 19},
  { 0,  7,  8,  9, 10, 11, -1, 13, 14, 15, 16, 17, 18},
  {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}
};

inline int8_t floorLedAt(int row, int col) {
  return static_cast<int8_t>(pgm_read_byte(&floorLeds[row][col]));
}
