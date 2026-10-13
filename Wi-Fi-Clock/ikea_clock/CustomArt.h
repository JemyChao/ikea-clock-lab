#pragma once
#include "Settings.h"
#include "IkeaMatrixMap.h"
#include <stddef.h>
namespace CustomArt {
constexpr int SLOTS=4,MAX_STEPS=768;
struct Work {uint32_t magic=0x44524131;uint16_t count=0,stepMs=40,holdMs=1500;bool enabled=false,replay=true;char name[25]="My drawing";uint16_t events[MAX_STEPS]={};};
Work works[SLOTS];SemaphoreHandle_t mutex;Preferences prefs;
int hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
bool valid(const Work &w){if(w.magic!=0x44524131||w.count>MAX_STEPS||w.stepMs<10||w.stepMs>200||w.holdMs<500||w.holdMs>5000||uint32_t(w.count)*w.stepMs+w.holdMs>60000||w.name[24]!=0)return false;for(int i=0;i<w.count;i++)if((w.events[i]&511)>=378||w.events[i]>1023)return false;return true;}
size_t storedSize(const Work &w){return offsetof(Work,events)+size_t(w.count)*sizeof(w.events[0]);}
bool store(const char *key,const Work &w){return Storage::putBlob("clock-draw",key,&w,storedSize(w))==ESP_OK;}
void begin(){
  mutex=xSemaphoreCreateMutex();prefs.begin("clock-draw",false);bool migrate[SLOTS]={};
  for(int i=0;i<SLOTS;i++){
    char key[8];snprintf(key,sizeof(key),"slot%d",i);size_t bytes=prefs.getBytesLength(key);
    if(bytes>=offsetof(Work,events)&&bytes<=sizeof(Work)&&prefs.getBytes(key,&works[i],bytes)==bytes&&valid(works[i])&&(bytes==sizeof(Work)||bytes==storedSize(works[i])))migrate[i]=bytes==sizeof(Work);
    else works[i]=Work();
  }
  // Replace the smallest legacy blobs first to leave room for NVS's atomic writes.
  // A failed write retains the old key and is retried on the next boot.
  for(int n=0;n<SLOTS;n++){
    int pick=-1;for(int i=0;i<SLOTS;i++)if(migrate[i]&&(pick<0||works[i].count<works[pick].count))pick=i;
    if(pick<0)break;char key[8];snprintf(key,sizeof(key),"slot%d",pick);store(key,works[pick]);migrate[pick]=false;
  }
}
uint32_t duration(int slot){xSemaphoreTake(mutex,portMAX_DELAY);auto &w=works[slot];uint32_t ms=w.replay?uint32_t(w.count)*w.stepMs+w.holdMs:6000;xSemaphoreGive(mutex);return max(uint32_t(2000),ms);}
int choices(int *modes,int count,int exclude=-1){xSemaphoreTake(mutex,portMAX_DELAY);for(int i=0;i<SLOTS;i++)if(works[i].enabled&&works[i].count&&50+i!=exclude)modes[count++]=50+i;xSemaphoreGive(mutex);return count;}
void render(IkeaMatrix::Frame &f,int slot,uint32_t age){if(slot<0||slot>=SLOTS)return;xSemaphoreTake(mutex,portMAX_DELAY);auto &w=works[slot];uint32_t length=uint32_t(w.count)*w.stepMs+w.holdMs;int count=w.replay?min(int(w.count),int((age%length)/w.stepMs)+1):w.count;for(int i=0;i<count;i++){int n=w.events[i]&511;f.drawPixel(n%42,n/42,bool(w.events[i]&512));}xSemaphoreGive(mutex);}
void json(JsonDocument &d,int detail=-1){xSemaphoreTake(mutex,portMAX_DELAY);d["max_steps"]=MAX_STEPS;auto slots=d["slots"].to<JsonArray>();for(int i=0;i<SLOTS;i++){auto &w=works[i];auto o=slots.add<JsonObject>();o["slot"]=i;o["name"]=w.name;o["count"]=w.count;o["stepMs"]=w.stepMs;o["holdMs"]=w.holdMs;o["enabled"]=w.enabled;o["replay"]=w.replay;if(i==detail){String data;data.reserve(w.count*4);char h[5];for(int j=0;j<w.count;j++){snprintf(h,sizeof(h),"%04x",w.events[j]);data+=h;}o["events"]=data;}}xSemaphoreGive(mutex);}
bool save(JsonDocument &d,String &error){if(!d["slot"].is<int>()||d["slot"].as<int>()<0||d["slot"].as<int>()>=SLOTS){error="Invalid slot";return false;}int slot=d["slot"].as<int>();Work w;
 if(!d["events"].is<const char*>()||!d["name"].is<const char*>()||!d["stepMs"].is<int>()||!d["holdMs"].is<int>()||!d["enabled"].is<bool>()||!d["replay"].is<bool>()){error="Missing drawing fields";return false;}
 String data=d["events"].as<String>(),name=d["name"].as<String>();int step=d["stepMs"],hold=d["holdMs"];if(data.length()%4||data.length()>MAX_STEPS*4||name.length()>24||step<10||step>200||hold<500||hold>5000){error="Drawing outside limits";return false;}
 w.count=data.length()/4;w.stepMs=step;w.holdMs=hold;w.enabled=d["enabled"].as<bool>()&&w.count;w.replay=d["replay"].as<bool>();strlcpy(w.name,name.c_str(),sizeof(w.name));for(int i=0;i<w.count;i++){int n=0;for(int j=0;j<4;j++){int h=hex(data[i*4+j]);if(h<0){error="Invalid event hex";return false;}n=(n<<4)|h;}w.events[i]=n;}if(!valid(w)){error="Invalid pixels or animation longer than 60 seconds";return false;}
 char key[8];snprintf(key,sizeof(key),"slot%d",slot);xSemaphoreTake(mutex,portMAX_DELAY);esp_err_t err=Storage::putBlob("clock-draw",key,&w,storedSize(w));bool ok=err==ESP_OK;if(ok)works[slot]=w;xSemaphoreGive(mutex);if(!ok)error=Storage::error(err);return ok;}
}
