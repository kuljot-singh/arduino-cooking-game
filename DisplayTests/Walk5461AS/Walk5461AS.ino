// 5461AS common-cathode segment walk (standalone Uno bench test).
// Disconnect the game and external supply. Upload this sketch with the display
// disconnected. Unplug USB, wire one display as below, then power the Uno by USB.
// Fit one 1k (or 470-ohm) series resistor between EACH Uno output and its segment anode.
// Display orientation: front facing you, decimal points at bottom right of each digit.
// Segment:     A, B, C, D, E, F, G, DP
// Uno pin:     D2, D3, D4, D5, D6, D7, D8, D9
// Display pin: 11, 7, 4, 2, 1, 10, 5, 3
// Select just ONE digit by connecting its common to Uno GND.
// Left to right: digit 1 = pin 12, digit 2 = pin 9, digit 3 = pin 8,
// digit 4 = pin 6. Leave the other commons open. Unplug USB before moving GND.
// Open Serial Monitor at 9600 baud. Match each printed label to the one lit segment.

struct Segment {
  const char* name;
  uint8_t unoPin;
  uint8_t displayPin;
};

const Segment segments[] = {
  {"A", 2, 11},
  {"B", 3, 7},
  {"C", 4, 4},
  {"D", 5, 2},
  {"E", 6, 1},
  {"F", 7, 10},
  {"G", 8, 5},
  {"DP", 9, 3},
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
