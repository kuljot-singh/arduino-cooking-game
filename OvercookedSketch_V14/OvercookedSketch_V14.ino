#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>
#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>

#include "TimerDisplays.h"   // copy this file unchanged from the OvercookedSketch_V13 folder

// V14 = V13 with BOTH LCDs on I2C backpacks (4 wires each, sharing A4/A5).
// Game rules, map, joystick, clock and score digits are unchanged from V13.
//   ORDER LCD   shows the order, what the plate still needs and messages.
//   KITCHEN LCD shows the held ingredient and the two prep stations.
// The two backpacks MUST have different I2C addresses. The LOWER address
// becomes the ORDER LCD. (Check with File > Examples > hd44780 > ioClass >
// hd44780_I2Cexp > I2CexpDiag. Same address on both? Bridge the A0 pads on the
// order LCD's backpack: that lowers its address by one.) If the two screens
// come out the wrong way round, set SWAP_LCDS to true.
// With only one LCD found, both pages alternate on it every 2 seconds.
// B=bun, M=meat, T=tomato, L=lettuce, H=cheese. "Ready 5s" is the time left
// before cooked meat burns. "TOM 3/5" means three chops.
// D2, D12 and D13 are free in V14 (the parallel LCD used them in V13).

// ---------- Pins ----------
const uint8_t ORDER_LCD = 0, KITCHEN_LCD = 1;
const bool SWAP_LCDS = false;               // true: order and kitchen screens trade places
hd44780_I2Cexp lcdA;                        // A4 SDA, A5 SCL; each one auto-locates the
hd44780_I2Cexp lcdB;                        //   next backpack, lowest address first
hd44780_I2Cexp* screens[2];                 // [0] = order screen, [1] = kitchen screen
uint8_t screenCount = 0;                    // how many LCDs are working
TimerDisplays timers;
const int LED_PIN    = 6;
const int BTN_ACT    = A1;     // ACT button (other leg to GND)

// Analog joystick module: +5V -> 5V, GND -> GND, VRx -> A2, VRy -> A3.
// Leave SW open and use the separate tactile ACT button.
//   "Up" on the stick = toward the BACK of the board (away from the player).
const int  JOY_X          = A2;    // L/R pin
const int  JOY_Y          = A3;    // U/D pin
const int  JOY_THRESHOLD  = 250;   // how far from the resting point counts as pushed (0-511)
const unsigned long JOY_SETTLE_MS = 40;  // a direction must be held this long to count
// If a direction comes out wrong during the board check, change these:
const bool JOY_INVERT_X   = false; // true: pushing right reads as left
const bool JOY_INVERT_Y   = false; // true: pushing up reads as down
const bool JOY_SWAP_XY    = false; // true: up/down and left/right are swapped
// Timer1 is reserved for the game clock on the ATmega328P.

// ---------- Game settings (tuning knobs) ----------
const unsigned long GAME_DURATION = 180000UL;  // whole game: 3 minutes
const int COOK_SECONDS = 5;
const int BURN_SECONDS = 5;
const uint8_t CHOPS_REQUIRED = 5;
const unsigned long ACT_DEBOUNCE_MS = 25;
const int NUM_LEDS = 100;
const bool SHOW_HINTS = true;   // V10 default, optional during playtesting
// Brightness (0-255). Floor squares shine straight through the acrylic, so they run
// soft. Station LEDs shine through the acrylic, a 28 mm printed block and a tile,
// so they run at full brightness or their hints, timers and blinks can't be seen.
const uint8_t FLOOR_BRIGHTNESS   = 60;   // floor, chef, facing glow, flashes
const uint8_t STATION_BRIGHTNESS = 255;  // the 10 station squares
// Floor colors are scaled by FLOOR_BRIGHTNESS, so values below 5 show as off
const uint8_t FLOOR_GLOW    = 16;    // empty floor
const uint8_t FACING_GLOW   = 48;    // floor square the chef is facing
const int     DIM           = 8;     // station brightness divisors:
const int     HINT          = 3;     //   dim, hinted, facing = full
const unsigned long BLINK_MS = 250;  // ready / burnt stations blink this fast

// ---------- Items and stations ----------
// Items 1-5 are also the IDs of their grab stations.
const int IT_BUN     = 1;
const int IT_MEAT    = 2;
const int IT_TOMATO  = 3;
const int IT_LETTUCE = 4;
const int IT_CHEESE  = 5;
const int NUM_ITEMS  = 5;
const int ST_CHOP    = 6;
const int ST_COOK    = 7;
const int ST_PLATE   = 8;
const int ST_BELL    = 9;
const int ST_TRASH   = 10;
const int NUM_STATIONS = 10;

// Map letter for each station, in ID order (B = 1 ... X = 10)
const char stationTiles[] PROGMEM = "BMTLHCKPSX";
// LCD letter and name for each item (index = item ID)
const char itemLetters[] PROGMEM = " BMTLH";
const char itemNames[][5] PROGMEM = {"", "BUN", "MEAT", "TOM", "LET", "CHZ"};
// Provisional preparation-weighted points, indexed by item ID.
const uint8_t itemPoints[] PROGMEM = {0, 5, 15, 10, 10, 5};

// LED color for each station (R, G, B)
const uint8_t stationRGB[NUM_STATIONS + 1][3] PROGMEM = {
  {0, 0, 0},
  {180, 90, 0},    // bun
  {110, 20, 0},    // meat
  {255, 0, 0},     // tomato
  {0, 200, 0},     // lettuce
  {255, 200, 0},   // cheese
  {0, 200, 200},   // chopping board
  {255, 50, 0},    // stove
  {0, 60, 255},    // plating
  {200, 0, 255},   // bell
  {160, 160, 160}  // trash
};

// Food state for the item in the chef's hands
const uint8_t RAW = 0, READY = 1, BURNT = 2;

// ---------- Map (stored in flash) ----------
// # counter/wall (no LED) | . floor (the only walkable squares)
// B bun | M meat | T tomato | L lettuce | H cheese      (grab stations)
// C chopping | K cooking | P plating | S submit bell | X trash
// Stations can sit on the outer ring; they get an LED like any other square.
// The LED order only depends on where the counters (#) are.
const int ROWS = 9;
const int COLS = 13;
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

int8_t ledIndex[ROWS][COLS];
static_assert(NUM_LEDS <= 127, "Use a wider LED index when expanding the strand");
int ledCount = 0;
// The fixed-address strand has 100 LEDs. Keep 100 here so the unused ones
// get an explicit "off" on every update.
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// ---------- Player ----------
const int START_ROW = 6;
const int START_COL = 6;
int playerRow = START_ROW;
int playerCol = START_COL;
int faceDr = -1;           // facing direction (row step, col step); starts facing up
int faceDc = 0;
const unsigned long moveDelay = 150;   // holding the stick repeats a step this often
unsigned long lastMove = 0;
int joyCenterX = 512;                  // measured at power-on
int joyCenterY = 512;
int joyDr = 0, joyDc = 0;              // direction the stick is pushed right now
unsigned long joySince = 0;            // when that direction started
bool joyStepped = false;              // has this direction taken its first step?
bool actRawDown = false;
bool actStableDown = false;
unsigned long actChangedAt = 0;

uint8_t held = 0;          // item in hand (0 = empty hands)
uint8_t heldState = RAW;   // RAW, READY or BURNT

// ---------- Prep stations (chopping board and stove) ----------
const uint8_t P_EMPTY = 0, P_PREP = 1, P_READY = 2, P_BURNT = 3;
struct PrepStation {
  uint8_t item;            // what's on it (0 = nothing)
  uint8_t phase;           // P_EMPTY, P_PREP, P_READY or P_BURNT
  unsigned long started;   // cooking deposit time (used only by the stove)
};
PrepStation prep[2];       // [0] = chopping board, [1] = stove
uint8_t chopPresses = 0;

// ---------- Game state ----------
enum GameState { READY_SCREEN, PLAYING, OVER };
GameState state = READY_SCREEN;

unsigned long gameEndTime = 0;
unsigned long gameOverAt = 0;
int score = 0;
int ordersDone = 0;
int highScore = 0;
bool newHighScore = false;
int lastStoveSeconds = -1;
unsigned long lastBlinkSlot = 0;

// ---------- Order and plate ----------
// Each current recipe calls for one READY copy of each item in its mask.
uint8_t orderMask = 0;
uint8_t plateCounts[NUM_ITEMS + 1][BURNT + 1] = {}; // [item][preparation state]

// ---------- Display state ----------
bool displayDirty = true;
bool boardDirty = true;
char desiredRows[2][2][16];        // logical order and kitchen pages
char shownRows[2][2][16];          // actual contents of each physical LCD
uint8_t nextCell[2] = {255, 255};  // where each LCD's cursor sits after its last write
bool lcdPending = true;
unsigned long lcdPageStartedAt = 0;
const unsigned long LCD_PAGE_MS = 2000;
bool messageActive = false;
unsigned long messageUntil = 0;

// ---------- Flash state ----------
const unsigned long flashPeriod = 200;
bool flashing = false;
uint32_t flashColor = 0;
unsigned long flashStart = 0;
unsigned long flashUntil = 0;
bool flashOn = false;
const unsigned long LOCAL_FLASH_MS = 300;
bool localFlashOn = false;
uint8_t localFlashBrightness = 0;
int localFlashPixel = -1;
unsigned long localFlashStart = 0;

// Sending 100 NeoPixels masks interrupts for about 3 ms on the Uno, so
// Arduino's Timer0 millis() can miss overflow ticks. Timer1 keeps counting
// during those writes. Sample its 16-bit counter at least once every wrap
// (~262 ms on a 16 MHz Uno); the main loop has no waits of that length.
#if defined(__AVR_ATmega328P__) && (F_CPU == 16000000UL || F_CPU == 8000000UL)
void beginGameClock() {
  TCCR1B = 0;
  TCCR1A = 0;
  TCNT1 = 0;
  TCCR1B = _BV(CS11) | _BV(CS10);  // normal mode, clock / 64
}

unsigned long gameMillis() {
  static uint16_t previousTicks = 0;
  static uint16_t remainder = 0;
  static unsigned long elapsedMs = 0;
  const uint16_t ticksPerMs = F_CPU / 64UL / 1000UL;
  const uint16_t ticks = TCNT1;
  const uint32_t elapsedTicks = (uint16_t)(ticks - previousTicks) + (uint32_t)remainder;
  previousTicks = ticks;
  elapsedMs += elapsedTicks / ticksPerMs;
  remainder = elapsedTicks % ticksPerMs;
  return elapsedMs;
}
#else
void beginGameClock() {}
unsigned long gameMillis() { return millis(); }
#endif

// ---------- Helpers ----------
bool pressed(int pin) { return digitalRead(pin) == LOW; }

char tileAt(int r, int c) { return (char)pgm_read_byte(&grid[r][c]); }

bool onMap(int r, int c) { return r >= 0 && r < ROWS && c >= 0 && c < COLS; }

// Station ID on this square (0 = floor or counter)
int stationAt(int r, int c) {
  const char* p = strchr_P(stationTiles, tileAt(r, c));
  return p ? p - stationTiles + 1 : 0;
}

uint8_t bitOf(int item) { return (uint8_t)(1 << item); }

int orderPoints() {
  int points = 0;
  for (int i = 1; i <= NUM_ITEMS; i++) {
    if (orderMask & bitOf(i)) points += pgm_read_byte(&itemPoints[i]);
  }
  return points;
}

void clearPlate() { memset(plateCounts, 0, sizeof(plateCounts)); }

bool plateHasFood() {
  for (int i = 1; i <= NUM_ITEMS; i++) {
    if (plateCounts[i][RAW] || plateCounts[i][READY] || plateCounts[i][BURNT]) return true;
  }
  return false;
}

uint8_t missingItems() {
  uint8_t missing = orderMask;
  for (int i = 1; i <= NUM_ITEMS; i++) {
    if (plateCounts[i][READY]) missing &= ~bitOf(i);
  }
  return missing;
}

bool plateHasMistake() {
  for (int i = 1; i <= NUM_ITEMS; i++) {
    const uint8_t expected = (orderMask & bitOf(i)) ? 1 : 0;
    if (plateCounts[i][RAW] || plateCounts[i][BURNT] || plateCounts[i][READY] > expected) {
      return true;
    }
  }
  return false;
}

bool plateMatchesOrder() { return !missingItems() && !plateHasMistake(); }

// Which station prepares this item (0 = no prep needed)
int prepStationFor(int item) {
  if (item == IT_MEAT) return ST_COOK;
  if (item == IT_TOMATO || item == IT_LETTUCE) return ST_CHOP;
  return 0;
}

PrepStation& prepOf(int s) { return prep[s == ST_CHOP ? 0 : 1]; }

int32_t timeLeftMs() { return (int32_t)(gameEndTime - gameMillis()); }

// Whole seconds until time t (rounded up, never negative)
int secsUntil(unsigned long t, unsigned long now) {
  int32_t ms = (int32_t)(t - now);
  return ms <= 0 ? 0 : (ms + 999) / 1000;
}

// Is any ingredient of this kind already in hand or on a prep station?
bool inProgress(int item) {
  return held == item || prep[0].item == item || prep[1].item == item;
}

// ---------- LCD text helpers ----------
// Compose the two logical pages now. The main loop transfers changed cells
// one at a time so a full screen over I2C cannot suspend the segment scan.
void printRow(uint8_t screen, uint8_t row, const char* text) {
  for (uint8_t col = 0; col < 16; ++col)
    desiredRows[screen][row][col] = *text ? *text++ : ' ';
  lcdPending = true;
}

void printRowF(uint8_t screen, uint8_t row, const __FlashStringHelper* text) {
  char line[17];
  strncpy_P(line, (const char*)text, 16);
  line[16] = '\0';
  printRow(screen, row, line);
}

// A screen stopped answering (loose wire): stop using it. If the order screen
// failed, the kitchen screen moves into its place and both pages alternate there.
void dropScreen(uint8_t screen, unsigned long now) {
  if (screen == 0 && screenCount == 2) {
    screens[0] = screens[1];
    memcpy(shownRows[0], shownRows[1], sizeof(shownRows[0]));
  }
  screenCount--;
  nextCell[0] = nextCell[1] = 255;
  lcdPageStartedAt = now;
  displayDirty = true;
  lcdPending = true;
}

void serviceLcd(unsigned long now) {
  // Bit 0 selects kitchen text on the top row, bit 1 on the bottom.
  // A temporary gameplay message spans the kitchen top and order bottom.
  static uint8_t previousView = 0;
  uint8_t view = 0;
  if (screenCount < 2) {
    if (state == PLAYING && messageActive) view = 1;
    else if ((now - lcdPageStartedAt) / LCD_PAGE_MS % 2) view = 3;
  }
  if (view != previousView) lcdPending = true;
  previousView = view;
  if (!lcdPending) return;

  // Each controller advances its cursor after a write. Remember where that
  // leaves it so adjacent dirty cells use just one data transfer apiece.
  for (uint8_t screen = 0; screen < screenCount; ++screen) {
    hd44780_I2Cexp& lcd = *screens[screen];
    for (uint8_t row = 0; row < 2; ++row) {
      const uint8_t page = (view & (1U << row)) ? KITCHEN_LCD : screen;
      for (uint8_t col = 0; col < 16; ++col) {
        const char next = desiredRows[page][row][col];
        if (shownRows[screen][row][col] == next) continue;
        const uint8_t cell = row * 16 + col;
        const bool seek = nextCell[screen] != cell;
        if ((seek && lcd.setCursor(col, row) != 0) || lcd.write(next) != 1) {
          dropScreen(screen, now);
          return;
        }
        nextCell[screen] = col == 15 ? 255 : cell + 1;
        shownRows[screen][row][col] = next;
        return;
      }
    }
  }
  lcdPending = false;
}

void holdMessage(unsigned long ms) {
  messageUntil = gameMillis() + ms;
  messageActive = true;
  displayDirty = true;
}

// Borrow the hand and plate-detail rows. The order and both prep stations
// remain visible and continue updating during every temporary message.
void showMessageF(const __FlashStringHelper* line1, const __FlashStringHelper* line2,
                  unsigned long ms) {
  printRowF(KITCHEN_LCD, 0, line1);
  printRowF(ORDER_LCD, 1, line2);
  holdMessage(ms);
}

// Invalid interaction flashes only the target or, for an unlit tile, the chef.
void nope(const __FlashStringHelper* line1, const __FlashStringHelper* line2) {
  int r = playerRow + faceDr;
  int c = playerCol + faceDc;
  localFlashPixel = onMap(r, c) ? ledIndex[r][c] : -1;
  localFlashBrightness = onMap(r, c) && stationAt(r, c) ? STATION_BRIGHTNESS
                                                       : FLOOR_BRIGHTNESS;
  if (localFlashPixel < 0) localFlashPixel = ledIndex[playerRow][playerCol];
  localFlashStart = gameMillis();
  localFlashOn = true;
  boardDirty = true;
  showMessageF(line1, line2, 900);
}

// ---------- LCD ----------
// What's in the chef's hands, max 8 characters ("raw MEAT", "chp LET", "brn TOM", "BUN")
void heldText(char* out, size_t n) {
  if (held == 0) {
    snprintf_P(out, n, PSTR("empty"));
  } else if (heldState == BURNT) {
    snprintf_P(out, n, PSTR("brn %S"), itemNames[held]);
  } else if (prepStationFor(held) == 0) {
    snprintf_P(out, n, PSTR("%S"), itemNames[held]);
  } else if (heldState == RAW) {
    snprintf_P(out, n, PSTR("raw %S"), itemNames[held]);
  } else {
    snprintf_P(out, n, held == IT_MEAT ? PSTR("ckd %S") : PSTR("chp %S"), itemNames[held]);
  }
}

// The same stove deposit time drives both phase transitions and the LCD.
int stoveSecondsLeft(unsigned long now) {
  const PrepStation& stove = prepOf(ST_COOK);
  if (stove.phase != P_PREP && stove.phase != P_READY) return 0;
  unsigned long deadline = stove.started + 1000UL * COOK_SECONDS;
  if (stove.phase == P_READY) deadline += 1000UL * BURN_SECONDS;
  return secsUntil(deadline, now);
}

void ingredientLetters(uint8_t mask, char* letters) {
  for (int item = 1; item <= NUM_ITEMS; ++item) {
    if (mask & bitOf(item)) *letters++ = pgm_read_byte(&itemLetters[item]);
  }
  *letters = '\0';
}

void showOrder() {
  char line[17], letters[NUM_ITEMS + 1];
  ingredientLetters(orderMask, letters);
  snprintf_P(line, sizeof(line), PSTR("Order %d: %s"), ordersDone + 1, letters);
  printRow(ORDER_LCD, 0, line);
  if (messageActive) return;

  if (plateHasMistake()) {
    printRowF(ORDER_LCD, 1, F("PLATE ERROR"));
  } else if (plateMatchesOrder()) {
    printRowF(ORDER_LCD, 1, F("RING BELL!"));
  } else {
    ingredientLetters(missingItems(), letters);
    snprintf_P(line, sizeof(line), PSTR("Need: %s +%d"), letters, orderPoints());
    printRow(ORDER_LCD, 1, line);
  }
}

void showKitchen(int stoveSeconds) {
  char line[17];
  if (!messageActive) {
    char item[9];
    heldText(item, sizeof(item));
    snprintf_P(line, sizeof(line), PSTR("Hand: %s"), item);
    printRow(KITCHEN_LCD, 0, line);
  }

  char stove[9];
  switch (prepOf(ST_COOK).phase) {
    case P_PREP:  snprintf_P(stove, sizeof(stove), PSTR("Cook %ds"), stoveSeconds); break;
    case P_READY: snprintf_P(stove, sizeof(stove), PSTR("Ready %ds"), stoveSeconds); break;
    case P_BURNT: strcpy_P(stove, PSTR("Burnt!")); break;
    default:      strcpy_P(stove, PSTR("Stove -")); break;
  }
  const PrepStation& chop = prepOf(ST_CHOP);
  if (chop.phase == P_EMPTY) {
    snprintf_P(line, sizeof(line), PSTR("%-9sChop -"), stove);
  } else {
    snprintf_P(line, sizeof(line), PSTR("%-9s%S %u/%u"), stove, itemNames[chop.item],
               (unsigned)chopPresses, (unsigned)CHOPS_REQUIRED);
  }
  printRow(KITCHEN_LCD, 1, line);
}

void updateDisplay(int stoveSeconds) {
  char line[17];
  if (state == PLAYING) {
    showOrder();
    showKitchen(stoveSeconds);
    return;
  }

  if (state == READY_SCREEN) {
    printRowF(ORDER_LCD, 0, F("COOKING GAME"));
    printRowF(ORDER_LCD, 1, screenCount >= 2 ? F("ACT to start") : F("1 LCD: press ACT"));
    printRowF(KITCHEN_LCD, 1, F("Face + press ACT"));
  } else {
    printRowF(ORDER_LCD, 0, F("TIME'S UP!"));
    snprintf_P(line, sizeof(line), PSTR("Final: %d"), score);
    printRow(ORDER_LCD, 1, line);
    if (!messageActive) printRowF(KITCHEN_LCD, 1, F("ACT to restart"));
  }
  snprintf_P(line, sizeof(line), newHighScore ? PSTR("NEW BEST: %d") : PSTR("Best: %d"), highScore);
  printRow(KITCHEN_LCD, 0, line);
}

// ---------- LED drawing ----------
uint32_t scaledColor(int s, int d) {
  return strip.Color(pgm_read_byte(&stationRGB[s][0]) / d,
                     pgm_read_byte(&stationRGB[s][1]) / d,
                     pgm_read_byte(&stationRGB[s][2]) / d);
}

// Should this station glow as a "go here next" hint?
bool isHint(int s) {
  if (!SHOW_HINTS || state != PLAYING) return false;
  uint8_t missing = missingItems();
  if (s <= NUM_ITEMS) {
    // Empty hands: crates for items the plate still needs
    return held == 0 && (missing & bitOf(s)) && !inProgress(s);
  }
  if (s == ST_CHOP || s == ST_COOK) {
    return prepOf(s).phase == P_EMPTY && held && heldState == RAW && prepStationFor(held) == s;
  }
  if (s == ST_PLATE) return held && heldState == READY && (missing & bitOf(held));
  if (s == ST_BELL)  return plateMatchesOrder();
  if (s == ST_TRASH) return held ? heldState == BURNT : plateHasMistake();
  return false;
}

uint32_t stationLed(int s, bool facing) {
  if (state == PLAYING && (s == ST_CHOP || s == ST_COOK)) {
    const PrepStation& p = prepOf(s);
    bool blinkOn = (gameMillis() / BLINK_MS) % 2 == 0;
    if (p.phase == P_PREP)  return scaledColor(s, 1);                                   // busy: solid
    if (p.phase == P_READY) return blinkOn ? strip.Color(0, 255, 0) : scaledColor(s, DIM); // ready: green blink
    if (p.phase == P_BURNT) return blinkOn ? strip.Color(255, 0, 0) : 0;                // burnt: red blink
  }
  if (facing) return scaledColor(s, 1);
  return scaledColor(s, isHint(s) ? HINT : DIM);
}

// Chef color = what's in hand: white = empty, dim = raw, bright = ready, red = burnt
uint32_t playerColor() {
  if (state != PLAYING || held == 0) return strip.Color(255, 255, 255);
  if (heldState == BURNT) return strip.Color(255, 0, 0);
  return scaledColor(held, heldState == RAW ? 2 : 1);
}

// Scale a color to a brightness level 0-255 (same math the NeoPixel library's
// setBrightness uses, so FLOOR_BRIGHTNESS 60 looks exactly like V9's floor did)
uint32_t dimTo(uint32_t c, uint8_t level) {
  uint16_t k = (uint16_t)level + 1;
  uint8_t r = (uint8_t)((((c >> 16) & 0xFF) * k) >> 8);
  uint8_t g = (uint8_t)((((c >> 8) & 0xFF) * k) >> 8);
  uint8_t b = (uint8_t)(((c & 0xFF) * k) >> 8);
  return strip.Color(r, g, b);
}

void drawBoard() {
  int fr = playerRow + faceDr;
  int fc = playerCol + faceDc;
  const bool showFacing = state == PLAYING;
  const uint32_t flash = dimTo(flashColor, FLOOR_BRIGHTNESS);
  const int chefPixel = ledIndex[playerRow][playerCol];
  strip.clear();
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      int idx = ledIndex[r][c];
      if (idx < 0) continue;
      bool facing = showFacing && r == fr && c == fc;
      int s = stationAt(r, c);
      uint32_t color;
      if (flashOn && idx != chefPixel) {
        color = flash;
      } else if (idx == chefPixel) {
        color = dimTo(playerColor(), FLOOR_BRIGHTNESS);
      } else if (s > 0) {
        color = dimTo(stationLed(s, facing), STATION_BRIGHTNESS);
      } else {
        uint8_t g = facing ? FACING_GLOW : FLOOR_GLOW;
        color = dimTo(strip.Color(g, g, g), FLOOR_BRIGHTNESS);
      }
      strip.setPixelColor(idx, color);
    }
    timers.refresh();
  }
  if (localFlashOn) strip.setPixelColor(localFlashPixel, strip.Color(localFlashBrightness, 0, 0));
  timers.pause();   // avoid holding one multiplex slot for the 3 ms NeoPixel transmission
  strip.show();
  boardDirty = false;
}

// LED strand layout (Adafruit #4917 fairy lights: one LED every ~100 mm of wire).
// LED 0 sits in the FRONT row (the trash row, nearest the player and the controls).
// The strand snakes up: front row left -> right, next row right -> left, and so on.
// Squares are 40 mm apart. When the next lit square is more than one LED spacing
// away (it has to cross counters), the LEDs in between are spares: they lie unused
// under the counters, so their numbers are skipped here.
const int CELL_MM        = 40;
const int LED_SPACING_MM = 100;   // measure your strand; must be at least 80

void buildLedMap() {
  int n = 0;
  int lastR = -1, lastC = -1;
  for (int k = 0; k < ROWS; k++) {
    int r = ROWS - 1 - k;                          // front row first
    for (int j = 0; j < COLS; j++) {
      int c = (k % 2 == 0) ? j : (COLS - 1 - j);   // snake pattern
      if (tileAt(r, c) == '#') { ledIndex[r][c] = -1; continue; }
      if (lastR >= 0) {
        int dist = (abs(r - lastR) + abs(c - lastC)) * CELL_MM;   // wire path through the squares
        while (dist > LED_SPACING_MM) { n++; dist -= LED_SPACING_MM; }   // skip spare LEDs
      }
      ledIndex[r][c] = n < NUM_LEDS ? n : -1;
      n++;
      lastR = r;
      lastC = c;
    }
  }
  ledCount = n;   // strand positions used, spares included
}

// ---------- Flashing ----------
void startFlash(uint32_t color, unsigned long duration) {
  flashing = true;
  flashColor = color;
  flashStart = gameMillis();
  flashUntil = flashStart + duration;
  flashOn = true;
  boardDirty = true;
}

void updateFlashes() {
  const unsigned long now = gameMillis();
  if (flashing && (int32_t)(now - flashUntil) >= 0) flashing = false;
  const bool globalOn = flashing && (now - flashStart) / flashPeriod % 2 == 0;
  if (globalOn != flashOn) {
    flashOn = globalOn;
    boardDirty = true;
  }
  if (localFlashPixel >= 0 && now - localFlashStart >= LOCAL_FLASH_MS) localFlashPixel = -1;
  const bool localOn = localFlashPixel >= 0 && (now - localFlashStart) % 160 < 80;
  if (localOn != localFlashOn) {
    localFlashOn = localOn;
    boardDirty = true;
  }
}

// ---------- Orders ----------
// Provisional V10 burger progression. Toppings grow as you finish orders:
//   order 1    : plain
//   order 2    : + cheese          (no prep)
//   order 3    : + lettuce         (chopping)
//   orders 4-5 : 2 random toppings
//   order 6+   : tomato + lettuce + cheese
void generateOrder() {
  orderMask = bitOf(IT_BUN) | bitOf(IT_MEAT);
  if (ordersDone == 1) {
    orderMask |= bitOf(IT_CHEESE);
  } else if (ordersDone == 2) {
    orderMask |= bitOf(IT_LETTUCE);
  } else if (ordersDone >= 3) {
    orderMask |= bitOf(IT_TOMATO) | bitOf(IT_LETTUCE) | bitOf(IT_CHEESE);
    if (ordersDone < 5) orderMask &= ~bitOf(IT_TOMATO + random(0, 3));
  }
}

// Both stove transitions use the original deposit time. A late LED/LCD update
// cannot extend the ready window. Chopping advances only in usePrep().
void updatePrep(unsigned long now) {
  PrepStation& stove = prepOf(ST_COOK);
  if (stove.phase == P_EMPTY || stove.phase == P_BURNT) return;
  unsigned long elapsed = now - stove.started;
  uint8_t phase = P_PREP;
  if (elapsed >= 1000UL * (COOK_SECONDS + BURN_SECONDS)) phase = P_BURNT;
  else if (elapsed >= 1000UL * COOK_SECONDS) phase = P_READY;
  if (stove.phase != phase) {
    stove.phase = phase;
    displayDirty = true;
    boardDirty = true;
  }
}

// ---------- Game flow ----------
void startGame() {
  score = 0;
  ordersDone = 0;
  newHighScore = false;
  playerRow = START_ROW;
  playerCol = START_COL;
  faceDr = -1;
  faceDc = 0;
  held = 0;
  heldState = RAW;
  clearPlate();
  prep[0] = {};
  prep[1] = {};
  chopPresses = 0;
  localFlashPixel = -1;
  joyDr = joyDc = 0;
  joyStepped = false;
  state = PLAYING;
  lcdPageStartedAt = gameMillis();
  gameEndTime = lcdPageStartedAt + GAME_DURATION;
  messageActive = false;
  displayDirty = true;
  generateOrder();

  boardDirty = true;
}

void endGame() {
  state = OVER;
  gameOverAt = gameMillis();
  lcdPageStartedAt = gameOverAt;
  localFlashPixel = -1;

  if (score > highScore) {
    highScore = score;
    newHighScore = true;
    EEPROM.put(0, highScore);
  }

  printRowF(KITCHEN_LCD, 1, F("Round complete"));
  holdMessage(2500);              // restart is unlocked after the result screen

  if (newHighScore) {

    startFlash(strip.Color(0, 255, 0), 1500);
  } else {

    startFlash(strip.Color(255, 0, 0), 1500);
  }
  boardDirty = true;
}

// ---------- Station actions ----------
void grabItem(int item) {
  if (held != 0) {
    nope(F("HANDS FULL!"), F("Use or trash it"));
    return;
  }
  held = item;
  heldState = prepStationFor(item) ? RAW : READY;

  displayDirty = true;
  boardDirty = true;
}

// Chopping board or stove
void usePrep(int s) {
  PrepStation& p = prepOf(s);
  bool stove = (s == ST_COOK);

  if (p.phase == P_EMPTY) {
    // Put food on it
    if (held == 0) {
      if (stove) nope(F("STOVE"), F("Bring raw MEAT"));
      else       nope(F("CUTTING BOARD"), F("Bring TOM or LET"));
      return;
    }
    if (heldState == BURNT) {
      nope(F("BURNT FOOD!"), F("Take it to trash"));
      return;
    }
    if (prepStationFor(held) != s) {
      if (stove) nope(F("CAN'T COOK THAT"), F("Only MEAT"));
      else       nope(F("CAN'T CHOP THAT"), F("Only TOM or LET"));
      return;
    }
    if (heldState == READY) {
      nope(stove ? F("ALREADY COOKED") : F("ALREADY CHOPPED"), F("Take it to plate"));
      return;
    }
    p.item = held;
    p.phase = P_PREP;
    if (stove) p.started = gameMillis();
    else chopPresses = 0;          // Deposit does not count as a chop.
    held = 0;
  } else {
    if (held != 0) {
      nope(F("HANDS FULL!"), F("Use or trash it"));
      return;
    }

    if (!stove && p.phase == P_PREP) {
      if (++chopPresses == CHOPS_REQUIRED) p.phase = P_READY;
    } else {
      // An early stove pickup returns raw meat and cancels its timer.
      held = p.item;
      heldState = p.phase == P_READY ? READY : p.phase == P_BURNT ? BURNT : RAW;
      p = {};
    }
  }
  displayDirty = true;
  boardDirty = true;
}

void usePlate() {
  if (!held) {
    nope(F("HANDS EMPTY"), F("Bring ingredient"));
    return;
  }
  uint8_t& count = plateCounts[held][heldState];
  // Saturate rather than wrap: every count above one already fails the recipe.
  if (count < UINT8_MAX) count++;
  held = 0;
  displayDirty = true;
  boardDirty = true;
}

// Submit: compare the plate with the order
void ringBell() {
  if (plateMatchesOrder()) {
    int pts = orderPoints();
    score += pts;
    ordersDone++;
    clearPlate();
    generateOrder();

    char line[17];
    snprintf_P(line, sizeof(line), PSTR("CORRECT! +%d"), pts);
    printRow(KITCHEN_LCD, 0, line);
    snprintf_P(line, sizeof(line), PSTR("Score: %d"), score);
    printRow(ORDER_LCD, 1, line);
    holdMessage(1200);

    startFlash(strip.Color(0, 255, 0), 700);   // green
  } else {
    showMessageF(F("WRONG ORDER!"),
                 plateHasMistake() ? F("Trash the plate") : F("Add needed food"), 1200);

    startFlash(strip.Color(255, 0, 0), 400);   // red
  }
  displayDirty = true;
  boardDirty = true;
}

// Full hands discard the held item. Empty hands clear the plate.
void useTrash() {
  if (held) {
    held = 0;
    heldState = RAW;
    showMessageF(F("ITEM TRASHED"), F("Plate kept"), 900);
  } else if (plateHasFood()) {
    clearPlate();
    showMessageF(F("PLATE CLEARED"), F("Same order"), 900);
  } else {
    return;
  }
  displayDirty = true;
  boardDirty = true;
}

// ACT pressed: use the station in front of the chef
void interact() {
  int r = playerRow + faceDr;
  int c = playerCol + faceDc;
  int s = onMap(r, c) ? stationAt(r, c) : 0;
  if (s == 0) {
    nope(F("NO STATION"), F("Face a station"));
    return;
  }
  if (s <= NUM_ITEMS)                    grabItem(s);
  else if (s == ST_CHOP || s == ST_COOK) usePrep(s);
  else if (s == ST_PLATE)                usePlate();
  else if (s == ST_BELL)                 ringBell();
  else if (s == ST_TRASH)                useTrash();
}

// ---------- Input ----------
// Reads the joystick: sets dr/dc to one step (up/down/left/right) or leaves them 0.
// A diagonal push picks whichever axis is pushed further.
void readJoystick(int& dr, int& dc) {
  int x = analogRead(JOY_X) - joyCenterX;   // + = right
  int y = analogRead(JOY_Y) - joyCenterY;   // + = up (toward the back of the board)
  if (JOY_SWAP_XY) { int t = x; x = y; y = t; }
  if (JOY_INVERT_X) x = -x;
  if (JOY_INVERT_Y) y = -y;
  int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
  if (ax < JOY_THRESHOLD && ay < JOY_THRESHOLD) return;   // near the middle: no move
  if (ay >= ax) dr = (y > 0) ? -1 : 1;
  else          dc = (x > 0) ? 1 : -1;
}

// Measure where the stick rests (call while nobody touches it). A reading far from
// the middle means it was being pushed at power-on: then use 512.
int restingPoint(int pin) {
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(pin);
  int v = (int)(sum / 16);
  return (v < 512 - 150 || v > 512 + 150) ? 512 : v;
}

// Pushing the stick always turns the chef; it also moves if that square is floor.
// The first step comes once the push has been steady for JOY_SETTLE_MS (so a
// spring snap-back past the middle is ignored); holding it repeats every moveDelay.
void handleMovement() {
  int dr = 0, dc = 0;
  readJoystick(dr, dc);
  if (dr != joyDr || dc != joyDc) {        // new direction (or back to the middle)
    joyDr = dr; joyDc = dc;
    joySince = gameMillis();
    joyStepped = false;
  }
  if (dr == 0 && dc == 0) return;
  if (gameMillis() - joySince < JOY_SETTLE_MS) return;
  if (joyStepped && gameMillis() - lastMove < moveDelay) return;
  joyStepped = true;

  lastMove = gameMillis();
  faceDr = dr;
  faceDc = dc;
  boardDirty = true;

  int newRow = playerRow + dr;
  int newCol = playerCol + dc;
  if (!onMap(newRow, newCol) || tileAt(newRow, newCol) != '.') return;   // blocked: just turn

  playerRow = newRow;
  playerCol = newCol;
}

void handleInteract() {
  unsigned long now = gameMillis();
  bool down = pressed(BTN_ACT);
  if (down != actRawDown) {
    actRawDown = down;
    actChangedAt = now;
  }
  if (down == actStableDown || now - actChangedAt < ACT_DEBOUNCE_MS) return;
  actStableDown = down;
  if (!down) return;                         // Only a new debounced press acts.

  if (state == PLAYING) {
    if (timeLeftMs() <= 0) endGame();
    else {
      updatePrep(gameMillis());              // Honor a stove boundary at the button press.
      interact();
    }
  } else if (state == READY_SCREEN || now - gameOverAt >= 2500) {
    if (state == READY_SCREEN) randomSeed(micros() | 1UL);  // timing of first ACT
    startGame();
  }
}

// ---------- Optional USB board view ----------
// Send M or ? in Serial Monitor to see the grid with the chef's facing arrow,
// then a status line when position, facing, seconds, score or game state changes.
// Q silences the view. All interactions still come from the stick and ACT.
void serviceUsbMap(unsigned int seconds) {
  static const char legend[][49] PROGMEM = {
    "M or ? = map, Q = quiet. Use joystick and ACT.",
    "Row 0 = back. Column 0 = left. ^v<> = chef.",
    "# counter, . floor, B bun, M meat, T tomato",
    "L lettuce, H cheese, C chop, K stove",
    "P plate, S bell, X trash",
    "   0123456789012"
  };
  const uint8_t legendLines = sizeof(legend) / sizeof(legend[0]);
  const uint8_t mapEnd = legendLines + ROWS;
  static bool enabled = false;
  static uint8_t nextLine = 0;
  static int8_t snapshotRow, snapshotCol;
  static char snapshotFacing;
  static int8_t lastRow, lastCol;
  static char lastFacing;
  static unsigned int lastSeconds;
  static int lastScore;
  static GameState lastState;

  const char facing = faceDr < 0 ? '^' : faceDr > 0 ? 'v' : faceDc < 0 ? '<' : '>';
  if (Serial.available()) {
    const int command = Serial.read();
    if (command == 'q' || command == 'Q') enabled = false;
    if (command == 'm' || command == 'M' || command == '?') {
      enabled = true;
      nextLine = 0;
      snapshotRow = playerRow;
      snapshotCol = playerCol;
      snapshotFacing = facing;
    }
  }
  // The Uno TX buffer has 63 usable bytes. Each call queues at most one
  // complete line (under 56 bytes including CR/LF), only when it fits.
  if (!enabled || Serial.availableForWrite() < 56) return;
  if (nextLine < legendLines) {
    Serial.println(reinterpret_cast<const __FlashStringHelper*>(legend[nextLine++]));
    return;
  }
  if (nextLine < mapEnd) {
    const uint8_t row = nextLine++ - legendLines;
    char line[COLS + 4];
    line[0] = '0' + row;
    line[1] = line[2] = ' ';
    for (uint8_t col = 0; col < COLS; ++col)
      line[col + 3] = row == snapshotRow && col == snapshotCol ? snapshotFacing : tileAt(row, col);
    line[COLS + 3] = '\0';
    Serial.println(line);
    return;
  }
  if (nextLine > mapEnd && playerRow == lastRow && playerCol == lastCol &&
      facing == lastFacing && seconds == lastSeconds && score == lastScore && state == lastState)
    return;

  static const char tileNames[][8] PROGMEM = {
    "counter", "bun", "meat", "tomato", "lettuce", "cheese",
    "chop", "stove", "plate", "bell", "trash", "floor"
  };
  static const char stateNames[][6] PROGMEM = {"READY", "PLAY", "OVER"};
  const int aheadRow = playerRow + faceDr, aheadCol = playerCol + faceDc;
  uint8_t target = 0;
  if (onMap(aheadRow, aheadCol))
    target = tileAt(aheadRow, aheadCol) == '.' ? NUM_STATIONS + 1 : stationAt(aheadRow, aheadCol);
  char line[54];
  snprintf_P(line, sizeof(line), PSTR("%S R%d C%d %c | ahead %S | %u:%02u | %d pt"),
             stateNames[state], playerRow, playerCol, facing,
             tileNames[target], seconds / 60, seconds % 60, score);
  Serial.println(line);
  nextLine = mapEnd + 1;
  lastRow = playerRow;
  lastCol = playerCol;
  lastFacing = facing;
  lastSeconds = seconds;
  lastScore = score;
  lastState = state;
}

// ---------- Arduino ----------
void setup() {
  Serial.begin(115200);
  beginGameClock();
  pinMode(BTN_ACT, INPUT_PULLUP);

  joyCenterX = restingPoint(JOY_X);   // don't touch the stick while powering on
  joyCenterY = restingPoint(JOY_Y);

  timers.begin();
  Wire.begin();
  Wire.setWireTimeout(5000, true);  // AVR Wire: a stuck bus cannot freeze the game
  if (digitalRead(SDA) == HIGH && digitalRead(SCL) == HIGH) {
    // Each begin() auto-locates the next backpack, lowest I2C address first.
    if (lcdA.begin(16, 2) == 0) screens[screenCount++] = &lcdA;
    if (screenCount == 1 && lcdB.begin(16, 2) == 0) screens[screenCount++] = &lcdB;
  }
  if (SWAP_LCDS && screenCount == 2) {
    hd44780_I2Cexp* t = screens[0];
    screens[0] = screens[1];
    screens[1] = t;
  }
  memset(desiredRows, ' ', sizeof(desiredRows));
  memset(shownRows, ' ', sizeof(shownRows));  // begin() clears each LCD
  strip.begin();                // brightness is set per square (see FLOOR/STATION_BRIGHTNESS)
  buildLedMap();

  if (ledCount > NUM_LEDS) {
    if (screenCount) {
      screens[0]->print(F("MAP TOO BIG"));
      screens[0]->setCursor(0, 1);
      screens[0]->print(F("Max 100 LEDs"));
    }
    while (true) {}
  }

  // Load high score (a blank EEPROM reads as -1, so treat that as 0)
  EEPROM.get(0, highScore);
  if (highScore < 0 || highScore > 9999) highScore = 0;

  actRawDown = actStableDown = pressed(BTN_ACT);  // Ignore a button held at power-on.
  actChangedAt = gameMillis();
  lcdPageStartedAt = actChangedAt;
}

void loop() {
  if (state == PLAYING) {
    if (timeLeftMs() <= 0) endGame();
    else handleMovement();
  }
  handleInteract();

  // Read the actual state *after* this loop's button action (including restart).
  // Neither LCD messages nor board flashes gate the clock/score display.
  unsigned long now = gameMillis();
  unsigned int roundSeconds = 0;
  int stoveSeconds = 0;
  if (state == PLAYING) {
    roundSeconds = secsUntil(gameEndTime, now);
    if (roundSeconds == 0) {
      endGame();
    } else {
      updatePrep(now);
      stoveSeconds = stoveSecondsLeft(now);
      unsigned long slot = now / BLINK_MS;
      bool anyBlink = prep[0].phase >= P_READY || prep[1].phase >= P_READY;
      if (anyBlink && slot != lastBlinkSlot) boardDirty = true;
      lastBlinkSlot = slot;
    }
  } else if (state == READY_SCREEN) {
    roundSeconds = GAME_DURATION / 1000UL;
  }

  // Update the displayed values separately from the scan tick.
  timers.showRound(roundSeconds);
  timers.showScore(score);
  if (stoveSeconds != lastStoveSeconds) {
    lastStoveSeconds = stoveSeconds;
    displayDirty = true;
  }

  if (messageActive && (int32_t)(gameMillis() - messageUntil) >= 0) {
    messageActive = false;
    displayDirty = true;
  }
  if (displayDirty) {
    updateDisplay(stoveSeconds);
    displayDirty = false;
  }

  updateFlashes();
  if (boardDirty) drawBoard();
  serviceLcd(gameMillis());
  timers.refresh();
  serviceUsbMap(roundSeconds);
}
