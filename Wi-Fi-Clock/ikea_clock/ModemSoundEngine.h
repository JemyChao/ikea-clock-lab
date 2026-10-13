#pragma once
#include <stdint.h>

// Approximate modem handshake on a single-tone buzzer; rapid pitch changes are not true white noise or dual tones.
// All times are in milliseconds. Adjust frequencies, fixed modes, and sections here.
namespace ModemSound {
constexpr uint32_t INTRO_MS=2500, HANDSHAKE_MS=3000, TRAINING_MS=3000, END_MS=500;
constexpr uint32_t TOTAL_MS=INTRO_MS+HANDSHAKE_MS+TRAINING_MS+END_MS;
constexpr uint16_t INTRO_HZ=2100, END_HZ=2400;
constexpr uint32_t FIXED_SEED=0x1640C6u;
constexpr uint8_t ACCENT_EVERY=5;
constexpr uint16_t ACCENT_HZ[]={1600,2750,1900,3000};
struct Segment {
  uint16_t duration, interval;
  uint16_t notes[8];
  uint8_t count;
  bool accents;
};
// Uneven call-and-response phrases; zero denotes a short pause included in each section's duration.
constexpr Segment HANDSHAKE[]={
 {480,24,{1200,2200,1200,2200},4,false},
 {360,12,{1800,2400,2400,1800,2400,1800},6,false},
 {600,6, {1200,2200,2200,1200,2200,1200,1200,2200},8,false},
 {420,24,{2400,2400,1800,2400,1800,0},6,false},
 {660,12,{1200,2200,1200,1200,2200,2200},6,false},
 {480,6, {1800,2400,1800,2400,2400,1800},6,false}
};
constexpr Segment TRAINING[]={
 {720,6,{1500,2700},2,false},
 {840,4,{1800,2900,2200,1500,2800,2000,3000,2300},8,false},
 {720,3,{1700,2700,1700,2700,2300,3000,2300,3000},8,false},
 {720,3,{1500,2800,2100,3000,1800,2600,2200,2900},8,true}
};
template<unsigned N> constexpr uint32_t length(const Segment (&table)[N]) {
 uint32_t sum=0;for(unsigned i=0;i<N;++i)sum+=table[i].duration;return sum;
}
static_assert(length(HANDSHAKE)==HANDSHAKE_MS,"交握段時間總和不符");
static_assert(length(TRAINING)==TRAINING_MS,"訓練段時間總和不符");
// Derive deterministic accents from the event index, independent of loop count; skip expired events.
inline uint32_t mix(uint32_t n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
template<unsigned N> uint16_t pattern(const Segment (&table)[N],uint32_t age,uint32_t seed){
 for(unsigned i=0;i<N;++i){
  const auto &s=table[i];
  if(age<s.duration){uint32_t event=age/s.interval;
   if(s.accents&&event%ACCENT_EVERY==ACCENT_EVERY-1)return ACCENT_HZ[mix(seed^event)%4];
   return s.notes[event%s.count];
  }
  age-=s.duration;
 }
 return 0;
}
inline uint16_t frequencyAt(uint32_t age,uint32_t seed=FIXED_SEED){
 if(age<INTRO_MS)return INTRO_HZ;age-=INTRO_MS;
 if(age<HANDSHAKE_MS)return pattern(HANDSHAKE,age,seed);age-=HANDSHAKE_MS;
 if(age<TRAINING_MS)return pattern(TRAINING,age,seed);age-=TRAINING_MS;
 return age<END_MS?END_HZ:0;
}
class Player {
 using Output=void(*)(int);
 Output output=nullptr;
 uint32_t started=0,seed=FIXED_SEED;
 uint16_t current=0;
 bool playing=false;
 void write(uint16_t hz){if(hz!=current){current=hz;if(output)output(hz);}}
public:
 // Do not play during initialization; initialize the output device in a muted state.
 void begin(Output sink){stop();output=sink;current=0;playing=false;seed=FIXED_SEED;}
 void start(uint32_t now){started=now;seed=FIXED_SEED;playing=true;write(INTRO_HZ);}
 void update(uint32_t now){
  if(!playing)return;
  const uint32_t age=now-started; // Unsigned subtraction handles millis() rollover.
  if(age>=TOTAL_MS){stop();return;}
  write(frequencyAt(age,seed));
 }
 void stop(){playing=false;write(0);}
 bool isPlaying()const{return playing;}
};
}
