#pragma once
#include <Arduino.h>
#include "AudioSettings.h"
#include "ModemSoundEngine.h"
namespace HardwareTest {
uint8_t buzzer=21,adcPins[2]={1,2};
uint32_t sampled=0,started=0,mv[2]={},raw[2]={};int step=-1,profile=0,frequency=0;bool attached=false,quiet=false;int kind=0,chimeCount=0,cue=0;uint32_t duration=1600,feedbackCount=0;
void tone(int hz){if(attached&&frequency!=hz){ledcWriteTone(buzzer,hz);frequency=hz;}}
ModemSound::Player modem;
void beginModemSound(){modem.begin(tone);tone(0);}
void stopModemSound(){modem.stop();if(kind==4){tone(0);step=-1;kind=0;}}
bool isModemSoundPlaying(){return modem.isPlaying();}
void startModemSound(){
 if(!attached||quiet||!AudioSettings::get().enabled)return;
 kind=4;duration=ModemSound::TOTAL_MS;started=millis();step=0;
 modem.start(started); // Start directly at 2100 Hz; do not insert silence on restart.
}
void updateModemSound(){modem.update(millis());if(kind==4&&!modem.isPlaying()){step=-1;kind=0;}}
void stop(){modem.stop();tone(0);step=-1;kind=0;}
void begin(){pinMode(buzzer,OUTPUT);digitalWrite(buzzer,LOW);attached=ledcAttach(buzzer,1000,10);beginModemSound();analogReadResolution(12);for(int pin:adcPins){pinMode(pin,INPUT);analogSetPinAttenuation(pin,ADC_11db);}}
void start(int sound=0){if(!attached||quiet||!AudioSettings::get().enabled)return;modem.stop();kind=0;duration=1600;profile=constrain(sound,0,4);started=millis();step=0;tone(0);}
void startChime(int hour){if(!attached||quiet||!AudioSettings::get().enabled)return;modem.stop();chimeCount=2;kind=1;duration=440;started=millis();step=0;tone(1700);}
void startEffect(int style){if(!AudioSettings::get().sceneSounds)return;start(style==0?2:style==1?4:style==2?1:3);kind=2;}
// Nonblocking cues: tap BB, enter, saved, cancelled, repeated adjustment.
void feedback(int code=0){if(!attached||quiet||!AudioSettings::get().enabled)return;modem.stop();cue=constrain(code,0,4);++feedbackCount;kind=3;duration=cue==4?45:cue==2?330:cue==1||cue==3?240:190;started=millis();step=0;tone(cue==3?1000:1500);}
int cueFrequency(uint32_t age){if(cue==4)return 1500;if(cue==2){const int n[]={1200,1600,2000};return age%110<80?n[min(2,int(age/110))]:0;}if(cue==1)return age<90?1200:age<140?0:1800;if(cue==3)return age<90?1000:age<140?0:700;return age<65||age>=125?1500:0;}
uint32_t dialCount=0;
// A short startup melody replaces the modem handshake and uses the same LEDC and mute settings.
uint32_t bootCount=0;
int bootFrequency(uint32_t age){const int notes[]={1047,0,1319,0,1568,1568,2093,2093,0};return notes[min(8,int(age/100))];}
void startBoot(){if(!attached||quiet||!AudioSettings::get().enabled)return;modem.stop();++bootCount;kind=5;duration=900;started=millis();step=0;tone(1047);}
int soundFrequency(int profile,uint32_t age){
 if(age>=1600)return 0;
 if(profile==0){const int tones[]={500,0,1000,0,2000,0,0,0};return tones[age/200];}
 if(profile==1){int p=age%440;return p<110?1700+p*19:p<230?3800-(p-110)*14:0;}
 if(profile==2){const int notes[]={784,988,1175,1568,0,1175,1568,0};return notes[age/200];}
 if(profile==3){const int notes[]={523,659,784,0,659,784,1047,0};return notes[age/200];}
 int p=age%400;return p<270?1800-p*5:0;
}
void poll(uint32_t ms){
 if(ms-sampled>=20){sampled=ms;for(int pin=0;pin<2;pin++){raw[pin]=analogRead(adcPins[pin]);mv[pin]=analogReadMilliVolts(adcPins[pin]);}}
 if(quiet||!AudioSettings::get().enabled){stop();return;}
 if(kind==4){updateModemSound();return;} // Bypass the normal 20 ms sound update interval.
 if(step>=0){uint32_t age=ms-started;if(age>=duration){stop();return;}int next=age/20;if(next!=step){step=next;tone(kind==5?bootFrequency(age):kind==3?cueFrequency(age):kind==1?(age<150||age>=290?1700:0):soundFrequency(profile,age));}}
}
}

// Keep the original function interface without taking over existing serial commands.
using HardwareTest::beginModemSound;
using HardwareTest::startModemSound;
using HardwareTest::updateModemSound;
using HardwareTest::stopModemSound;
using HardwareTest::isModemSoundPlaying;
