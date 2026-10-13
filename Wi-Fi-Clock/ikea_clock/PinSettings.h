#pragma once
#include <ArduinoJson.h>
#include <Preferences.h>
namespace Pins {
constexpr int COUNT=9;
const char *keys[]={"clockU1","clockU2","clockU4","dataU1","dataU2","dataU4","buzzer","adc1","adc2"};
const int allowed[]={0,1,2,21,22,23,16,17,19,20,18};
// XIAO D5/D7/D9 = SCK; D6/D8/D10 = DATA; D3 = buzzer.
int value[COUNT]={23,17,20,16,19,18,21,1,2};
bool valid(const int *v){for(int i=0;i<COUNT;i++){bool ok=false;for(int p:allowed)if(v[i]==p)ok=true;if(!ok)return false;if(i>=7&&v[i]>2)return false;for(int j=0;j<i;j++)if(v[i]==v[j])return false;}return true;}
// Separate schema: the previous shared-clock pin map must not override this wiring.
void begin(){Preferences p;p.begin("clock-pins-v2",true);int saved[COUNT];if(p.getBytesLength("map")==sizeof(saved)){p.getBytes("map",saved,sizeof(saved));if(valid(saved))memcpy(value,saved,sizeof(saved));}p.end();}
void json(JsonDocument &d){for(int i=0;i<COUNT;i++)d[keys[i]]=value[i];}
bool save(JsonDocument &d,String &error){int next[COUNT];for(int i=0;i<COUNT;i++){if(!d[keys[i]].is<int>()){error="All pin fields must be integers";return false;}next[i]=d[keys[i]];}
if(!valid(next)){error="Pins must be unique; ADC must use D0/D1/D2";return false;}
Preferences p;if(!p.begin("clock-pins-v2",false)){error="Cannot open pin storage";return false;}bool ok=p.putBytes("map",next,sizeof(next))==sizeof(next);p.end();if(!ok)error="Pin save failed";return ok;}
}
