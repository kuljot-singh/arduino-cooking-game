#pragma once
#include <Arduino.h>

const int ROWS = 9, COLS = 13;
const int START_ROW = 4, START_COL = 5;  // E6, initially facing the back
const int NUM_LEDS = 100;
static_assert(NUM_LEDS > 0 && NUM_LEDS <= 128, "LED addresses must fit in int8_t");

// North & South Deli edit (2), viewed from the player edge. Only '.' is walkable.
// B bun, M meat, T tomato, L lettuce, H cheese, C chop, K stove, P plate, S bell, X trash.
const char grid[ROWS][COLS + 1] PROGMEM = {
  "..##..#......",
  "..B...#...#..",
  "..##M.....K..",
  "......###.#..",
  "##H#..S...P..",
  "......###.#..",
  "..##T.....C..",
  "..L...#...#..",
  "..###.X......"
};

// Address 0 is I6 on the player edge and address 87 is B12.
// Covered addresses 4, 15, 26, 40, 43 and 80 stay dark, as does the 88–99 tail.
// Columns run 1 to 13 from the player's left. The threading guide mirrors them.
const int8_t floorLeds[ROWS][COLS] PROGMEM = {
  {19, 20, -1, -1, 29, 30, -1, 36, 37, 60, 61, 62, 63},
  {18, 21, -1, 27, 28, 31, -1, 35, 38, 59, -1, 87, 64},
  {17, 22, -1, -1, -1, 32, 33, 34, 39, 58, -1, 86, 65},
  {16, 23, 24, 25, 46, 45, -1, -1, -1, 57, -1, 85, 66},
  {-1, -1, -1, -1, 47, 44, -1, 42, 41, 56, -1, 84, 67},
  {14,  7,  6,  5, 48, 49, -1, -1, -1, 55, -1, 83, 68},
  {13,  8, -1, -1, -1, 50, 51, 52, 53, 54, -1, 82, 69},
  {12,  9, -1,  3,  2,  1, -1, 77, 78, 79, -1, 81, 70},
  {11, 10, -1, -1, -1,  0, -1, 76, 75, 74, 73, 72, 71}
};

inline int8_t floorLedAt(int row, int col) {
  return static_cast<int8_t>(pgm_read_byte(&floorLeds[row][col]));
}
