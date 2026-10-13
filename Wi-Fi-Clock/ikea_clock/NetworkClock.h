#pragma once
#include <WiFi.h>
#include <atomic>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <ArduinoOTA.h>
#include <esp_sntp.h>
#include "Settings.h"
#include "Storage.h"
#include "Weather.h"
#include "PetSettings.h"
#include "PetArt.h"
#include "HourlyArt.h"
#include "PhraseStore.h"
#include "CustomArt.h"
#include "DrawPage.h"
#include "WebPage.h"
#include "UiAssets.h"

#include "TestPage.h"
#include "Marquee.h"
#include "MarqueePage.h"
#include "PixelFontPage.h"
bool enqueueCommand(String command);
String clockStatusJson();
namespace NetworkClock {
WebServer server(80);DNSServer dns;
std::atomic<bool> gotNtp{false},hasNtp{false},updating{false},connected{false},apActive{false},requestAP{false},requestAPStop{false},restoreWiFi{false};
std::atomic<uint32_t> ntpCount{0};
bool ideOtaActive=false;
bool wasConnected=false,uploadAllowed=false,uploadOk=false;
uint32_t lastAttempt=0,rebootAt=0,connectedAt=0,reconnectAt=0;String apName;
void setIdeOTA(bool enabled){
  if(ideOtaActive){ArduinoOTA.end();MDNS.disableArduino();ideOtaActive=false;}
  if(!enabled)return;
  auto c=Settings::get();
  ArduinoOTA.setMdnsEnabled(false).setHostname(c.hostname).setPort(3232).setPassword(Settings::adminPassword.c_str());
  ArduinoOTA.onStart([]{updating=true;});
  ArduinoOTA.onError([](ota_error_t){updating=false;});
  ArduinoOTA.begin();MDNS.enableArduino(3232,true);ideOtaActive=true;
}
void timeSynced(timeval *){hasNtp=true;gotNtp=true;++ntpCount;}
bool fromAP(){return apActive&&server.client().localIP()==WiFi.softAPIP();}
// Password-free local web access; IDE OTA retains its password.
bool credentialsOK(){return true;}
bool authorized(){return true;}
bool mutation(){if(!authorized())return false;if(server.header("Origin")!=String("http://")+server.header("Host")){server.send(403,"text/plain","Origin rejected");return false;}return true;}
void sendJSON(JsonDocument &d){String s;serializeJson(d,s);server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",s);}
bool body(JsonDocument &d){if(server.arg("plain").length()>4096||deserializeJson(d,server.arg("plain"))){server.send(400,"text/plain","Invalid JSON");return false;}return true;}
template<size_t N> void sendAsset(const char *type,const uint8_t (&bytes)[N]){server.sendHeader("Cache-Control","no-store");server.sendHeader("Content-Encoding","gzip");server.send_P(200,type,reinterpret_cast<const char*>(bytes),N);}
void startAP(){
  if(apActive)return;
  WiFi.mode(WIFI_AP_STA);WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));
  apActive=WiFi.softAP(apName.c_str());
  if(apActive)dns.start(53,"*",WiFi.softAPIP());
  connectedAt=millis();
}
void sync(){
  auto c=Settings::get();char tz[24];int offset=-c.utcOffset;
  snprintf(tz,sizeof(tz),"UTC%s%d:%02d",offset<0?"-":"+",abs(offset)/60,abs(offset)%60);
  configTzTime(tz,"time.google.com","pool.ntp.org","time.cloudflare.com");
}
void reconnect(){
  auto c=Settings::get();WiFi.disconnect(false,false);WiFi.setHostname(c.hostname);
  if(strlen(c.ssid))WiFi.begin(c.ssid,c.password);else startAP();lastAttempt=millis();
}
void routes(){
  const char *headers[]={"Origin","Host","Cookie"};server.collectHeaders(headers,3);
  server.on("/",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");sendAsset("text/html; charset=utf-8",PAGE);});
  server.on("/ui.css",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");sendAsset("text/css; charset=utf-8",UI_CSS);});
  server.on("/ui.js",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");sendAsset("application/javascript; charset=utf-8",UI_JS);});
  server.on("/settings",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");sendAsset("text/html; charset=utf-8",PAGE);});
  server.on("/audio",HTTP_GET,[]{JsonDocument d;AudioSettings::json(d);sendJSON(d);});
  server.on("/audio",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;String error;if(!AudioSettings::save(d,error)){server.send(400,"text/plain",error);return;}enqueueCommand("CUE 2");server.send(200,"application/json","{\"saved\":true}");});
  server.on("/draw",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");sendAsset("text/html; charset=utf-8",DRAW_PAGE);});
  server.on("/art",HTTP_GET,[]{JsonDocument d;CustomArt::json(d,server.hasArg("slot")?server.arg("slot").toInt():-1);sendJSON(d);});
  server.on("/art",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;String error;if(!CustomArt::save(d,error)){server.send(400,"text/plain",error);return;}enqueueCommand("CUE 2");server.send(200,"application/json","{\"saved\":true}");});
  server.on("/art/play",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;if(!d["slot"].is<int>()||d["slot"].as<int>()<0||d["slot"].as<int>()>=4){server.send(400,"text/plain","Invalid slot");return;}if(!enqueueCommand("DRAW "+String(d["slot"].as<int>()))){server.send(503,"text/plain","Busy");return;}server.send(202,"application/json","{\"accepted\":true}");});
  server.on("/admin",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");sendAsset("text/html; charset=utf-8",PAGE);});
  server.on("/login",HTTP_GET,[]{server.sendHeader("Location","/");server.send(302,"text/plain","");});
  server.on("/font-license",HTTP_GET,[]{sendAsset("text/plain; charset=utf-8",PIXEL_FONT_LICENSE);});
  server.on("/pixel-font.js",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");sendAsset("application/javascript; charset=utf-8",PIXEL_FONT_JS);});
  server.on("/marquee",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");sendAsset("text/html; charset=utf-8",MARQUEE_PAGE);});
  server.on("/marquee",HTTP_POST,[]{
    if(!mutation())return;JsonDocument d;
    if(server.arg("plain").length()>17000||deserializeJson(d,server.arg("plain"))||!d["enabled"].is<bool>()){server.send(400,"text/plain","Invalid marquee request");return;}
    if(!d["enabled"].as<bool>())Marquee::stop();
    else {String error;if(!Marquee::start(d,error)){server.send(400,"text/plain",error);return;}}
    server.send(200,"application/json","{\"accepted\":true}");
  });
  server.on("/pins",HTTP_GET,[]{JsonDocument d;Pins::json(d);sendJSON(d);});
  server.on("/pins",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;String error;if(!Pins::save(d,error)){server.send(400,"text/plain",error);return;}server.send(200,"application/json","{\"saved\":true,\"rebooting\":true}");rebootAt=millis()+1500;});
  server.on("/pet",HTTP_GET,[]{JsonDocument d;PetSettings::json(d);sendJSON(d);});
  server.on("/thumbnails",HTTP_GET,[]{
    JsonDocument d;auto daily=d["daily"].to<JsonArray>();auto hourly=d["hourly"].to<JsonArray>();
    auto add=[](JsonArray a,int id,IkeaMatrix::Frame &f){auto o=a.add<JsonObject>();o["id"]=id;String hex;hex.reserve(168);char b[5];for(int x=0;x<42;x++){uint16_t c=0;for(int y=0;y<9;y++)if(f.getPixel(x,y))c|=1<<y;snprintf(b,sizeof(b),"%04x",c);hex+=b;}o["columns"]=hex;};
    const uint32_t age[]={500,650,700,450,850,1000,2600,700,800,850,500,600,0,1000,2000,250,1500,0,750,750,1900,220,1680,0};
    for(int i=0;i<PetArt::COUNT;i++){IkeaMatrix::Frame f;PetArt::render(f,PetArt::scenes[i].mode,age[i]);add(daily,i,f);}
    for(int i=0;i<HourlyArt::COUNT;i++){IkeaMatrix::Frame f;HourlyArt::thumbnail(f,i);add(hourly,i,f);}sendJSON(d);
  });
  server.on("/phrases",HTTP_GET,[]{JsonDocument d;if(server.hasArg("id")){int id=server.arg("id").toInt();if(id<0||id>=PhraseStore::COUNT){server.send(400,"text/plain","Invalid phrase");return;}PhraseStore::jsonEntry(d.to<JsonObject>(),id,PhraseStore::get(id));}else PhraseStore::json(d);sendJSON(d);});
  server.on("/phrases",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;String error;if(!PhraseStore::save(d,error)){server.send(400,"text/plain",error);return;}server.send(200,"application/json","{\"saved\":true}");});
  server.on("/phrases/play",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;if(!d["id"].is<int>()||d["id"].as<int>()<0||d["id"].as<int>()>=PhraseStore::COUNT){server.send(400,"text/plain","Invalid phrase");return;}if(!enqueueCommand("PHRASE "+String(d["id"].as<int>()))){server.send(503,"text/plain","Busy");return;}server.send(202,"application/json","{\"accepted\":true}");});
  server.on("/pet",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;String error;if(!PetSettings::save(d,error)){server.send(400,"text/plain",error);return;}enqueueCommand("CUE 2");server.send(200,"application/json","{\"saved\":true}");});
  server.on("/hourly/play",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;if(!d["style"].is<int>()||d["style"].as<int>()< -1||d["style"].as<int>()>9){server.send(400,"text/plain","Invalid style");return;}if(!enqueueCommand("HOURLY "+String(d["style"].as<int>()))){server.send(503,"text/plain","Busy");return;}server.send(202,"application/json","{\"accepted\":true}");});
  server.on("/sound",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;if(!d["profile"].is<int>()||d["profile"].as<int>()<0||d["profile"].as<int>()>4){server.send(400,"text/plain","Invalid sound");return;}if(!enqueueCommand("SOUND "+String(d["profile"].as<int>()))){server.send(503,"text/plain","Busy");return;}server.send(202,"application/json","{\"accepted\":true}");});
  server.on("/pet/play",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;if(!d["scene"].is<int>()||d["scene"].as<int>()< -1||d["scene"].as<int>()>=PetArt::COUNT){server.send(400,"text/plain","Invalid scene");return;}if(!enqueueCommand("PLAY "+String(d["scene"].as<int>()))){server.send(503,"text/plain","Busy");return;}server.send(202,"application/json","{\"accepted\":true}");});
  server.on("/alarms",HTTP_GET,[]{JsonDocument d;deserializeJson(d,clockStatusJson());String s;serializeJson(d["buttons"],s);server.send(200,"application/json",s);});
  server.on("/alarms",HTTP_POST,[]{
    if(!mutation())return;JsonDocument d;if(!body(d))return;
    String action=d["action"]|"";String cmd;
    if(action=="stop")cmd="ALSTOP";
    else if(action=="snooze")cmd="ALSNOOZE";
    else if(action=="led"){
      if(!d["index"].is<int>()||d["index"].as<int>()<0||d["index"].as<int>()>2){server.send(400,"text/plain","Invalid LED");return;}
      cmd="ALLED "+String(d["index"].as<int>());
    }else if(action=="save"||action=="test"){
      if(!d["id"].is<int>()||d["id"].as<int>()<1||d["id"].as<int>()>2){server.send(400,"text/plain","Invalid alarm");return;}
      cmd=(action=="save"?"ALSET ":"ALTEST ")+String(d["id"].as<int>()-1);
      if(action=="save"){
        if(!d["hour"].is<int>()||d["hour"].as<int>()<0||d["hour"].as<int>()>23||!d["minute"].is<int>()||d["minute"].as<int>()<0||d["minute"].as<int>()>59||!d["enabled"].is<bool>()){server.send(400,"text/plain","Invalid alarm setting");return;}
        cmd+=" "+String(d["hour"].as<int>())+" "+String(d["minute"].as<int>())+" "+String(d["enabled"].as<bool>()?1:0);
      }
    }else{server.send(400,"text/plain","Invalid alarm action");return;}
    if(!enqueueCommand(cmd)){server.send(503,"text/plain","Busy");return;}server.send(202,"application/json","{\"accepted\":true}");
  });
  server.on("/button",HTTP_POST,[]{if(!mutation())return;JsonDocument d;if(!body(d))return;if(!d["key"].is<int>()||d["key"].as<int>()<1||d["key"].as<int>()>8){server.send(400,"text/plain","Invalid key");return;}if(!enqueueCommand(String(d["long"]|false?"BUTTONL ":"BUTTON ")+String(d["key"].as<int>()))){server.send(503,"text/plain","Busy");return;}server.send(202,"application/json","{\"accepted\":true}");});
  server.on("/buzzer",HTTP_POST,[]{
    if(!mutation())return;JsonDocument d;if(!body(d))return;
    if(!d["stop"].is<bool>()){server.send(400,"text/plain","Invalid stop");return;}
    if(!enqueueCommand(d["stop"].as<bool>()?"BUZZER STOP":"BUZZER")){server.send(503,"text/plain","Busy");return;}
    server.send(202,"application/json","{\"accepted\":true}");
  });
  server.on("/test",HTTP_GET,[]{
    server.sendHeader("Cache-Control","no-store");sendAsset("text/html; charset=utf-8",TEST_PAGE);
  });
  server.on("/test",HTTP_POST,[]{
    if(server.header("Origin")!=String("http://")+server.header("Host")){server.send(403,"text/plain","Origin rejected");return;}
    JsonDocument d;if(!body(d))return;
    if(!d["enabled"].is<bool>()){server.send(400,"text/plain","Invalid enabled");return;}
    String cmd="TEST STOP";
    if(d["enabled"].as<bool>()){
      const char *keys[]={"pattern","policy","hz","brightness","seconds","flow"};int lo[]={0,0,1,0,0,0},hi[]={5,2,25,7,1,1};
      if(d["flow"].isNull())d["flow"]=0;
      cmd="TEST";for(int i=0;i<6;i++){
        if(!d[keys[i]].is<int>()||d[keys[i]].as<int>()<lo[i]||d[keys[i]].as<int>()>hi[i]){server.send(400,"text/plain",String("Invalid ")+keys[i]);return;}
        cmd+=" "+String(d[keys[i]].as<int>());
      }
    }
    if(!enqueueCommand(cmd)){server.send(503,"text/plain","Command queue busy");return;}
    server.send(202,"application/json","{\"accepted\":true}");
  });
  server.on("/status",HTTP_GET,[]{
    JsonDocument d;deserializeJson(d,clockStatusJson());auto c=Settings::get();auto w=Weather::get();
    JsonDocument audio;AudioSettings::json(audio);d["audio"]=audio.as<JsonObject>();d["ide_ota"]=ideOtaActive;d["ide_ota_port"]=3232;
    d["connected"]=connected.load();d["ip"]=WiFi.localIP().toString();d["hostname"]=c.hostname;d["ap"]=apActive.load();d["ap_name"]=apName;
    d["weather"]["condition"]=Weather::condition(w);d["weather"]["code"]=w.code;d["weather"]["is_day"]=w.isDay;d["weather"]["feels_like"]=w.feels;d["weather"]["humidity"]=w.humidity;d["weather"]["wind_kmh"]=w.wind;d["weather"]["precipitation_mm"]=w.precipitation;d["weather"]["interval_seconds"]=w.interval;
    d["weather"]["valid"]=w.valid;d["weather"]["stale"]=!w.valid||time(nullptr)-w.observed>=7200||time(nullptr)-w.observed< -300;
    d["weather"]["temperature"]=w.temperature;d["weather"]["fetched"]=w.fetched;d["weather"]["observed"]=w.observed;d["weather"]["place"]=w.place;d["weather"]["error"]=w.error;
    sendJSON(d);
  });
  server.on("/config",HTTP_GET,[]{if(!authorized())return;JsonDocument d;Settings::json(d,Settings::get());sendJSON(d);});
  server.on("/storage",HTTP_GET,[]{JsonDocument d;Storage::json(d);sendJSON(d);});
  server.on("/config",HTTP_POST,[]{
    if(!mutation())return;JsonDocument d;if(!body(d))return;
    auto old=Settings::get(),c=old;String error;
    if(!Settings::parse(d,c,error)){server.send(400,"text/plain",error);return;}
    if(!Settings::save(c)){server.send(500,"text/plain",Storage::error(Settings::lastSaveError));return;}enqueueCommand("CUE 2");
    bool locationChanged=c.autoLocation!=old.autoLocation||c.latitude!=old.latitude||c.longitude!=old.longitude||strcmp(c.location,old.location)||strcmp(c.ssid,old.ssid);
    if(locationChanged){auto w=Weather::get();w.valid=false;w.place[0]=0;Weather::put(w);}
    if(locationChanged||c.weatherEnabled!=old.weatherEnabled||c.weatherRefresh!=old.weatherRefresh)Weather::refresh=true;
    bool changed=strcmp(c.ssid,old.ssid)||strcmp(c.password,old.password)||strcmp(c.hostname,old.hostname);
    if(changed){startAP();reconnectAt=millis()+1000;}else if(c.utcOffset!=old.utcOffset)sync();
    server.send(200,"application/json","{\"saved\":true}");
  });
  server.on("/scan",HTTP_POST,[]{if(!mutation())return;int n=WiFi.scanComplete();if(n!=-1){WiFi.scanDelete();WiFi.scanNetworks(true);}server.send(202,"application/json","{\"scanning\":true}");});
  server.on("/scan",HTTP_GET,[]{if(!authorized())return;JsonDocument d;int n=WiFi.scanComplete();d["scanning"]=n==-1;auto arr=d["networks"].to<JsonArray>();for(int i=0;i<n&&i<30;i++){auto o=arr.add<JsonObject>();o["ssid"]=WiFi.SSID(i);o["rssi"]=WiFi.RSSI(i);o["open"]=WiFi.encryptionType(i)==WIFI_AUTH_OPEN;}sendJSON(d);});
  server.on("/mode",HTTP_POST,[]{
    if(!mutation())return;String mode;
    if(server.hasArg("mode"))mode=server.arg("mode");else{JsonDocument d;if(!body(d))return;mode=d["mode"].as<String>();}
    String allowed="|AUTO|CLOCK|DATE|WEATHER|STATUS|";for(const auto &scene:PetArt::scenes)allowed+=String(scene.name)+"|";
    if(mode.isEmpty()||allowed.indexOf("|"+mode+"|")<0){server.send(400,"text/plain","Invalid mode");return;}
    if(!enqueueCommand(mode=="STATUS"?"STATUS_TEXT":mode)){server.send(503,"text/plain","Command queue busy");return;}server.send(200,"application/json","{\"ok\":true}");
  });
  server.on("/ap",HTTP_POST,[]{if(!mutation())return;startAP();server.send(200,"application/json","{\"ok\":true}");});
  server.on("/sync",HTTP_POST,[]{if(!mutation())return;sync();server.send(200,"application/json","{\"ok\":true}");});
  server.on("/time",HTTP_POST,[]{if(!mutation())return;if(connected){server.send(409,"text/plain","Network time active; manual time is available offline only");return;}JsonDocument d;if(!body(d))return;long long epoch=d["epoch"]|0LL;if(epoch<1704067200LL||epoch>4102444800LL){server.send(400,"text/plain","Invalid time");return;}enqueueCommand("T "+String(epoch));server.send(200,"application/json","{\"ok\":true}");});
  server.on("/weather/refresh",HTTP_POST,[]{if(!mutation())return;Weather::refresh=true;server.send(200,"application/json","{\"ok\":true}");});
  server.on("/update",HTTP_POST,[]{
    if(!uploadAllowed){server.send(403,"text/plain","Authentication or origin rejected");return;}
    server.sendHeader("Connection","close");
    if(uploadOk){server.send(200,"text/plain","OK - firmware verified; rebooting");rebootAt=millis()+750;}
    else{server.send(500,"text/plain","Firmware update failed");updating=false;}
    uploadAllowed=false;
  },[]{
    HTTPUpload &u=server.upload();
    if(u.status==UPLOAD_FILE_START){
      uploadOk=false;uploadAllowed=credentialsOK()&&server.header("Origin")==String("http://")+server.header("Host");
      if(!uploadAllowed)return;
      updating=true;
      if(!Update.begin(UPDATE_SIZE_UNKNOWN)){updating=false;Update.printError(Serial);}
    }else if(uploadAllowed&&u.status==UPLOAD_FILE_WRITE){
      if(updating&&Update.write(u.buf,u.currentSize)!=u.currentSize){updating=false;Update.abort();}
    }else if(uploadAllowed&&u.status==UPLOAD_FILE_END){
      uploadOk=updating&&Update.end(true);if(!uploadOk){updating=false;Update.printError(Serial);}
    }else if(u.status==UPLOAD_FILE_ABORTED){Update.abort();updating=false;uploadAllowed=false;}
  });

  server.onNotFound([]{if(fromAP()){server.sendHeader("Location","http://192.168.4.1/");server.send(302,"text/plain","");}else server.send(404,"text/plain","Not found");});
  server.begin();
}
void begin(){
  pinMode(3,OUTPUT);digitalWrite(3,LOW);pinMode(14,OUTPUT);digitalWrite(14,LOW);
  char suffix[7];snprintf(suffix,sizeof(suffix),"%06lx",uint32_t(ESP.getEfuseMac()>>24)&0xffffff);
  apName=String("IKEA-Clock-")+suffix;
  WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);sntp_set_time_sync_notification_cb(timeSynced);
  routes();reconnect();
}
void poll(){
  bool online=WiFi.status()==WL_CONNECTED;connected=online;
  if(online&&!wasConnected){connectedAt=millis();sync();auto c=Settings::get();setIdeOTA(false);MDNS.end();if(MDNS.begin(c.hostname)){MDNS.addService("http","tcp",80);setIdeOTA(c.ideOta);}Weather::refresh=true;}
  if(!online&&wasConnected){lastAttempt=millis();setIdeOTA(false);}
  if(online&&Settings::get().ideOta!=ideOtaActive)setIdeOTA(Settings::get().ideOta);
  wasConnected=online;
  if(requestAPStop.exchange(false)){dns.stop();WiFi.softAPdisconnect(true);apActive=false;}
  if(requestAP.exchange(false))startAP();
  if(restoreWiFi.exchange(false)){auto c=Settings::get();strlcpy(c.ssid,WIFI_SSID,sizeof(c.ssid));strlcpy(c.password,WIFI_PASSWORD,sizeof(c.password));Settings::save(c);startAP();reconnect();}
  if(reconnectAt&&int32_t(millis()-reconnectAt)>=0){reconnectAt=0;reconnect();}
  if(!online&&millis()-lastAttempt>30000){startAP();auto c=Settings::get();if(strlen(c.ssid))WiFi.begin(c.ssid,c.password);lastAttempt=millis();}
  if(apActive){dns.processNextRequest();if(online&&millis()-connectedAt>120000&&WiFi.softAPgetStationNum()==0){dns.stop();WiFi.softAPdisconnect(true);apActive=false;}}
  server.handleClient();
  if(online&&ideOtaActive&&!updating.load())ArduinoOTA.handle();
  if(rebootAt&&int32_t(millis()-rebootAt)>=0)ESP.restart();
}
}
