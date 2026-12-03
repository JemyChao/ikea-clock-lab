#pragma once
#include <ArduinoJson.h>
#include <esp_random.h>
#include "ClockRules.h"
#include <Preferences.h>
#include <freertos/semphr.h>
#include <atomic>
#include "Storage.h"
#if __has_include("WiFiSecrets.h")
#include "WiFiSecrets.h"
#else
constexpr const char *WIFI_SSID="",*WIFI_PASSWORD="",*OTA_USER="admin",*OTA_PASSWORD="";
#endif
namespace Settings {
struct LegacyConfig {
  int version=1,brightness=7,clockMin=15,clockMax=30,animationMin=6,animationMax=10;
  int dateEvery=300,dateDuration=5,weatherEvery=180,weatherDuration=6,weatherRefresh=15;
  int transitionClock=1,transitionArt=3,transitionMs=640,animationMask=0x1ff,speed=100;
  int utcOffset=480,nightStart=22,nightEnd=7,nightBrightness=1;
  bool dateEnabled=true,weatherEnabled=true,autoLocation=true,located=false;
  bool showSeconds=true,nightEnabled=false,hour12=true,rotate=true;
  int startup=0;
  double latitude=0,longitude=0;
  char ssid[33]={},password[65]={},hostname[33]="ikea-pixel-clock",location[80]={};
};
// Keep the v1 and v2 layouts intact for lossless migration from deployed firmware.
struct ConfigV2 : LegacyConfig {
  int fps=15,amIndicator=4,pmIndicator=3;
  bool showAmPm=true,ideOta=true;
  ConfigV2(){version=2;}
};
struct ConfigV3 : ConfigV2 {
  bool showWeekday=true;
  ConfigV3(){version=3;}
};
// v4 adds the hourly-art animations that the daily rotation may also play.
// Bit i selects HourlyArt style i; animationMask keeps its original PetArt meaning.
struct Config : ConfigV3 {
  int hourlyPickMask=0;
  Config(){version=4;}
};
Config value;
SemaphoreHandle_t mutex;
std::atomic<uint32_t> revision{0};
String adminPassword,apPassword;
Preferences prefs;
Config get(){xSemaphoreTake(mutex,portMAX_DELAY);Config c=value;xSemaphoreGive(mutex);return c;}
void publish(const Config &c){xSemaphoreTake(mutex,portMAX_DELAY);value=c;xSemaphoreGive(mutex);++revision;}
esp_err_t lastSaveError=ESP_OK;
bool save(const Config &c){lastSaveError=Storage::putBlob("pixel-clock","config4",&c,sizeof(c));if(lastSaveError!=ESP_OK)return false;publish(c);return true;}
void begin(){
  mutex=xSemaphoreCreateMutex();prefs.begin("pixel-clock",false);
  Config c;
  if(prefs.getBytesLength("config4")==sizeof(c)){prefs.getBytes("config4",&c,sizeof(c));if(c.version!=4)c=Config();}
  else if(prefs.getBytesLength("config3")==sizeof(ConfigV3)){
    ConfigV3 old;prefs.getBytes("config3",&old,sizeof(old));
    if(old.version==3){static_cast<ConfigV3&>(c)=old;c.version=4;}
  }
  else if(prefs.getBytesLength("config2")==sizeof(ConfigV2)){
    ConfigV2 old;prefs.getBytes("config2",&old,sizeof(old));
    if(old.version==2){static_cast<ConfigV2&>(c)=old;c.version=4;}
  }
  else if(prefs.getBytesLength("config")==sizeof(LegacyConfig)){
    LegacyConfig old;prefs.getBytes("config",&old,sizeof(old));
    if(old.version==1){static_cast<LegacyConfig&>(c)=old;c.version=4;}
  } // A blank/reset device always starts with empty Wi-Fi credentials.
  if(!prefs.getBool("pet-v1",false)){c.animationMask=(c.animationMask&511)|0xfffe00;if(save(c))prefs.putBool("pet-v1",true);}
  c.brightness=ClockRules::brightnessRaw(ClockRules::brightnessLevel(c.brightness));c.nightBrightness=ClockRules::brightnessRaw(ClockRules::brightnessLevel(c.nightBrightness));
  c.animationMask&=0xffffff; // Drop the removed block animation while preserving other selections.
  adminPassword=prefs.getString("admin",OTA_PASSWORD);
  if(adminPassword.length()<12){char s[25];snprintf(s,sizeof(s),"%08lx%08lx%08lx",esp_random(),esp_random(),esp_random());adminPassword=s;}
  apPassword=prefs.getString("apkey",adminPassword.substring(0,12));
  prefs.putString("admin",adminPassword);prefs.putString("apkey",apPassword);publish(c);save(c);
}
void json(JsonDocument &d,const Config &c){
#define FIELD(n) d[#n]=c.n
  d["passwordSet"]=strlen(c.password)>0;FIELD(fps);FIELD(showAmPm);FIELD(showWeekday);FIELD(amIndicator);FIELD(pmIndicator);FIELD(ideOta);
  FIELD(brightness);FIELD(clockMin);FIELD(clockMax);FIELD(animationMin);FIELD(animationMax);
  FIELD(dateEvery);FIELD(dateDuration);FIELD(weatherEvery);FIELD(weatherDuration);FIELD(weatherRefresh);
  FIELD(transitionClock);FIELD(transitionArt);FIELD(transitionMs);FIELD(animationMask);FIELD(hourlyPickMask);FIELD(speed);
  FIELD(utcOffset);FIELD(nightStart);FIELD(nightEnd);FIELD(nightBrightness);FIELD(dateEnabled);
  FIELD(weatherEnabled);FIELD(autoLocation);FIELD(located);FIELD(showSeconds);FIELD(nightEnabled);
  FIELD(hour12);FIELD(rotate);FIELD(startup);FIELD(latitude);FIELD(longitude);FIELD(ssid);FIELD(hostname);FIELD(location);
#undef FIELD
}
bool parse(JsonDocument &d,Config &c,String &error){
  auto number=[&](const char *key,int &v,int lo,int hi){
    if(d[key].isNull())return true;
    if(!d[key].is<int>()||d[key].as<int>()<lo||d[key].as<int>()>hi){error=String("Invalid ")+key;return false;}
    v=d[key].as<int>();return true;
  };
#define NUM(n,l,h) if(!number(#n,c.n,l,h))return false
  NUM(fps,0,25);NUM(amIndicator,0,4);NUM(pmIndicator,0,4);
  if(c.fps!=0&&c.fps!=10&&c.fps!=15&&c.fps!=20&&c.fps!=25){error="Invalid fps";return false;}
  NUM(brightness,0,7);NUM(clockMin,5,300);NUM(clockMax,5,300);NUM(animationMin,2,120);NUM(animationMax,2,120);
  NUM(dateEvery,30,86400);NUM(dateDuration,2,30);NUM(weatherEvery,30,86400);NUM(weatherDuration,2,30);NUM(weatherRefresh,10,180);
  NUM(transitionClock,0,5);NUM(transitionArt,0,5);NUM(transitionMs,160,2000);NUM(animationMask,0,16777215);NUM(hourlyPickMask,0,1023);NUM(speed,25,300);
  NUM(utcOffset,-720,840);NUM(nightStart,0,23);NUM(nightEnd,0,23);NUM(nightBrightness,0,7);NUM(startup,0,2);
#undef NUM
#define BOOL(n) if(!d[#n].isNull()){if(!d[#n].is<bool>()){error="Invalid " #n;return false;}c.n=d[#n].as<bool>();}
  BOOL(showAmPm);BOOL(showWeekday);BOOL(ideOta);
  BOOL(dateEnabled);BOOL(weatherEnabled);BOOL(autoLocation);BOOL(showSeconds);BOOL(nightEnabled);BOOL(hour12);BOOL(rotate);BOOL(located);
#undef BOOL
  if(c.showAmPm&&c.amIndicator==c.pmIndicator){error="AM and PM need different indicators";return false;}
  if((!d["brightness"].isNull()&&c.brightness%2==0)||(!d["nightBrightness"].isNull()&&c.nightBrightness%2==0)){error="Brightness must use one of four levels";return false;}
  if(c.clockMin>c.clockMax||c.animationMin>c.animationMax){error="Minimum exceeds maximum";return false;}
  if(!d["latitude"].isNull()){if(!d["latitude"].is<double>()){error="Invalid latitude";return false;}c.latitude=d["latitude"];}
  if(!d["longitude"].isNull()){if(!d["longitude"].is<double>()){error="Invalid longitude";return false;}c.longitude=d["longitude"];}
  if(!isfinite(c.latitude)||!isfinite(c.longitude)||c.latitude<-90||c.latitude>90||c.longitude<-180||c.longitude>180){error="Invalid coordinates";return false;}
  auto str=[&](const char *key,char *out,size_t size){
    if(d[key].isNull())return true;
    if(!d[key].is<const char*>()||strlen(d[key].as<const char*>())>=size){error=String("Invalid ")+key;return false;}
    strlcpy(out,d[key].as<const char*>(),size);return true;
  };
  if(!str("ssid",c.ssid,sizeof(c.ssid))||!str("hostname",c.hostname,sizeof(c.hostname))||!str("location",c.location,sizeof(c.location)))return false;
  if(d["password"].is<const char*>()&&strlen(d["password"])>0){if(!str("password",c.password,sizeof(c.password)))return false;}
  if(d["openNetwork"].as<bool>())c.password[0]=0;
  if(!strlen(c.hostname)||c.hostname[0]=='-'||c.hostname[strlen(c.hostname)-1]=='-'){error="Invalid hostname";return false;}
  for(char ch:String(c.hostname))if(!isalnum((unsigned char)ch)&&ch!='-'){error="Hostname: letters, digits and hyphens only";return false;}
  return true;
}
}
