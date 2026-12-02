#pragma once
#include <Arduino.h>

// Scan one segment letter across all displayed characters. With the prescribed
// resistors, a selected common cathode sinks only one small LED current.
// QA..QH drive A,B,C,D,E,F,G,DP through eight independent 1k resistors.
// Common pins run to the Uno through one 1k resistor per active digit (470 ohms also works).
class TimerDisplays {
 public:
  void begin() {
    // All cathode PORT latches stay LOW: INPUT = open, OUTPUT = sink.
    for (uint8_t pin : cathodes) {
      digitalWrite(pin, LOW);
      pinMode(pin, INPUT);
    }
    pinMode(kData, OUTPUT);
    pinMode(kClock, OUTPUT);
    pinMode(kLatch, OUTPUT);
    latchSegments(0);
    slotStarted = micros();
  }

  void showRound(unsigned int seconds) {
    if (seconds > 599) seconds = 599;
    if (lastSeconds == seconds) return;
    lastSeconds = seconds;
    // The clock's far-left common is open; the remaining three show M.SS.
    glyphs[0] = numeral(seconds / 60) | 0x80;
    glyphs[1] = numeral((seconds % 60) / 10);
    glyphs[2] = numeral(seconds % 10);
  }

  void showScore(unsigned int score) {
    if (score > 999) score = 999;
    if (lastScore == score) return;
    lastScore = score;
    glyphs[3] = score >= 100 ? numeral(score / 100) : 0;
    glyphs[4] = score >= 10 ? numeral((score / 10) % 10) : 0;
    glyphs[5] = numeral(score % 10);
  }

  void pause() {
    if (!scanning) return;
    for (uint8_t pin : cathodes) pinMode(pin, INPUT);
    scanning = false;
  }

  void prepareLcd() {
    // LCD writes can toggle all three register wires. Ignore those patterns
    // by leaving every cathode open until refresh() latches a new plane.
    pause();
  }

  void refresh() {
    const uint32_t now = micros();
    const bool nextSlot = now - slotStarted >= kSlotUs;
    if (scanning && !nextSlot) return;
    pause();
    if (nextSlot) {
      plane = (plane + 1) % 8;
      slotStarted = now;  // no catch-up burst after a pixel transmission
    }
    const uint8_t mask = uint8_t(1U << plane);
    latchSegments(mask);
    for (uint8_t i = 0; i < sizeof(cathodes); ++i) {
      if (glyphs[i] & mask) pinMode(cathodes[i], OUTPUT);
    }
    scanning = true;
  }

 private:
  static const uint8_t kData = 5, kClock = 4, kLatch = 3;
  static const uint16_t kSlotUs = 1000;  // 8 ms full scan when uninterrupted
  const uint8_t cathodes[6] = {7, 8, 9, 10, A0, A4};
  uint8_t glyphs[6] = {};
  uint8_t plane = 0;
  uint32_t slotStarted = 0;
  unsigned int lastSeconds = UINT16_MAX, lastScore = UINT16_MAX;
  bool scanning = false;

  static uint8_t numeral(uint8_t digit) {
    // Bit 0 = A, through bit 6 = G. Bit 7 is the decimal point.
    static const uint8_t patterns[10] PROGMEM = {
      0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
    };
    return pgm_read_byte(&patterns[digit]);
  }

  static void latchSegments(uint8_t mask) {
    digitalWrite(kLatch, LOW);
    digitalWrite(kClock, LOW);  // LCD transfers may have left the clock high.
    shiftOut(kData, kClock, MSBFIRST, mask);
    digitalWrite(kLatch, HIGH);
    digitalWrite(kLatch, LOW);
  }
};
