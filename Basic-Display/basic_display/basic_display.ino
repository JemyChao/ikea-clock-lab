#include "BasicDisplay.h"

// Minimal display example: no network, saved settings, buttons, or buzzer.
constexpr uint8_t BRIGHTNESS_LEVEL = 4; // Levels 1-4; maximum by default.
static_assert(BRIGHTNESS_LEVEL >= 1 && BRIGHTNESS_LEVEL <= 4);
constexpr uint8_t BRIGHTNESS = BRIGHTNESS_LEVEL * 2 - 1; // Driver values: 1/3/5/7.
constexpr uint32_t SCAN_MS = 100;
IkeaMatrix::Frame frame;
char mode = '1';
bool changed = true;
uint16_t scanPixel = 0;
uint32_t lastScan = 0;

void drawBorder() {
  for (int x = 0; x < 42; ++x) {
    frame.drawPixel(x, 0); frame.drawPixel(x, 8);
  }
  for (int y = 0; y < 9; ++y) {
    frame.drawPixel(0, y); frame.drawPixel(41, y);
  }
}

// Draw your own pattern here, upload again, then send 2 over Serial.
void drawArrow() {
  for (int x = 8; x <= 33; ++x) frame.drawPixel(x, 4);
  for (int d = 1; d <= 4; ++d) {
    frame.drawPixel(33 - d, 4 - d);
    frame.drawPixel(33 - d, 4 + d);
  }
}

void setup() {
  Serial.begin(115200);
  IkeaMatrix::rotate180 = true; // Set to false if the image is upside down.
  BasicDisplay::begin();
  Serial.println("0=clear 1=border 2=arrow 3=scan");
}

void loop() {
  while (Serial.available()) {
    const char key = char(Serial.read());
    if (key >= '0' && key <= '3') {
      mode = key; scanPixel = 0; lastScan = millis(); changed = true;
    }
  }
  const uint32_t now = millis();
  if (mode == '3' && uint32_t(now - lastScan) >= SCAN_MS) {
    lastScan = now;
    scanPixel = (scanPixel + 1) % (42 * 9);
    changed = true;
  }
  if (!changed) return;
  frame.clear();
  if (mode == '1') drawBorder();
  else if (mode == '2') drawArrow();
  else if (mode == '3') frame.drawPixel(scanPixel % 42, scanPixel / 42);
  BasicDisplay::show(frame, BRIGHTNESS);
  changed = false;
}
