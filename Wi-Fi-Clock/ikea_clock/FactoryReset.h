#pragma once
#include <Preferences.h>
#include <LittleFS.h>
#include <nvs_flash.h>
namespace FactoryReset {
// Only called from the physical gesture. No remotely callable erase endpoint.
bool request(){Preferences p;if(!p.begin("clock-reset",false))return false;bool ok=p.putBool("pending",true)==1;p.end();if(ok)ESP.restart();return ok;}
void boot(){
 Preferences p;p.begin("clock-reset",false);bool pending=p.getBool("pending",false);p.end();if(!pending)return;
 // Erase files first. If interrupted, the NVS intent survives and boot retries.
 LittleFS.begin(false);if(!LittleFS.format()){Serial.println("Factory reset: file erase failed");return;}LittleFS.end();
 nvs_flash_deinit();esp_err_t e=nvs_flash_erase();if(e==ESP_OK)e=nvs_flash_init();
 if(e!=ESP_OK){Serial.println("Factory reset: NVS erase failed");return;}
 Serial.println("Factory reset complete; setup AP will open");
}
}
