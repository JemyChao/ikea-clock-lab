#pragma once
#include "UiTiming.h"
#include <ArduinoJson.h>
#include "IkeaMatrixMap.h"
namespace Marquee {
constexpr int CAP=4096;
SemaphoreHandle_t mutex;
uint16_t columns[CAP]={};
int width=0,step=0,interval=90;bool active=false,reverse=false,dirty=false;
uint32_t last=0,loops=0;
void begin(){mutex=xSemaphoreCreateMutex();}
bool isActive(){xSemaphoreTake(mutex,portMAX_DELAY);bool v=active;xSemaphoreGive(mutex);return v;}
void stop(){xSemaphoreTake(mutex,portMAX_DELAY);active=false;xSemaphoreGive(mutex);}
int hex(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
bool start(JsonDocument &d,String &error){
 if(!d["columns"].is<const char*>()||!d["interval"].is<int>()||!d["reverse"].is<bool>()){error="Invalid fields";return false;}
 String data=d["columns"].as<String>();int n=data.length()/4,ms=d["interval"].as<int>();
 if(data.length()%4||n<1||n>CAP||ms<40||ms>500){error="Invalid length or speed";return false;}
 bool any=false;
 for(int i=0;i<n;i++){int v=0;for(int j=0;j<4;j++){int h=hex(data[i*4+j]);if(h<0){error="Invalid hex";return false;}v=(v<<4)|h;}if(v>511){error="Only nine rows supported";return false;}any|=v!=0;}
 if(!any){error="Empty bitmap";return false;}
 xSemaphoreTake(mutex,portMAX_DELAY);
 for(int i=0;i<n;i++){int v=0;for(int j=0;j<4;j++)v=(v<<4)|hex(data[i*4+j]);columns[i]=v;}
 width=n;interval=ms;reverse=d["reverse"].as<bool>();step=0;loops=0;last=millis();dirty=true;active=true;
 xSemaphoreGive(mutex);return true;
}
bool draw(IkeaMatrix::Frame &f,uint32_t ms,bool &changed){
 xSemaphoreTake(mutex,portMAX_DELAY);bool running=active;changed=false;
 if(active){uint32_t age=UiTiming::expired(ms,last,0)?ms-last:0;int next=UiTiming::offset(width,interval,age);loops=width>42?age/UiTiming::duration(width,interval):0;if(step!=next){step=next;dirty=true;}
 changed=dirty;dirty=false;
 if(changed)for(int x=0;x<42;x++){int src=width<=42?x-(42-width)/2:reverse?x+width-42-step:x+step;if(src>=0&&src<width)for(int y=0;y<9;y++)if(columns[src]&(1<<y))f.drawPixel(x,y);}}

 xSemaphoreGive(mutex);return running;
}
void json(JsonDocument &d){xSemaphoreTake(mutex,portMAX_DELAY);auto m=d["marquee"].to<JsonObject>();m["active"]=active;m["width"]=width;m["interval"]=interval;m["loops"]=loops;m["step"]=step;xSemaphoreGive(mutex);}
}
