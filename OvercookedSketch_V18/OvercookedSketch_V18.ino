#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>
#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>

#include "TimerDisplays.h"   // same file as V13/V14
#include "OrderLcd.h"
#include "BoardLayout.h"

// V18 plays North & South Deli edit (2) and adds Last Call to V17.
// The strand starts at I6.
// The ready screen lights the floor and highlights the chef at E6 (address 44).
// The controls, displays and strand use the V15 pins.
//   ORDER LCD   (backpack SDA -> D12, SCL -> D13) shows the order, what the
//               plate still needs and messages.
//   KITCHEN LCD (backpack SDA -> A4,  SCL -> A5)  shows the held ingredient and
//               the two prep stations.
// Both backpacks: VCC -> 5V, GND -> GND. If the two screens are the wrong way
// round, swap their SDA/SCL wire pairs or set SWAP_LCDS to true.
// With only one LCD found, both pages alternate on it every 2 seconds.
// B=bun, M=meat, T=tomato, L=lettuce, H=cheese. "Ready 5s" is the time left
// before cooked meat burns. "TOM 3/5" means three chops.
// D2 is free. D12/D13 are the order LCD's wires.

// ---------- Pins ----------
const uint8_t ORDER_LCD = 0, KITCHEN_LCD = 1;
const bool SWAP_LCDS = false;               // true: order and kitchen screens trade places
hd44780_I2Cexp kitchenLcd;                  // hardware bus on A4 (SDA) / A5 (SCL)
hd44780* screens[2];                        // logical order screen, then kitchen screen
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
const unsigned long LAST_CALL_MS = 15000UL;
const unsigned long CLUTCH_WINDOW_MS = 5000UL;
const int CLUTCH_BONUS = 10;
const unsigned long LAST_CALL_STEP_MS = 100UL;
const unsigned long CLUTCH_RING_MS = 140UL;
const uint8_t CLUTCH_RING_COUNT = 3;
const unsigned long NEW_HIGH_SCORE_FLASH_MS = 3000UL;
const unsigned long NEW_HIGH_SCORE_BLINK_MS = 400UL;
const int COOK_SECONDS = 5;
const int BURN_SECONDS = 5;
const uint8_t CHOPS_REQUIRED = 5;
const unsigned long ACT_DEBOUNCE_MS = 25;
const uint8_t FLOOR_BRIGHTNESS = 60;
const uint8_t FLOOR_GLOW = 16;
const uint8_t FACING_GLOW = 48;

// ---------- V17 game-over LED effect ----------
const bool V17_COOKED_SCROLL = true;
const unsigned long COOKED_SCROLL_STEP_MS = 120;
const unsigned long COOKED_SCROLL_PAUSE_MS = 900;
const uint8_t COOKED_GLYPH_WIDTH = 3;
const uint8_t COOKED_GLYPH_HEIGHT = 5;
const uint8_t COOKED_LETTER_COUNT = 6;
const int16_t COOKED_WORD_WIDTH = COOKED_LETTER_COUNT * (COOKED_GLYPH_WIDTH + 1) - 1;
const uint8_t COOKED_TOP_ROW = 2;

// Three-pixel-wide, five-pixel-tall C O O K E D, stored in flash.
const uint8_t cookedGlyphs[COOKED_LETTER_COUNT][COOKED_GLYPH_HEIGHT] PROGMEM = {
  {0b111, 0b100, 0b100, 0b100, 0b111}, // C
  {0b111, 0b101, 0b101, 0b101, 0b111}, // O
  {0b111, 0b101, 0b101, 0b101, 0b111}, // O
  {0b101, 0b101, 0b110, 0b101, 0b101}, // K
  {0b111, 0b100, 0b110, 0b100, 0b111}, // E
  {0b110, 0b101, 0b101, 0b101, 0b110}  // D
};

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

// The chef takes the color of the held ingredient.
const uint8_t itemRGB[NUM_ITEMS + 1][3] PROGMEM = {
  {0, 0, 0}, {180, 90, 0}, {110, 20, 0}, {255, 0, 0}, {0, 200, 0}, {255, 200, 0}
};

// Food state for the item in the chef's hands
const uint8_t RAW = 0, READY = 1, BURNT = 2;

// The fixed-address strand has 100 LEDs. Keep 100 here so the unused ones
// get an explicit "off" on every update.
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// ---------- Player ----------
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
bool highScoreFlashPhase = false;
int lastStoveSeconds = -1;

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
int localFlashPixel = -1;
unsigned long localFlashStart = 0;
int16_t cookedScrollOffset = -COOKED_WORD_WIDTH;
unsigned long cookedScrollFrameAt = 0;
uint8_t lastCallGlow = 0;
uint8_t clutchRing = 0;
uint8_t clutchBellRow = 0, clutchBellCol = 0;
unsigned long clutchAt = 0;
bool clutchAtBuzzer = false;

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

bool validBoardLayout() {
  if (!onMap(START_ROW, START_COL) || tileAt(START_ROW, START_COL) != '.') return false;
  uint8_t used[(NUM_LEDS + 7) / 8] = {};
  for (int r = 0; r < ROWS; ++r) {
    for (int c = 0; c < COLS; ++c) {
      const int led = floorLedAt(r, c);
      if (tileAt(r, c) != '.') {
        if (led != -1) return false;
        continue;
      }
      if (led < 0 || led >= NUM_LEDS) return false;
      const uint8_t bit = 1U << (led % 8);
      if (used[led / 8] & bit) return false;
      used[led / 8] |= bit;
    }
  }
  return true;
}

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
    else if (state == OVER && newHighScore && now - gameOverAt < NEW_HIGH_SCORE_FLASH_MS)
      view = highScoreFlashPhase ? 1 : 0;
    else if ((now - lcdPageStartedAt) / LCD_PAGE_MS % 2) view = 3;
  }
  if (view != previousView) lcdPending = true;
  previousView = view;
  if (!lcdPending) return;

  // Each controller advances its cursor after a write. Remember where that
  // leaves it so adjacent dirty cells use just one data transfer apiece.
  for (uint8_t screen = 0; screen < screenCount; ++screen) {
    hd44780& lcd = *screens[screen];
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
  localFlashPixel = onMap(r, c) ? floorLedAt(r, c) : -1;
  if (localFlashPixel < 0) localFlashPixel = floorLedAt(playerRow, playerCol);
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
    if (clutchAtBuzzer && messageActive) {
      snprintf_P(line, sizeof(line), PSTR("CLUTCH +%d"), CLUTCH_BONUS);
      printRow(ORDER_LCD, 0, line);
    } else {
      printRowF(ORDER_LCD, 0, F("TIME'S UP!"));
    }
    snprintf_P(line, sizeof(line), PSTR("Final: %d"), score);
    printRow(ORDER_LCD, 1, line);
    if (!messageActive) printRowF(KITCHEN_LCD, 1, F("ACT to restart"));
  }
  if (state == OVER && highScoreFlashPhase) {
    printRowF(KITCHEN_LCD, 0, F("NEW HIGH SCORE!"));
  } else {
    snprintf_P(line, sizeof(line), PSTR("Best: %d"), highScore);
    printRow(KITCHEN_LCD, 0, line);
  }
}

// ---------- LED drawing ----------
uint32_t playerColor() {
  if (state != PLAYING || held == 0) return strip.Color(255, 255, 255);
  if (heldState == BURNT) return strip.Color(255, 0, 0);
  const uint8_t divisor = heldState == RAW ? 2 : 1;
  return strip.Color(pgm_read_byte(&itemRGB[held][0]) / divisor,
                     pgm_read_byte(&itemRGB[held][1]) / divisor,
                     pgm_read_byte(&itemRGB[held][2]) / divisor);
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
  const uint32_t cookedColor = dimTo(strip.Color(255, 210, 70), FLOOR_BRIGHTNESS);
  const uint32_t floorColor = dimTo(strip.Color(FLOOR_GLOW, FLOOR_GLOW, FLOOR_GLOW), FLOOR_BRIGHTNESS);
  const int chefPixel = floorLedAt(playerRow, playerCol);
  strip.clear();
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      int idx = floorLedAt(r, c);
      if (idx < 0) continue;
      bool facing = showFacing && r == fr && c == fc;
      uint32_t color;
      if (state == OVER && V17_COOKED_SCROLL && clutchRing == 0) {
        bool letterPixel = false;
        const int16_t glyphRow = r - COOKED_TOP_ROW;
        if (glyphRow >= 0 && glyphRow < COOKED_GLYPH_HEIGHT) {
          const int16_t wordCol = c - cookedScrollOffset;
          if (wordCol >= 0 && wordCol < COOKED_WORD_WIDTH) {
            const uint8_t letter = wordCol / (COOKED_GLYPH_WIDTH + 1);
            const uint8_t glyphCol = wordCol % (COOKED_GLYPH_WIDTH + 1);
            if (letter < COOKED_LETTER_COUNT && glyphCol < COOKED_GLYPH_WIDTH) {
              const uint8_t rowBits = pgm_read_byte(&cookedGlyphs[letter][glyphRow]);
              letterPixel = (rowBits & (1 << (COOKED_GLYPH_WIDTH - 1 - glyphCol))) != 0;
            }
          }
        }
        color = letterPixel ? cookedColor : floorColor;
      } else if (idx == chefPixel) {
        color = dimTo(playerColor(), FLOOR_BRIGHTNESS);
      } else if (clutchRing && abs(r - clutchBellRow) + abs(c - clutchBellCol) == clutchRing) {
        color = cookedColor;
      } else if (flashOn) {
        color = flash;
      } else if (!facing && r == ROWS - 1 && lastCallGlow) {
        const uint8_t green = FLOOR_GLOW + (lastCallGlow - FLOOR_GLOW) / 2;
        color = dimTo(strip.Color(lastCallGlow, green, FLOOR_GLOW), FLOOR_BRIGHTNESS);
      } else {
        uint8_t g = facing ? FACING_GLOW : FLOOR_GLOW;
        color = dimTo(strip.Color(g, g, g), FLOOR_BRIGHTNESS);
      }
      strip.setPixelColor(idx, color);
    }
    timers.refresh();
  }
  if (localFlashOn) strip.setPixelColor(localFlashPixel, strip.Color(FLOOR_BRIGHTNESS, 0, 0));
  timers.pause();   // avoid holding one multiplex slot for the 3 ms NeoPixel transmission
  strip.show();
  boardDirty = false;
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

void updateLastCall(unsigned long now) {
  const int32_t left = (int32_t)(gameEndTime - now);
  uint8_t glow = 0;
  if (state == PLAYING && left > 0 && (unsigned long)left <= LAST_CALL_MS) {
    const uint8_t step = ((LAST_CALL_MS - left) / LAST_CALL_STEP_MS) % 8;
    const uint8_t intensity = step <= 4 ? 4 - step : step - 4;
    glow = FLOOR_GLOW + intensity * 42;
  }
  if (glow != lastCallGlow) {
    lastCallGlow = glow;
    boardDirty = true;
  }
  if (clutchRing) {
    const unsigned long step = (now - clutchAt) / CLUTCH_RING_MS;
    const uint8_t ring = step < CLUTCH_RING_COUNT ? step + 1 : 0;
    if (ring != clutchRing) {
      clutchRing = ring;
      boardDirty = true;
    }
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
  lastCallGlow = 0;
  clutchRing = 0;
  clutchAtBuzzer = false;
  ordersDone = 0;
  newHighScore = false;
  highScoreFlashPhase = false;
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
  flashing = false;
  flashOn = false;
  cookedScrollOffset = -COOKED_WORD_WIDTH;
  cookedScrollFrameAt = gameMillis();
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
  clutchAtBuzzer = clutchRing && gameOverAt - clutchAt < CLUTCH_RING_COUNT * CLUTCH_RING_MS;
  lcdPageStartedAt = gameOverAt;
  localFlashPixel = -1;
  flashing = false;
  flashOn = false;
  cookedScrollOffset = -COOKED_WORD_WIDTH;
  cookedScrollFrameAt = gameOverAt;

  if (score > highScore) {
    highScore = score;
    newHighScore = true;
    EEPROM.put(0, highScore);
  }
  highScoreFlashPhase = newHighScore;

  printRowF(KITCHEN_LCD, 1, F("Round complete"));
  holdMessage(2500);              // restart is unlocked after the result screen

  boardDirty = true;
}

void updateGameOverScroll(unsigned long now) {
  if (state != OVER || !V17_COOKED_SCROLL) return;
  if (now - cookedScrollFrameAt < COOKED_SCROLL_STEP_MS) return;

  const unsigned long steps = (now - cookedScrollFrameAt) / COOKED_SCROLL_STEP_MS;
  cookedScrollFrameAt += steps * COOKED_SCROLL_STEP_MS;
  const int16_t fullCycle = COOKED_WORD_WIDTH + COLS +
                            ((COOKED_SCROLL_PAUSE_MS + COOKED_SCROLL_STEP_MS - 1) /
                             COOKED_SCROLL_STEP_MS);
  int16_t frame = (cookedScrollOffset + COOKED_WORD_WIDTH + steps) % fullCycle;
  if (frame < 0) frame += fullCycle;
  cookedScrollOffset = frame < COOKED_WORD_WIDTH + COLS
                       ? frame - COOKED_WORD_WIDTH
                       : COLS;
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
void ringBell(int row, int col, unsigned long pressedAt) {
  if (plateMatchesOrder()) {
    // Use the same debounced press time that passed the round deadline check.
    const unsigned long left = gameEndTime - pressedAt;
    const bool clutch = left > 0 && left <= CLUTCH_WINDOW_MS;
    const int pts = orderPoints() + (clutch ? CLUTCH_BONUS : 0);
    score += pts;
    ordersDone++;
    clearPlate();
    generateOrder();

    char line[17];
    if (clutch) {
      snprintf_P(line, sizeof(line), PSTR("CLUTCH +%d"), CLUTCH_BONUS);
    } else {
      snprintf_P(line, sizeof(line), PSTR("CORRECT! +%d"), pts);
    }
    printRow(KITCHEN_LCD, 0, line);
    snprintf_P(line, sizeof(line), PSTR("Score: %d"), score);
    printRow(ORDER_LCD, 1, line);
    holdMessage(1200);

    if (clutch) {
      clutchBellRow = row;
      clutchBellCol = col;
      clutchAt = gameMillis();
      clutchRing = 1;
      flashing = false;
      flashOn = false;
    } else {
      startFlash(strip.Color(0, 255, 0), 700);   // green
    }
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
void interact(unsigned long pressedAt) {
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
  else if (s == ST_BELL)                 ringBell(r, c, pressedAt);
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
    if ((int32_t)(gameEndTime - now) <= 0) endGame();
    else {
      updatePrep(gameMillis());              // Honor a stove boundary at the button press.
      interact(now);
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
    "V18 North & South Deli edit (2). M/? map, Q off.",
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
  // Order LCD on its own pins (D12/D13), kitchen LCD on the hardware bus (A4/A5).
  if (hd44780* order = beginOrderLcd()) screens[screenCount++] = order;
  if (digitalRead(SDA) == HIGH && digitalRead(SCL) == HIGH && kitchenLcd.begin(16, 2) == 0)
    screens[screenCount++] = &kitchenLcd;
  if (SWAP_LCDS && screenCount == 2) {
    hd44780* t = screens[0];
    screens[0] = screens[1];
    screens[1] = t;
  }
  memset(desiredRows, ' ', sizeof(desiredRows));
  memset(shownRows, ' ', sizeof(shownRows));  // begin() clears each LCD
  strip.begin();
  if (!validBoardLayout()) {
    strip.clear();
    strip.show();
    Serial.println(F("Invalid board LED map"));
    if (screenCount) screens[0]->print(F("CHECK LED MAP"));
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
    }
  } else if (state == READY_SCREEN) {
    roundSeconds = GAME_DURATION / 1000UL;
  }

  // Update the displayed values separately from the scan tick.
  timers.showRound(roundSeconds);
  timers.showScore(state == PLAYING ? score : highScore);
  if (stoveSeconds != lastStoveSeconds) {
    lastStoveSeconds = stoveSeconds;
    displayDirty = true;
  }

  if (messageActive && (int32_t)(gameMillis() - messageUntil) >= 0) {
    messageActive = false;
    displayDirty = true;
  }
  if (state == OVER && newHighScore) {
    const unsigned long flashElapsed = gameMillis() - gameOverAt;
    const bool showRecord = flashElapsed < NEW_HIGH_SCORE_FLASH_MS &&
                            (flashElapsed / NEW_HIGH_SCORE_BLINK_MS) % 2 == 0;
    if (showRecord != highScoreFlashPhase) {
      highScoreFlashPhase = showRecord;
      displayDirty = true;
    }
  }
  if (displayDirty) {
    updateDisplay(stoveSeconds);
    displayDirty = false;
  }

  updateFlashes();
  updateLastCall(now);
  updateGameOverScroll(now);
  // Refresh the welcome pattern so the strand also sees it when its supply comes up later.
  static unsigned long lastBoardFrame = 0;
  if (boardDirty || (state == READY_SCREEN && now - lastBoardFrame >= 1000UL)) {
    drawBoard();
    lastBoardFrame = now;
  }
  serviceLcd(gameMillis());
  timers.refresh();
  serviceUsbMap(roundSeconds);
}
