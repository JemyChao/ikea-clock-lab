#pragma once
#include <Arduino.h>
#include "LedMatrix.h"

// Each VK1640 has its own DATA and SCK pair, as in the full clock wiring.
namespace BasicDisplay {
constexpr uint8_t CLOCK[3] = {23, 17, 20}; // D5/D7/D9 → U1/U2/U4 pin8
constexpr uint8_t DATA[3] = {16, 19, 18};  // D6/D8/D10 → U1/U2/U4 pin7
constexpr uint8_t HALF_US = 10;

inline void clockLevel(bool high) {
  for (uint8_t pin : CLOCK) digitalWrite(pin, high);
}
inline void dataLevel(bool high) {
  for (uint8_t pin : DATA) digitalWrite(pin, high);
}
inline void start() {
  clockLevel(LOW); dataLevel(HIGH); delayMicroseconds(HALF_US);
  clockLevel(HIGH); delayMicroseconds(HALF_US);
  dataLevel(LOW); delayMicroseconds(HALF_US); clockLevel(LOW);
}
inline void stop() {
  clockLevel(LOW); dataLevel(LOW); delayMicroseconds(HALF_US);
  clockLevel(HIGH); delayMicroseconds(HALF_US);
  dataLevel(HIGH); delayMicroseconds(HALF_US);
}
inline void bytes(uint8_t a, uint8_t b, uint8_t c) {
  const uint8_t values[3] = {a, b, c};
  for (uint8_t bit = 0; bit < 8; ++bit) {
    clockLevel(LOW);
    for (uint8_t chip = 0; chip < 3; ++chip)
      digitalWrite(DATA[chip], (values[chip] >> bit) & 1);
    delayMicroseconds(HALF_US); clockLevel(HIGH);
    delayMicroseconds(HALF_US); clockLevel(LOW);
  }
}
inline void command(uint8_t value) {
  start(); bytes(value, value, value); stop();
}
inline void show(const IkeaMatrix::Frame &frame, uint8_t brightness) {
  command(0x40); // Auto-increment write mode.
  start(); bytes(0xC0, 0xC0, 0xC0); // RAM starting address.
  for (uint8_t address = 0; address < 16; ++address)
    bytes(frame.ram[0][address], frame.ram[1][address], frame.ram[2][address]);
  stop();
  command(0x88 | (brightness & 7)); // Display on; 0 is the lowest brightness.
}
inline void begin() {
  clockLevel(LOW);
  for (uint8_t pin : CLOCK) pinMode(pin, OUTPUT);
  for (uint8_t pin : DATA) { digitalWrite(pin, LOW); pinMode(pin, OUTPUT); }
  stop(); command(0x80);
}
}
