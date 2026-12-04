#pragma once
#include <hd44780.h>

// Probe the order display on D12 (SDA) and D13 (SCL). A missing display is optional.
hd44780* beginOrderLcd();
