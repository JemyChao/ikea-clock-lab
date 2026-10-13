#pragma once
#include <Arduino.h>
#include "IkeaMatrixMap.h"

namespace Display {
uint8_t CLOCK[3] = {23,17,20}; // D5/D7/D9: U1/U2/U4 SCK
uint8_t DATA[3] = {16,19,18}; // D6/D8/D10: U1/U2/U4 DIN
// Return to the previously stable timing after reported residual pixels.
constexpr uint8_t HALF_US = 10;
uint8_t brightness = 7; // 0x8F is the factory maximum (14/16 PWM), not higher voltage or overdrive.
uint8_t previousRam[3][16] = {};
uint8_t previousBrightness = 255;
bool initialized = false;
uint32_t frameWrites = 0, busTransactions = 0, displayControls = 0;
uint32_t lastWriteUs = 0, maxWriteUs = 0;
// Three independent CLK nets carry the same complete transactions.
// Sequential GPIO writes have a small edge skew; this is not staggered frame refresh.
// Per-chip masking caused disappearing clock regions on the physical panel.
void clockLevel(bool high) { for(auto pin:CLOCK) digitalWrite(pin,high); }
void data(bool high) { for (auto pin: DATA) digitalWrite(pin,high); }
void start() {
  ++busTransactions;
  clockLevel(LOW); data(true); delayMicroseconds(HALF_US);
  clockLevel(HIGH); delayMicroseconds(HALF_US);
  data(false); delayMicroseconds(HALF_US); clockLevel(LOW);
}
void stop() {
  clockLevel(LOW); data(false); delayMicroseconds(HALF_US);
  clockLevel(HIGH); delayMicroseconds(HALF_US);
  data(true); delayMicroseconds(HALF_US);
}
void bytes(uint8_t a,uint8_t b,uint8_t c) {
  uint8_t values[3]={a,b,c};
  for (uint8_t bit=0;bit<8;++bit) {
    clockLevel(LOW);
    for (uint8_t chip=0;chip<3;++chip) digitalWrite(DATA[chip],(values[chip]>>bit)&1);
    delayMicroseconds(HALF_US); clockLevel(HIGH);
    delayMicroseconds(HALF_US); clockLevel(LOW);
  }
}
void byte(uint8_t value) { bytes(value,value,value); }
void command(uint8_t value) { if((value&0xF8)==0x88)++displayControls;start(); byte(value); stop(); }
void show(const IkeaMatrix::Frame &frame,bool force=false,bool omitUnchangedControl=false) {
  int first=16,last=-1;
  for(int address=0;address<16;++address)
    for(int chip=0;chip<3;++chip)
      if(!initialized || frame.ram[chip][address]!=previousRam[chip][address]){
        first=min(first,address);last=max(last,address);
      }
  // The VK1640 scans its latched RAM; an unchanged frame need not be resent 25 times per second.
  if(last<0&&!force){
    if(brightness!=previousBrightness){command(0x88|brightness);previousBrightness=brightness;}
    return;
  }
  uint32_t began=micros();
  command(0x40); // Normal mode with auto-increment.
  start(); byte(0xC0);
  // Write the full frame, including zero bits, on all three DATA lines.
  for (int address=0;address<16;++address)
    bytes(frame.ram[0][address],frame.ram[1][address],frame.ram[2][address]);
  stop();
  // Diagnostic-only omission; initialization and brightness changes always send it.
  if(!omitUnchangedControl||!initialized||brightness!=previousBrightness)command(0x88|brightness);
  lastWriteUs=micros()-began;maxWriteUs=max(maxWriteUs,lastWriteUs);
  memcpy(previousRam,frame.ram,sizeof(previousRam));
  previousBrightness=brightness;initialized=true;++frameWrites;
}
void begin() {
  initialized=false;
  clockLevel(LOW); for(auto pin:CLOCK) pinMode(pin,OUTPUT);
  for(auto pin:DATA){digitalWrite(pin,LOW);pinMode(pin,OUTPUT);}
  stop();command(0x80);
  IkeaMatrix::Frame blank;show(blank);
}
}
