#pragma once
#include "Settings.h"
namespace PetSettings {
struct Legacy {int version=1,statusEvery=90,textStep=90;bool statusEnabled=true,conditions=true,feels=true,humidity=true,wind=true,rain=true;};
struct Previous:Legacy {int infoSeconds=10,hourlyDuration=20,hourlyStyle=-1,hourlyStart=0,hourlyEnd=24,alarmSound1=1,alarmSound2=1;bool hourlyEnabled=true,infoReturn=true;};
struct Previous2:Previous {int hourlyMask=15;};
// petPickMask: bit i selects PetArt scene i for the hourly show (hourlyMask keeps HourlyArt).
struct Config:Previous2 {int petPickMask=0;};
Config value;SemaphoreHandle_t mutex;Preferences prefs;
Config get(){xSemaphoreTake(mutex,portMAX_DELAY);auto c=value;xSemaphoreGive(mutex);return c;}
bool valid(const Config &c){return c.version==1&&c.statusEvery>=30&&c.statusEvery<=3600&&c.textStep>=40&&c.textStep<=250&&c.infoSeconds>=3&&c.infoSeconds<=120&&c.hourlyDuration>=12&&c.hourlyDuration<=40&&c.hourlyStyle>=-1&&c.hourlyStyle<=9&&c.hourlyMask>=0&&c.hourlyMask<=1023&&c.hourlyStart>=0&&c.hourlyStart<=23&&c.hourlyEnd>=0&&c.hourlyEnd<=24&&c.alarmSound1>=0&&c.alarmSound1<=4&&c.alarmSound2>=0&&c.alarmSound2<=4&&c.petPickMask>=0&&c.petPickMask<=16777215;}
void begin(){mutex=xSemaphoreCreateMutex();prefs.begin("clock-pet",false);if(prefs.getBytesLength("config-v4")==sizeof(value))prefs.getBytes("config-v4",&value,sizeof(value));else if(prefs.getBytesLength("config-v3")==sizeof(Previous2)){Previous2 old;prefs.getBytes("config-v3",&old,sizeof(old));static_cast<Previous2&>(value)=old;}else if(prefs.getBytesLength("config-v2")==sizeof(Previous)){Previous old;prefs.getBytes("config-v2",&old,sizeof(old));static_cast<Previous&>(value)=old;value.hourlyMask=old.hourlyStyle<0?15:1<<old.hourlyStyle;}else if(prefs.getBytesLength("config")==sizeof(Legacy)){Legacy old;prefs.getBytes("config",&old,sizeof(old));static_cast<Legacy&>(value)=old;}if(!valid(value))value=Config();}
void json(JsonDocument &d){auto c=get();
#define F(n) d[#n]=c.n
F(statusEvery);F(textStep);F(statusEnabled);F(conditions);F(feels);F(humidity);F(wind);F(rain);F(infoSeconds);F(infoReturn);F(hourlyEnabled);F(hourlyDuration);F(hourlyStyle);F(hourlyMask);F(petPickMask);F(hourlyStart);F(hourlyEnd);F(alarmSound1);F(alarmSound2);
#undef F
}
bool save(JsonDocument &d,String &error){auto c=get();
#define N(n) if(!d[#n].isNull()){if(!d[#n].is<int>()){error="Expected integer: " #n;return false;}c.n=d[#n].as<int>();}
N(statusEvery);N(textStep);N(infoSeconds);N(hourlyDuration);N(hourlyStyle);N(hourlyMask);N(petPickMask);N(hourlyStart);N(hourlyEnd);N(alarmSound1);N(alarmSound2);
#undef N
#define F(n) if(!d[#n].isNull()){if(!d[#n].is<bool>()){error="Expected boolean: " #n;return false;}c.n=d[#n].as<bool>();}
F(statusEnabled);F(conditions);F(feels);F(humidity);F(wind);F(rain);F(hourlyEnabled);F(infoReturn);
#undef F
if(c.hourlyStyle< -1||c.hourlyStyle>9){error="Invalid hourly style";return false;}
if(!d["hourlyMask"].isNull())c.hourlyStyle=-1;else if(!d["hourlyStyle"].isNull())c.hourlyMask=c.hourlyStyle<0?1023:1<<c.hourlyStyle;
if(!valid(c)||c.hourlyMask<0||c.hourlyMask>1023){error="Setting outside allowed range";return false;}esp_err_t err=Storage::putBlob("clock-pet","config-v4",&c,sizeof(c));if(err!=ESP_OK){error=Storage::error(err);return false;}xSemaphoreTake(mutex,portMAX_DELAY);value=c;xSemaphoreGive(mutex);return true;
}
}
