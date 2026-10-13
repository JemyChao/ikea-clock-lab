#pragma once
#include <LittleFS.h>
#include <esp_partition.h>
#include "EnglishFont.h"
#include "Storage.h"
#include "ClockRules.h"
namespace PhraseStore {
constexpr int MESSAGES=16,ALARM_SLOTS=4,COUNT=24,MAX_COLUMNS=384;
struct Entry {char text[97]={};uint16_t columns[MAX_COLUMNS]={};uint16_t width=0,start=0,end=1440,minute=480;uint8_t schedule=0,chance=35,profile=1;bool enabled=false,sound=false;};
Entry entries[COUNT];SemaphoreHandle_t mutex;bool ready=false;
Entry get(int id){xSemaphoreTake(mutex,portMAX_DELAY);Entry e=entries[id];xSemaphoreGive(mutex);return e;}
void english(Entry &e,const char *text){strlcpy(e.text,text,sizeof(e.text));e.width=0;const char *s=text;while(*s){const auto &g=English::letter(English::next(s));for(int x=0;x<g.width&&e.width<MAX_COLUMNS;x++){uint16_t col=0;for(int y=0;y<9;y++)if(g.rows[y]&(1<<(g.width-1-x)))col|=1<<y;e.columns[e.width++]=col;}if(e.width<MAX_COLUMNS)e.columns[e.width++]=0;}if(e.width)e.width--;}
String path(int id){return String("/phrase-")+id+".json";}
void jsonEntry(JsonObject o,int id,const Entry &e,bool pixels=true){o["id"]=id;o["text"]=e.text;o["enabled"]=e.enabled;o["schedule"]=e.schedule;o["start"]=e.start;o["end"]=e.end;o["minute"]=e.minute;o["chance"]=e.chance;o["sound"]=e.sound;o["profile"]=e.profile;if(pixels){String hex;hex.reserve(e.width*4);char b[5];for(int x=0;x<e.width;x++){snprintf(b,sizeof(b),"%04x",e.columns[x]);hex+=b;}o["columns"]=hex;}}
bool parse(JsonObjectConst o,Entry &e,String &error){
 auto integer=[&](const char *k,int lo,int hi){return o[k].isNull()||(o[k].is<int>()&&o[k].as<int>()>=lo&&o[k].as<int>()<=hi);};
 if(!integer("schedule",0,2)||!integer("start",0,1439)||!integer("end",0,1440)||!integer("minute",0,1439)||!integer("chance",1,100)||!integer("profile",0,4)){error="Invalid phrase schedule";return false;}
 for(const char *k:{"enabled","sound"})if(!o[k].isNull()&&!o[k].is<bool>()){error="Invalid phrase switch";return false;}
 if(!o["text"].isNull()){
  if(!o["text"].is<const char*>()||strlen(o["text"].as<const char*>())>=sizeof(e.text)||!o["columns"].is<const char*>()){error="Text requires matching pixels (max 96 UTF-8 bytes)";return false;}
  String h=o["columns"].as<String>();if(h.length()%4||h.length()>MAX_COLUMNS*4){error="Text is too wide";return false;}e.width=h.length()/4;
  for(int x=0;x<e.width;x++){uint16_t v=0;for(int j=0;j<4;j++){char c=h[x*4+j];int n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(n<0){error="Invalid pixels";return false;}v=(v<<4)|n;}if(v>511){error="Pixels exceed nine rows";return false;}e.columns[x]=v;}strlcpy(e.text,o["text"],sizeof(e.text));
 }
#define FIELD(k) if(!o[#k].isNull())e.k=o[#k].as<decltype(e.k)>();
 FIELD(enabled);FIELD(schedule);FIELD(start);FIELD(end);FIELD(minute);FIELD(chance);FIELD(sound);FIELD(profile);
#undef FIELD
 if(!e.text[0]||!e.width)e.enabled=false;return true;
}
bool blankPartition(){auto p=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,nullptr);if(!p)return false;uint8_t b[256];for(size_t off=0;off<p->size;off+=sizeof(b)){if(esp_partition_read(p,off,b,sizeof(b))!=ESP_OK)return false;for(auto v:b)if(v!=255)return false;}return true;}
void begin(){mutex=xSemaphoreCreateMutex();const char *defaults[]={"MEOW~","HI! ♥","PLAY?","PURR~","NAP?","YAY!","♥ YOU","PAWS!","BOOP!","HUG?","WOW!!","ZZZ~"};for(int i=0;i<12;i++){english(entries[i],defaults[i]);entries[i].enabled=true;}
 ready=LittleFS.begin(false);if(!ready&&blankPartition())ready=LittleFS.format()&&LittleFS.begin(false);if(!ready)return;
 for(int i=0;i<COUNT;i++){auto f=LittleFS.open(path(i),"r");if(!f)continue;JsonDocument d;String error;if(!deserializeJson(d,f)){Entry e=entries[i];if(parse(d.as<JsonObjectConst>(),e,error))entries[i]=e;}f.close();}
}
bool save(JsonDocument &d,String &error){if(!ready){error="語詞儲存區無法使用";return false;}if(!d["id"].is<int>()||d["id"].as<int>()<0||d["id"].as<int>()>=COUNT){error="Invalid phrase slot";return false;}int id=d["id"];Entry e=get(id);if(!parse(d.as<JsonObjectConst>(),e,error))return false;
 JsonDocument out;jsonEntry(out.to<JsonObject>(),id,e);String tmp=path(id)+".tmp";auto f=LittleFS.open(tmp,"w");if(!f){error="Cannot write phrase";return false;}size_t written=serializeJson(out,f);f.flush();f.close();if(written!=measureJson(out)||!LittleFS.rename(tmp,path(id))){LittleFS.remove(tmp);error="Phrase save failed";return false;}
 xSemaphoreTake(mutex,portMAX_DELAY);entries[id]=e;xSemaphoreGive(mutex);return true;
}
void json(JsonDocument &d){d["ready"]=ready;d["maxColumns"]=MAX_COLUMNS;auto list=d["items"].to<JsonArray>();xSemaphoreTake(mutex,portMAX_DELAY);for(int i=0;i<COUNT;i++){auto o=list.add<JsonObject>();jsonEntry(o,i,entries[i],false);String preview;char h[5];for(int x=0;x<min(42,int(entries[i].width));x++){snprintf(h,sizeof(h),"%04x",entries[i].columns[x]);preview+=h;}o["preview"]=preview;}xSemaphoreGive(mutex);}
uint32_t duration(const Entry &e,int step){return max(uint32_t(3000),UiTiming::duration(e.width,step));}
void draw(IkeaMatrix::Frame &f,const Entry &e,uint32_t age,int step){int offset=e.width<=42?-(42-int(e.width))/2:UiTiming::offsetOnce(e.width,step,age);for(int x=0;x<42;x++){int i=x+offset;if(i>=0&&i<e.width)for(int y=0;y<9;y++)if(e.columns[i]&(1<<y))f.drawPixel(x,y);}}
int choose(int first,int count,int minute,bool scheduled=false){int ids[COUNT],n=0;xSemaphoreTake(mutex,portMAX_DELAY);for(int i=first;i<first+count;i++){const auto &e=entries[i];if(!e.enabled||!e.width)continue;if(first<MESSAGES){if(e.schedule==2)continue;if(e.schedule==1&&(!ClockRules::inWindow(minute,e.start,e.end)||esp_random()%100>=e.chance))continue;}ids[n++]=i;}xSemaphoreGive(mutex);return n?ids[esp_random()%n]:-1;}
}
