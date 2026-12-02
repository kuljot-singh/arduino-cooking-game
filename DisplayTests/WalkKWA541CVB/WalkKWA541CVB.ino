// KWA-541CVB common-cathode segment walk (standalone Uno bench test).
// Disconnect the game and external supply. Upload this sketch with the display
// disconnected. Unplug USB, wire one display as below, then power the Uno by USB.
// Use one resistor per segment line: eight 1k for A-G2 and seven 2k for H-DP.
// The 2k lines will be dimmer. The test lights just one segment at a time.
// Display orientation: front facing you, decimal points at bottom right of each digit.
// Segment:     A, B, C, D, E, F, G1, G2, H, J, K, L, M, N, DP
// Uno pin:     D2, D3, D4, D5, D6, D7, D8, D9, D10, D11, D12, D13, A0, A1, A2
// Display pin: 12, 10, 9, 7, 1, 18, 13, 6, 17, 15, 14, 2, 4, 5, 8
// Ground just ONE display common: pin 16 for the left character or pin 11
// for the right. Leave the other open. Pin 3 is NC; leave it open.
// Unplug USB before moving GND. G1 and G2 each get their own Uno pin and resistor.
// Open Serial Monitor at 9600 baud. Match each printed label to the one lit segment.

struct Segment {
  const char* name;
  uint8_t unoPin;
  uint8_t displayPin;
};

const Segment segments[] = {
  {"A", 2, 12},
  {"B", 3, 10},
  {"C", 4, 9},
  {"D", 5, 7},
  {"E", 6, 1},
  {"F", 7, 18},
  {"G1", 8, 13},
  {"G2", 9, 6},
  {"H", 10, 17},
  {"J", 11, 15},
  {"K", 12, 14},
  {"L", 13, 2},
  {"M", A0, 4},
  {"N", A1, 5},
  {"DP", A2, 8},
};

const uint8_t segmentCount = sizeof(segments) / sizeof(segments[0]);
const unsigned long stepMs = 800;
uint8_t activeSegment = 0;
unsigned long lastChange = 0;

void showSegment(uint8_t index) {
  const Segment& segment = segments[index];
  digitalWrite(segment.unoPin, HIGH);
  Serial.print(segment.name);
  Serial.print(F("  (display pin "));
  Serial.print(segment.displayPin);
  Serial.println(F(")"));
}

void setup() {
  for (uint8_t i = 0; i < segmentCount; ++i) {
    digitalWrite(segments[i].unoPin, LOW);
    pinMode(segments[i].unoPin, OUTPUT);
  }
  Serial.begin(9600);
  showSegment(activeSegment);
  lastChange = millis();
}

void loop() {
  const unsigned long now = millis();
  if (now - lastChange < stepMs) return;
  digitalWrite(segments[activeSegment].unoPin, LOW);
  activeSegment = (activeSegment + 1) % segmentCount;
  showSegment(activeSegment);
  lastChange = now;
}
