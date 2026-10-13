#pragma once
#include "Settings.h"
namespace AudioSettings {
struct Config {bool enabled=true,hourlyChime=true,sceneSounds=true;};
Config value;Preferences prefs;SemaphoreHandle_t mutex;
Config get(){xSemaphoreTake(mutex,portMAX_DELAY);auto c=value;xSemaphoreGive(mutex);return c;}
void begin(){mutex=xSemaphoreCreateMutex();prefs.begin("clock-audio",false);uint32_t b=prefs.getUInt("flags",7);value={bool(b&1),bool(b&2),bool(b&4)};}
bool store(Config c){if(prefs.putUInt("flags",uint32_t(c.enabled)|(uint32_t(c.hourlyChime)<<1)|(uint32_t(c.sceneSounds)<<2))!=4)return false;value=c;return true;}
bool toggle(){xSemaphoreTake(mutex,portMAX_DELAY);auto c=value;c.enabled=!c.enabled;bool ok=store(c);xSemaphoreGive(mutex);return ok;}
void json(JsonDocument &d){auto c=get();d["enabled"]=c.enabled;d["hourlyChime"]=c.hourlyChime;d["sceneSounds"]=c.sceneSounds;}
bool save(JsonDocument &d,String &error){for(const char *k:{"enabled","hourlyChime","sceneSounds"})if(!d[k].isNull()&&!d[k].is<bool>()){error="Expected boolean";return false;}xSemaphoreTake(mutex,portMAX_DELAY);auto c=value;if(!d["enabled"].isNull())c.enabled=d["enabled"].as<bool>();if(!d["hourlyChime"].isNull())c.hourlyChime=d["hourlyChime"].as<bool>();if(!d["sceneSounds"].isNull())c.sceneSounds=d["sceneSounds"].as<bool>();bool ok=store(c);xSemaphoreGive(mutex);if(!ok)error="Flash save failed";return ok;}
}
