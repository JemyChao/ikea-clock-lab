#pragma once
#include <ArduinoJson.h>
#include <nvs.h>
namespace Storage {
esp_err_t putBlob(const char *space,const char *key,const void *data,size_t size){
  nvs_handle_t h;esp_err_t err=nvs_open(space,NVS_READWRITE,&h);if(err!=ESP_OK)return err;
  err=nvs_set_blob(h,key,data,size);if(err==ESP_OK)err=nvs_commit(h);nvs_close(h);return err;
}
String error(esp_err_t err){return String(err==ESP_ERR_NVS_NOT_ENOUGH_SPACE?"儲存空間不足":"儲存失敗")+"（"+esp_err_to_name(err)+"）";}
void json(JsonDocument &d){
  nvs_stats_t stats={};
  if(nvs_get_stats(nullptr,&stats)!=ESP_OK)return;
  d["used_entries"]=stats.used_entries;d["free_entries"]=stats.free_entries;d["total_entries"]=stats.total_entries;
}
}
