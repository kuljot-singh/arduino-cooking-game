#include <Arduino.h>
#include <SoftwareWire.h>
#include "OrderLcd.h"

namespace orderBus {
constexpr uint8_t sda = 12, scl = 13;
SoftwareWire Wire(sda, scl);

// This header-only LCD backend uses the Wire object visible at inclusion.
// Give this bus its own backend and address scanner so both backpacks can use
// the same address and each can have its own supported expander pin mapping.
#include <hd44780ioClass/hd44780_I2Cexp.h>
hd44780_I2Cexp display;
}

hd44780* beginOrderLcd() {
  orderBus::Wire.setTimeout(2);  // SoftwareWire clock-stretch timeout in milliseconds.
  orderBus::Wire.begin();
  if (digitalRead(orderBus::sda) == LOW || digitalRead(orderBus::scl) == LOW) return nullptr;
  return orderBus::display.begin(16, 2) == 0 ? &orderBus::display : nullptr;
}
