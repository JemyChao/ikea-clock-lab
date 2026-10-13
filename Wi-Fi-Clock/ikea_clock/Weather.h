#pragma once
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "WeatherRoots.h"
#include "Settings.h"
namespace Weather {
struct State{bool valid=false;float temperature=0;int code=-1,isDay=-1,interval=0;float feels=NAN,humidity=NAN,wind=NAN,precipitation=NAN;time_t observed=0,fetched=0;char error[100]="Waiting for network time";char place[80]={};};
State state;SemaphoreHandle_t mutex;std::atomic<bool> refresh{true};
State get(){xSemaphoreTake(mutex,portMAX_DELAY);State s=state;xSemaphoreGive(mutex);return s;}
void put(State s){xSemaphoreTake(mutex,portMAX_DELAY);state=s;xSemaphoreGive(mutex);}
bool fetch(String url,JsonDocument &d,String &error){
  WiFiClientSecure client;client.setCACert(WEATHER_ROOTS);client.setHandshakeTimeout(8);
  HTTPClient http;http.setConnectTimeout(5000);http.setTimeout(6000);http.useHTTP10(true);
  if(!http.begin(client,url)){error="HTTPS start failed";return false;}
  int code=http.GET();if(code!=200){error=String("Weather HTTP ")+code;http.end();return false;}
  auto result=deserializeJson(d,http.getStream());http.end();
  if(result){error="Weather JSON invalid";return false;}return true;
}
void task(void *){
  uint32_t lastAttempt=0;bool attempted=false;
  struct Geo {time_t at=0;double lat=0,lon=0;char ssid[33]={},place[80]={};} cache;
  Preferences geoPrefs;geoPrefs.begin("clock-geo",false);
  if(geoPrefs.getBytesLength("location")==sizeof(cache))geoPrefs.getBytes("location",&cache,sizeof(cache));
  for(;;){
    auto c=Settings::get();bool due=!attempted||millis()-lastAttempt>=uint32_t(c.weatherRefresh)*60000;
    if(c.weatherEnabled&&WiFi.status()==WL_CONNECTED&&time(nullptr)>1704067200&&(due||(refresh.load()&&(!attempted||millis()-lastAttempt>=60000)))){
      refresh=false;lastAttempt=millis();attempted=true;State s=get();String error;bool located=c.located;
      double lat=c.latitude,lon=c.longitude;String place=c.location;
      if(c.autoLocation){
        bool cached=cache.at>1704067200&&time(nullptr)>=cache.at&&time(nullptr)-cache.at<86400&&strcmp(cache.ssid,c.ssid)==0;
        if(!cached){
          JsonDocument geo;
          bool ok=fetch("https://ipapi.co/json/",geo,error)&&geo["latitude"].is<double>()&&geo["longitude"].is<double>();
          if(!ok){geo.clear();ok=fetch("https://ipwho.is/",geo,error)&&geo["success"].as<bool>()&&geo["latitude"].is<double>()&&geo["longitude"].is<double>();}
          if(ok){
            double a=geo["latitude"],b=geo["longitude"];
            if(isfinite(a)&&isfinite(b)&&a>=-90&&a<=90&&b>=-180&&b<=180){
              cache.at=time(nullptr);cache.lat=a;cache.lon=b;strlcpy(cache.ssid,c.ssid,sizeof(cache.ssid));strlcpy(cache.place,geo["city"]|"IP location",sizeof(cache.place));
              geoPrefs.putBytes("location",&cache,sizeof(cache));cached=true;
            }
          }
        }
        located=cached;
        if(cached){lat=cache.lat;lon=cache.lon;place=cache.place;error="";}
      }
      if(located){
        JsonDocument d;
        String url="https://api.open-meteo.com/v1/forecast?latitude="+String(lat,5)+"&longitude="+String(lon,5)+"&current=temperature_2m,weather_code,relative_humidity_2m,apparent_temperature,wind_speed_10m,precipitation,is_day&wind_speed_unit=kmh&temperature_unit=celsius&precipitation_unit=mm&timeformat=unixtime&timezone=UTC";
        if(fetch(url,d,error)&&d["current"]["temperature_2m"].is<float>()&&d["current"]["time"].is<long>()){
          float t=d["current"]["temperature_2m"];time_t observed=d["current"]["time"].as<long>();
          if(isfinite(t)&&t>=-90&&t<=65&&observed>1704067200){s.valid=true;s.temperature=t;auto cur=d["current"];s.code=cur["weather_code"]|-1;s.isDay=cur["is_day"]|-1;s.interval=cur["interval"]|0;
            auto field=[&](const char *key,float lo,float hi){if(!cur[key].is<float>())return NAN;float v=cur[key];return isfinite(v)&&v>=lo&&v<=hi?v:NAN;};
            s.feels=field("apparent_temperature",-120,100);s.humidity=field("relative_humidity_2m",0,100);s.wind=field("wind_speed_10m",0,500);s.precipitation=field("precipitation",0,1000);s.observed=observed;s.fetched=time(nullptr);strlcpy(s.place,place.c_str(),sizeof(s.place));error="";}
          else error="Weather value out of range";
        }else if(error.isEmpty())error="Weather fields missing";
      }else if(error.isEmpty())error="Location unavailable; set city manually";
      auto latest=Settings::get();
      if(c.autoLocation==latest.autoLocation&&c.latitude==latest.latitude&&c.longitude==latest.longitude&&!strcmp(c.location,latest.location)&&!strcmp(c.ssid,latest.ssid)){strlcpy(s.error,error.c_str(),sizeof(s.error));put(s);}
      else refresh=true;
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
void begin(){mutex=xSemaphoreCreateMutex();xTaskCreate(task,"weather",12288,nullptr,1,nullptr);}
bool usable(){auto s=get();time_t age=time(nullptr)-s.observed;return s.valid&&age>=-300&&age<7200;}
const char *condition(const State &s){switch(s.code){case 0:return s.isDay==0?"CLEAR NIGHT":"SUNNY";case 1:return "MOSTLY CLEAR";case 2:return "PARTLY CLOUDY";case 3:return "CLOUDY";case 45:case 48:return "FOG";case 51:case 53:case 55:return "DRIZZLE";case 56:case 57:return "FREEZING DRIZZLE";case 61:case 63:return "RAIN";case 65:return "HEAVY RAIN";case 66:case 67:return "FREEZING RAIN";case 71:case 73:case 75:case 77:case 85:case 86:return "SNOW";case 80:case 81:case 82:return "SHOWERS";case 95:case 96:case 97:case 99:return "THUNDERSTORM";default:return "UNKNOWN";}}

}
