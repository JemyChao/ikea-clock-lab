#include <Arduino.h>
#include "FactoryReset.h"
#include <time.h>
#include <sys/time.h>
#include "PinSettings.h"
#include "DisplayDriver.h"
#include "PixelArt.h"
#include "HardwareTest.h"
#include "HiddenVideo.h"
#include "NetworkClock.h"
#include "WeatherArt.h"
#include "MiniGames.h"
#include <esp_system.h>

// Wi-Fi NTP sets the time automatically; T <Unix seconds> remains a USB fallback.
bool timeReady=false;
bool offlineDateUnknown();
uint32_t lastFrame=0,lastLog=0;
int forcedMode=-1,playRestore=-1;
uint32_t playUntil=0,lastStatusMessage=0;
uint32_t infoUntil=0,hourlyUntil=0,hourlyStarted=0,hourlyLength=20000;int infoStage=0,specialRestore=-1;tm hourlyTime={};
void cancelSpecial();void openInfo(int mode);void startHourly(int style);void startHiddenVideo();void startGame(int kind);void endGame();
PhraseStore::Entry currentPhrase;
void startPhrase(int id);void pollPhrases(uint32_t ms);
char petStatusLine[100]="HI HUMAN!",weatherLine[72]="WAITING FOR WEATHER";
uint32_t preparePetStatus();
uint32_t prepareWeather();
String input;
int activeMode=-99,outgoingMode=-99,autoMode=0,lastAnimation=-1;
uint32_t sceneStart=0,outgoingStart=0,transitionStart=0;
uint32_t autoStart=0,autoHold=15000,lastDate=0;
uint32_t TRANSITION_MS=640;
Settings::Config config;
uint32_t settingsRevision=0,lastWeather=0;
int transitionKind=0;
bool transitioning=false;
uint32_t frameCount=0,maxFrameGap=0;
QueueHandle_t commandQueue;
SemaphoreHandle_t statusMutex;
String statusSnapshot="{}";
struct Diagnostic {
 bool enabled=false,first=true;int pattern=0,policy=0,hz=10,brightness=7,seconds=1,flow=0;
 uint32_t started=0,baseWrites=0,baseBus=0,baseControls=0,initialControls=0,hash=0;
} diagnostic;
void endDiagnostic(){diagnostic.enabled=false;activeMode=-99;transitioning=false;Display::initialized=false;}


bool enqueueCommand(String command){
  char buffer[64]={};command.toCharArray(buffer,sizeof(buffer));
  return xQueueSend(commandQueue,buffer,0)==pdTRUE;
}
String clockStatusJson(){
  xSemaphoreTake(statusMutex,portMAX_DELAY);
  String copy=statusSnapshot;xSemaphoreGive(statusMutex);return copy;
}
uint32_t randomHold(int a,int b){return a*1000+esp_random()%((b-a)*1000+1);}
void resetAuto(uint32_t ms){autoMode=0;autoStart=ms;autoHold=randomHold(config.clockMin,config.clockMax);lastDate=lastWeather=lastStatusMessage=ms;}
int automaticMode(uint32_t ms){
 if(ms-autoStart>=autoHold+TRANSITION_MS){
  autoStart=ms;
  if(autoMode!=0){autoMode=0;autoHold=randomHold(config.clockMin,config.clockMax);}
  else if(PetSettings::get().statusEnabled&&ms-lastStatusMessage>=uint32_t(PetSettings::get().statusEvery)*1000){autoHold=preparePetStatus();autoMode=autoHold?14:0;if(!autoHold)autoHold=randomHold(config.clockMin,config.clockMax);lastStatusMessage=ms;}
  else if(!offlineDateUnknown()&&config.dateEnabled&&ms-lastDate>=uint32_t(config.dateEvery)*1000&&(!config.weatherEnabled||!Weather::usable()||ms-lastWeather<uint32_t(config.weatherEvery)*1000||ms-lastDate>=ms-lastWeather)){autoMode=1;autoHold=config.dateDuration*1000;lastDate=ms;}
  else if(!offlineDateUnknown()&&config.weatherEnabled&&Weather::usable()&&ms-lastWeather>=uint32_t(config.weatherEvery)*1000){autoMode=12;autoHold=max(uint32_t(config.weatherDuration*1000),prepareWeather());lastWeather=ms;}
  else{int choices[PetArt::COUNT+CustomArt::SLOTS],count=0;
   for(int i=0;i<PetArt::COUNT;++i)if((config.animationMask&(1<<i))&&PetArt::scenes[i].mode!=lastAnimation)choices[count++]=PetArt::scenes[i].mode;
   count=CustomArt::choices(choices,count,lastAnimation);
   if(!count)for(int i=0;i<PetArt::COUNT;++i)if(config.animationMask&(1<<i))choices[count++]=PetArt::scenes[i].mode;
   if(!count)count=CustomArt::choices(choices,count);
   if(count){autoMode=choices[esp_random()%count];lastAnimation=autoMode;autoHold=randomHold(config.animationMin,config.animationMax);if(autoMode>=50)autoHold=max(autoHold,CustomArt::duration(autoMode-50));}
   else{autoMode=0;autoHold=randomHold(config.clockMin,config.clockMax);}
  }
 }return autoMode;
}

void renderClock(IkeaMatrix::Frame &f,const tm &now,uint32_t ms,bool secondsVisible,bool weekdayVisible=false) {
  int hour=config.hour12?(now.tm_hour%12?now.tm_hour%12:12):now.tm_hour;
  int digits[4]={hour/10,hour%10,now.tm_min/10,now.tm_min%10};
  const int positions[4]={0,6,15,21};
  // Update normal time in place without vertical scrolling or blinking.
  for(int i=0;i<4;++i)if(i||digits[0])glyph(f,BIG_DIGITS[digits[i]],5,9,positions[i],0);
  // Stable colon; seconds align with the bottom of the large digits.
  for(int y: {2,3,6,7}){f.drawPixel(12,y);f.drawPixel(13,y);}
  // Weekday sits at the far right (x35-41); seconds move left to x27-33 to make room.
  // The row is exactly full: 26 (time) + 1 + 7 (seconds) + 1 + 7 (weekday) = 42.
  if(weekdayVisible)glyph(f,CJK_WEEKDAY[now.tm_wday%7],7,7,35,1);
  if(secondsVisible){
  const int sx=weekdayVisible?27:34;
  glyph(f,TINY_DIGITS[now.tm_sec/10],3,5,sx,4);
  glyph(f,TINY_DIGITS[now.tm_sec%10],3,5,sx+4,4);
  }

}

void renderDate(IkeaMatrix::Frame &f,const tm &now,uint32_t age) {
  char text[12];snprintf(text,sizeof(text),"%02d/%02d",now.tm_mon+1,now.tm_mday);tinyText(f,text,0,2);const char *days[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};English::text(f,days[now.tm_wday],25);
}

void runDiagnostic(uint32_t ms){
 if(!diagnostic.first&&diagnostic.policy==0)return; // No display GPIO calls in hold mode.
 IkeaMatrix::Frame f;
 if(diagnostic.pattern==0)hearts(f,0);
 else{
   tm now={};now.tm_hour=12;now.tm_min=34;now.tm_sec=56;
   if(diagnostic.pattern==2){time_t epoch=time(nullptr);localtime_r(&epoch,&now);}
   // Isolated, deterministic A/B states, independent of NTP and minute rollover.
   uint32_t phase=diagnostic.first?0:((ms-diagnostic.started)/1000)%2;
   if(diagnostic.pattern==3)now.tm_sec=56+phase;
   if(diagnostic.pattern==4)now.tm_min=34+phase;
   renderClock(f,now,ms,diagnostic.pattern>=3||diagnostic.seconds!=0);
   if(diagnostic.pattern==5&&phase)f.drawPixel(41,0); // Empty top-right corner.

 }
 Display::brightness=diagnostic.brightness;
 uint32_t controlsBefore=Display::displayControls;
 Display::show(f,diagnostic.first||diagnostic.policy==1,diagnostic.flow==1&&!diagnostic.first);
 diagnostic.hash=2166136261UL;
 for(auto &chip:f.ram)for(auto value:chip){diagnostic.hash^=value;diagnostic.hash*=16777619UL;}
 if(diagnostic.first){diagnostic.first=false;diagnostic.started=ms;diagnostic.baseWrites=Display::frameWrites;diagnostic.baseBus=Display::busTransactions;diagnostic.baseControls=Display::displayControls;diagnostic.initialControls=Display::displayControls-controlsBefore;}
}
#include "OfflineControls.h"
#include "ShowControl.h"
Preferences gamePrefs;
void saveGameRecord(int kind,int value){const char *names[]={"","dino-dist","pong","bricks"};gamePrefs.putUInt(names[kind],value);}
void endGame(){MiniGames::returning.start(MiniGames::lastFrame,millis());if(MiniGames::game.active()){MiniGames::game.finish(millis());MiniGames::game.stop();}HardwareTest::stop();forcedMode=Offline::clockOnly?0:-1;playUntil=0;resetAuto(millis());activeMode=-99;transitioning=false;}
void startGame(int kind){
 if(Offline::ringing||Offline::snoozing)return;
 cancelSpecial();Marquee::stop();if(diagnostic.enabled)endDiagnostic();playUntil=0;
 Offline::menuOpen=false;Offline::edit=0;Offline::peeking=false;Offline::brightnessShown=-1;Offline::soundNotice=false;Offline::message[0]=0;Offline::ledTest=-1;
 if(Offline::sleeping)Offline::setSleeping(false);
 forcedMode=Offline::clockOnly?0:-1;activeMode=-99;transitioning=false;
 MiniGames::returning.active=false;MiniGames::game.start(static_cast<MiniGames::Kind>(kind),millis());MiniGames::lastFrame.clear();MiniGames::game.draw(MiniGames::lastFrame,millis());
}
bool offlineDateUnknown(){return Offline::dateUnknown;}
void publishStatus(uint32_t ms);
String buildStatusJson() {
  time_t epoch=time(nullptr);tm local={};localtime_r(&epoch,&local);char stamp[32];
  strftime(stamp,sizeof(stamp),"%Y-%m-%d %H:%M:%S",&local);
  String s="{\"firmware\":\"robot-v5.36-ui-stable\",\"time\":\"";
  s+=stamp;s+="\",\"utc_offset_minutes\":";s+=config.utcOffset;s+=",\"synced\":";s+=timeReady?"true":"false";
  s+=",\"ntp_synced\":";s+=NetworkClock::hasNtp.load()?"true":"false";
  s+=",\"ip\":\"";s+=WiFi.localIP().toString();s+="\",\"brightness\":";s+=Display::brightness;
  char displayStamp[40];strftime(displayStamp,sizeof(displayStamp),Offline::dateUnknown?(config.hour12?"%I:%M:%S %p":"%H:%M:%S"):(config.hour12?"%Y-%m-%d %I:%M:%S %p":"%Y-%m-%d %H:%M:%S"),&local);
  for(int i=0;displayStamp[i];i++)if(displayStamp[i]=='0'&&i+2<int(strlen(displayStamp))&&displayStamp[i+2]==':'&&(i==0||displayStamp[i-1]==' '))displayStamp[i]=' ';
  s+=",\"display_time\":\"";s+=displayStamp;s+="\"";
  s+=",\"mode\":";s+=forcedMode;s+=",\"scene\":";s+=activeMode;
  s+=",\"rotation\":";s+=config.rotate?180:0;s+=",\"writes\":";s+=Display::frameWrites;
  s+=",\"connected\":";s+=NetworkClock::connected?"true":"false";
  s+=",\"ap\":";s+=NetworkClock::apActive?"true":"false";
  s+=",\"ntp_count\":";s+=NetworkClock::ntpCount.load();
  s+=",\"frames\":";s+=frameCount;
  s+=",\"configured_fps\":";s+=config.fps;
  s+=",\"max_frame_gap_ms\":";s+=maxFrameGap;
  s+=",\"last_write_us\":";s+=Display::lastWriteUs;
  s+=",\"max_write_us\":";s+=Display::maxWriteUs;
  s+=",\"scene_age_ms\":";s+=millis()-sceneStart;
  s+=",\"hold_ms\":";s+=autoHold;
  s+=",\"transition\":";s+=transitioning?"true":"false";
  s+=",\"test\":{\"enabled\":";s+=diagnostic.enabled?"true":"false";
  s+=",\"pattern\":";s+=diagnostic.pattern;s+=",\"policy\":";s+=diagnostic.policy;
  s+=",\"hz\":";s+=diagnostic.hz;s+=",\"brightness\":";s+=diagnostic.brightness;
  s+=",\"seconds\":";s+=diagnostic.seconds;
  s+=",\"flow\":";s+=diagnostic.flow;
  s+=",\"initial_controls\":";s+=diagnostic.initialControls;
  s+=",\"display_controls\":";s+=diagnostic.enabled?Display::displayControls-diagnostic.baseControls:0;
  s+=",\"elapsed_ms\":";s+=diagnostic.enabled?millis()-diagnostic.started:0;
  s+=",\"writes\":";s+=diagnostic.enabled?Display::frameWrites-diagnostic.baseWrites:0;
  s+=",\"transactions\":";s+=diagnostic.enabled?Display::busTransactions-diagnostic.baseBus:0;
  s+=",\"frame_hash\":";s+=diagnostic.hash;s+="}";
  s+=",\"hardware\":{\"d1_mv\":";s+=HardwareTest::mv[0];s+=",\"d2_mv\":";s+=HardwareTest::mv[1];
  s+=",\"d1_raw\":";s+=HardwareTest::raw[0];s+=",\"d2_raw\":";s+=HardwareTest::raw[1];
  s+=",\"buzzer_ready\":";s+=HardwareTest::attached?"true":"false";s+=",\"buzzer_active\":";s+=HardwareTest::step>=0?"true":"false";s+="}";
  s+=",\"uptime_ms\":";s+=millis();s+="}";JsonDocument doc;deserializeJson(doc,s);Offline::json(doc);auto g=doc["game"].to<JsonObject>();g["active"]=MiniGames::game.active();g["returning"]=MiniGames::returning.active;g["kind"]=int(MiniGames::game.kind);g["phase"]=int(MiniGames::game.phase);g["score"]=MiniGames::game.score;g["step_ms"]=MiniGames::game.dinoInterval();g["ball_x"]=MiniGames::game.x;g["ball_y"]=MiniGames::game.y;g["paddle"]=MiniGames::game.paddle;g["left"]=MiniGames::game.left;g["right"]=MiniGames::game.right;g["lives"]=MiniGames::game.lives;g["high_dino"]=MiniGames::game.best[1];g["high_rally"]=MiniGames::game.best[2];g["high_bricks"]=MiniGames::game.best[3];Marquee::json(doc);doc["scene_name"]=PetArt::name(activeMode);doc["pet_scene_count"]=PetArt::COUNT;doc["pet_message"]=petStatusLine;doc["weather_line"]=weatherLine;doc["play_active"]=playUntil!=0;doc["hourly_active"]=hourlyUntil!=0;doc["hourly_style"]=hourlyUntil?forcedMode-40:-1;doc["hourly_remaining_ms"]=hourlyUntil?max(0L,long(hourlyUntil-millis())):0;doc["info_stage"]=infoStage;doc["info_remaining_ms"]=infoUntil?max(0L,long(infoUntil-millis())):0;doc["custom_slot"]=activeMode>=50&&activeMode<54?activeMode-50:-1;doc["hidden_video_active"]=forcedMode==60;doc["hidden_video_frame"]=forcedMode==60?HiddenVideo::frameAt(uint32_t(millis()-sceneStart)):0;doc["hidden_video_frames"]=HiddenVideoData::COUNT;doc["hidden_video_duration_ms"]=HiddenVideo::DURATION_MS;doc["boot_count"]=HardwareTest::bootCount;doc["dial_count"]=HardwareTest::dialCount;doc["modem_playing"]=isModemSoundPlaying();doc["modem_duration_ms"]=ModemSound::TOTAL_MS;doc["feedback_count"]=HardwareTest::feedbackCount;doc["feedback_cue"]=HardwareTest::cue;doc["buzzer_kind"]=HardwareTest::kind;doc["buzzer_profile"]=HardwareTest::profile;doc["buzzer_frequency"]=HardwareTest::frequency;doc["base_brightness"]=config.brightness;doc["night_brightness"]=config.nightBrightness;
  IkeaMatrix::Frame live;memcpy(live.ram,Display::previousRam,sizeof(live.ram));String columns;columns.reserve(168);for(int x=0;x<42;x++){uint16_t bits=0;for(int y=0;y<9;y++)if(live.getPixel(x,y))bits|=1<<y;char h[5];snprintf(h,5,"%04x",bits);columns+=h;}doc["display_columns"]=columns;s="";serializeJson(doc,s);return s;
}

void status() {
  Serial.println(buildStatusJson());
  time_t epoch=time(nullptr);tm local={};localtime_r(&epoch,&local);char stamp[40];
  strftime(stamp,sizeof(stamp),"%Y-%m-%d %H:%M:%S",&local);
  Serial.printf("CLOCK synced=%d time=%s brightness=%u mode=%d rotation=180 writes=%lu\n",timeReady,stamp,Display::brightness,forcedMode,static_cast<unsigned long>(Display::frameWrites));
}

void handleCommand(String command) {
  if(command.startsWith("TEST")||command=="AUTO"||command=="CLOCK")Marquee::stop();
  command.trim();
  if(command.startsWith("DRAW ")){int slot=command.substring(5).toInt();if(slot<0||slot>=4||Offline::ringing||Offline::edit||Offline::menuOpen||Offline::sleeping)return;cancelSpecial();Marquee::stop();if(diagnostic.enabled)endDiagnostic();if(!playUntil)playRestore=forcedMode;forcedMode=50+slot;playUntil=millis()+max(uint32_t(6000),CustomArt::duration(slot));return;}
  if(command.startsWith("CUE ")){if(!Offline::ringing)HardwareTest::feedback(command.substring(4).toInt());return;}
  if(command.startsWith("PHRASE ")){startPhrase(command.substring(7).toInt());return;}
  if(command.startsWith("HOURLY ")){int v=command.substring(7).toInt();startHourly(v<0?-1:PetArt::COUNT+v);return;}
  if(command.startsWith("SOUND ")){if(!Offline::ringing)HardwareTest::start(command.substring(6).toInt());return;}
  if(command=="AUTO"||command=="CLOCK"||command=="DATE"||command=="WEATHER"||command=="STATUS_TEXT"||command.startsWith("PLAY ")||command.startsWith("TEST"))cancelSpecial();

  if(command.startsWith("PLAY ")){int id=command.substring(5).toInt();if(id< -1||id>=PetArt::COUNT)return;if(id<0)id=esp_random()%PetArt::COUNT;Marquee::stop();if(diagnostic.enabled)endDiagnostic();if(!playUntil)playRestore=forcedMode;forcedMode=PetArt::scenes[id].mode;playUntil=millis()+7000;return;}
  if(command=="STATUS_TEXT"){uint32_t duration=preparePetStatus();if(!duration)return;Marquee::stop();if(!playUntil)playRestore=forcedMode==14?-1:forcedMode;playUntil=millis()+duration+TRANSITION_MS;forcedMode=14;activeMode=-99;return;}
  for(const auto &scene:PetArt::scenes)if(command==scene.name){cancelSpecial();playUntil=0;Marquee::stop();forcedMode=scene.mode;resetAuto(millis());return;}
  if(command=="AUTO"||command=="CLOCK"||command=="DATE"||command=="WEATHER")playUntil=0;

  if(command.startsWith("ALSET ")){int i,h,m,on;char extra;if(sscanf(command.c_str(),"ALSET %d %d %d %d %c",&i,&h,&m,&on,&extra)==4&&on>=0&&on<=1){Offline::setAlarm(i,h,m,on);HardwareTest::feedback(Offline::saveOK?2:3);}return;}
  if(command.startsWith("ALTEST ")){int i=command.substring(7).toInt();if(i>=0&&i<2)Offline::sound(millis(),1<<i);return;}
  if(command=="ALSTOP"){Offline::cancelRing();Offline::toast("AL STOP");return;}
  if(command=="ALSNOOZE"){Offline::snooze();return;}
  if(command.startsWith("ALLED ")){int i=command.substring(6).toInt();if(i>=0&&i<3&&!Offline::ringing){Marquee::stop();Offline::ledTest=i;Offline::ledAt=millis();}return;}
  if(command.startsWith("BUTTONL ")){if(command.length()==9&&command[8]>='1'&&command[8]<='8')Offline::press(command[8]-'0',true);return;}
  if(command.startsWith("BUTTON ")){if(command.length()==8&&command[7]>='1'&&command[7]<='8')Offline::press(command[7]-'0');return;}
  if(command=="BUZZER"){HardwareTest::start();return;}
  if(command=="BUZZER STOP"){HardwareTest::stop();return;}
  if(command=="TEST STOP"){endDiagnostic();forcedMode=-1;resetAuto(millis());return;}
  if(command.startsWith("TEST ")){
    int p,w,h,b,sec,flow;char extra;
    if(sscanf(command.c_str(),"TEST %d %d %d %d %d %d %c",&p,&w,&h,&b,&sec,&flow,&extra)!=6||p<0||p>5||w<0||w>2||h<1||h>25||b<0||b>7||sec<0||sec>1||flow<0||flow>1)return;
    diagnostic.pattern=p;diagnostic.policy=w;diagnostic.hz=h;diagnostic.brightness=b;diagnostic.seconds=sec;diagnostic.flow=flow;
    diagnostic.enabled=true;diagnostic.first=true;diagnostic.started=millis();transitioning=false;return;
  }
  if(command.startsWith("T ")){if(NetworkClock::connected)return;
    const char *start=command.c_str()+2;char *end=nullptr;long long epoch=strtoll(start,&end,10);
    if(end==start||*end!='\0'||epoch<1704067200LL||epoch>4102444800LL){Serial.println("ERR invalid epoch");return;}
    timeval tv={static_cast<time_t>(epoch),0};settimeofday(&tv,nullptr);
    timeReady=true;Offline::dateUnknown=false;Offline::previousEpoch=0;resetAuto(millis());status();
  }else if(command.startsWith("B ")){
    if(command.length()!=3||command[2]<'1'||command[2]>'4'){Serial.println("ERR brightness 1..4");return;}
    config.brightness=ClockRules::brightnessRaw(command[2]-'0');Display::brightness=config.brightness;status();
  }else if(command=="AUTO"){if(diagnostic.enabled)endDiagnostic();if(Offline::clockOnly){Offline::clockOnly=false;Offline::save();}forcedMode=-1;resetAuto(millis());}
  else if(command=="CLOCK"){if(!Offline::clockOnly){Offline::clockOnly=true;Offline::save();}forcedMode=0;}
  else if(command=="DATE"){openInfo(1);}
  else if(command=="WEATHER"){prepareWeather();openInfo(12);}
  else if(command=="AP")NetworkClock::requestAP=true;
  else if(command=="WIFI_DEFAULT")NetworkClock::restoreWiFi=true;
  else if(command=="REBOOT")ESP.restart();
  else if(command=="ACCESS")Serial.printf("admin=%s ap=%s\n",Settings::adminPassword.c_str(),Settings::apPassword.c_str());
  else if(command=="SETTINGS"){}
  else if(command=="STATUS")status();
  else Serial.println("Commands: T <unix>, B <0..7>, AUTO, CLOCK, DATE, EYES, SCAN, WAVE, HEART, BARS, STATUS");
}

void startHiddenVideo(){
 if(Offline::ringing||Offline::snoozing)return;
 cancelSpecial();Marquee::stop();if(diagnostic.enabled)endDiagnostic();
 Offline::menuOpen=false;Offline::edit=0;Offline::peeking=false;Offline::brightnessShown=-1;Offline::soundNotice=false;Offline::message[0]=0;
 if(Offline::sleeping)Offline::setSleeping(false);
 playRestore=Offline::clockOnly?0:-1;forcedMode=60;playUntil=millis()+HiddenVideo::DURATION_MS;
 activeMode=-99;transitioning=false;
}
uint32_t preparePetStatus(){
 time_t epoch=time(nullptr);tm n={};localtime_r(&epoch,&n);int id=PhraseStore::choose(0,PhraseStore::MESSAGES,n.tm_hour*60+n.tm_min);if(id<0)return 0;
 currentPhrase=PhraseStore::get(id);strlcpy(petStatusLine,currentPhrase.text,sizeof(petStatusLine));if(currentPhrase.sound)HardwareTest::start(currentPhrase.profile);return PhraseStore::duration(currentPhrase,PetSettings::get().textStep);
}
void startPhrase(int id){
 if(id<0||id>=PhraseStore::COUNT||Offline::ringing||Offline::configuring()||Offline::resetGesture.active)return;auto e=PhraseStore::get(id);if(!e.width)return;
 cancelSpecial();Marquee::stop();if(playUntil)forcedMode=playRestore;if(diagnostic.enabled)endDiagnostic();if(MiniGames::game.active())endGame();
 currentPhrase=e;strlcpy(petStatusLine,e.text,sizeof(petStatusLine));playRestore=Offline::clockOnly?0:-1;playUntil=millis()+PhraseStore::duration(e,PetSettings::get().textStep)+TRANSITION_MS;forcedMode=14;activeMode=-99;transitioning=false;if(e.sound)HardwareTest::start(e.profile);
}
void pollPhrases(uint32_t ms){
 static time_t previous=0;static long lastDay[PhraseStore::MESSAGES]={};static uint16_t pending=0;
 if(!timeReady){previous=0;return;}time_t epoch=time(nullptr);bool crossing=ClockRules::minuteCrossed(previous,epoch);previous=epoch;
 auto p=PetSettings::get();if(!p.statusEnabled){pending=0;return;}tm n={};localtime_r(&epoch,&n);long day=(n.tm_year+1900)*366L+n.tm_yday;
 if(crossing)for(int i=0;i<PhraseStore::MESSAGES;i++){auto e=PhraseStore::get(i);if(e.enabled&&e.width&&e.schedule==2&&e.minute==n.tm_hour*60+n.tm_min&&lastDay[i]!=day){lastDay[i]=day;pending|=1<<i;}}
 if(pending&&!Offline::priority(ms)&&!Offline::snoozing&&!Offline::sleeping&&!Offline::resetGesture.suppress()&&!MiniGames::game.active()&&!diagnostic.enabled&&!playUntil&&!hourlyUntil){for(int i=0;i<PhraseStore::MESSAGES;i++)if(pending&(1<<i)){pending&=~(1<<i);auto e=PhraseStore::get(i);if(e.enabled&&e.schedule==2)startPhrase(i);break;}}
}
uint32_t prepareWeather(){strlcpy(weatherLine,"ICON + TEMPERATURE",sizeof(weatherLine));return config.weatherDuration*1000;}
void weatherFrame(IkeaMatrix::Frame &f,uint32_t age){
 auto w=Weather::get();if(!Weather::usable()){English::centre(f,"NO DATA");return;}char label[24];snprintf(label,sizeof(label),"%.1f°C",w.temperature);WeatherArt::icon(f,w.code,w.isDay!=0,age);WeatherArt::value(f,label);
}
void startupFrame(IkeaMatrix::Frame &f,uint32_t age){
 bool text=config.startup==2||(config.startup==0&&(age/3500)%2);
 if(text)tinyText(f,NetworkClock::connected?"SYNC":"NO WIFI",NetworkClock::connected?13:7,2);
 else eyes(f,age);
}
void renderScene(IkeaMatrix::Frame &frame,int mode,uint32_t age,const tm &now,uint32_t ms){
  if(mode>=50&&mode<54){CustomArt::render(frame,mode-50,age);return;}
  if(mode>=2&&mode<40&&mode!=12&&mode!=14&&mode!=15)age=uint32_t(uint64_t(age)*config.speed/100);
  switch(mode){
    case 60:HiddenVideo::render(frame,age);break;
    case 0:renderClock(frame,now,ms,config.showSeconds,config.showWeekday&&timeReady);break;
    case 1:renderDate(frame,now,age);break;
    case 12:weatherFrame(frame,age);break;
    case 40:case 41:case 42:case 43:case 44:case 45:case 46:case 47:case 48:case 49:hourlyFrame(frame,mode-40,hourlyUntil?ms-hourlyStarted:age,hourlyUntil?hourlyLength:6000,hourlyUntil!=0);break;
    case 14:PhraseStore::draw(frame,currentPhrase,age>TRANSITION_MS?age-TRANSITION_MS:0,PetSettings::get().textStep);break;
    case 15:{const char *days[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};tinyText(frame,days[now.tm_wday],15,2);break;}
    default:if(PetArt::index(mode)>=0)PetArt::render(frame,mode,age);else startupFrame(frame,age);break;
  }
}
void publishStatus(uint32_t ms){
 if(ms-lastLog<200)return;
 lastLog=ms;String snapshot=buildStatusJson();
 xSemaphoreTake(statusMutex,portMAX_DELAY);statusSnapshot=snapshot;xSemaphoreGive(statusMutex);
}
void networkTask(void *){
  NetworkClock::begin();
  for(;;){NetworkClock::poll();vTaskDelay(pdMS_TO_TICKS(2));}
}
void setup() {
  Serial.begin(115200);FactoryReset::boot();input.reserve(64);
  setenv("TZ","CST-8",1);tzset();
  commandQueue=xQueueCreate(8,64);statusMutex=xSemaphoreCreateMutex();
  Settings::begin();PetSettings::begin();AudioSettings::begin();CustomArt::begin();PhraseStore::begin();config=Settings::get();settingsRevision=Settings::revision;
  IkeaMatrix::rotate180=config.rotate;TRANSITION_MS=config.transitionMs;
  Pins::begin();
  for(int i=0;i<3;i++){Display::CLOCK[i]=Pins::value[i];Display::DATA[i]=Pins::value[i+3];}
  HardwareTest::buzzer=Pins::value[6];HardwareTest::adcPins[0]=Pins::value[7];HardwareTest::adcPins[1]=Pins::value[8];
  Marquee::begin();HardwareTest::begin();Display::begin();Offline::begin();gamePrefs.begin("clock-games",false);MiniGames::game.best[1]=gamePrefs.getUInt("dino-dist",0);MiniGames::game.best[2]=gamePrefs.getUInt("pong",0);MiniGames::game.best[3]=gamePrefs.getUInt("bricks",0);MiniGames::game.sound=HardwareTest::feedback;MiniGames::game.record=saveGameRecord;Weather::begin();resetAuto(millis());HardwareTest::startBoot();
  // Network waits cannot suspend the display loop. Commands cross a queue.
  xTaskCreate(networkTask,"clock-network",8192,nullptr,1,nullptr);
}
void loop() {
  while(Serial.available()){
    char c=Serial.read();if(c=='\n'){handleCommand(input);input="";}
    else if(c!='\r'){if(input.length()<63)input+=c;else input="";}
  }
  char pending[64];
  while(xQueueReceive(commandQueue,pending,0)==pdTRUE)handleCommand(String(pending));
  if(NetworkClock::gotNtp.exchange(false)){
    if(!timeReady)resetAuto(millis());
    timeReady=true;Offline::dateUnknown=false;
  }
  if(settingsRevision!=Settings::revision){config=Settings::get();settingsRevision=Settings::revision;IkeaMatrix::rotate180=config.rotate;TRANSITION_MS=config.transitionMs;resetAuto(millis());}
  uint32_t ms=millis();
  if(NetworkClock::updating.load()){HardwareTest::stop();delay(1);return;}
  HardwareTest::poll(ms);Offline::poll(ms);ms=millis();
  if(Offline::resetGesture.active){if(ms-lastFrame>=40){lastFrame=ms;IkeaMatrix::Frame f;English::label(f,"RESET?");Display::brightness=config.brightness;Display::show(f);}publishStatus(ms);delay(1);return;}
  pollPhrases(ms);
  if(MiniGames::game.active()){
    MiniGames::game.update(ms);
    if(!MiniGames::game.active())endGame();
    else{if(ms-lastFrame>=40){lastFrame=ms;IkeaMatrix::Frame f;MiniGames::game.draw(f,ms);MiniGames::lastFrame=f;Offline::indicators(f);Display::brightness=Offline::nightNow(config)?config.nightBrightness:config.brightness;Display::show(f);++frameCount;}publishStatus(ms);delay(1);return;}
  }
  if(MiniGames::returning.active){
    if(Offline::priority(ms)){MiniGames::returning.active=false;}
    else{if(ms-lastFrame>=40){lastFrame=ms;IkeaMatrix::Frame clock,f;time_t epoch=time(nullptr);tm n={};localtime_r(&epoch,&n);renderClock(clock,n,ms,config.showSeconds,config.showWeekday&&timeReady);MiniGames::returning.draw(f,clock,ms);Offline::indicators(f);if(timeReady&&config.showAmPm)f.setIndicator(static_cast<IkeaMatrix::Indicator>(n.tm_hour<12?config.amIndicator:config.pmIndicator));Display::brightness=Offline::nightNow(config)?config.nightBrightness:config.brightness;Display::show(f);activeMode=0;sceneStart=ms;transitioning=false;++frameCount;}publishStatus(ms);delay(1);return;}
  }
  if(!Offline::configuring())pollShows(ms);
  if(playUntil&&int32_t(ms-playUntil)>=0){playUntil=0;forcedMode=playRestore;resetAuto(ms);}
  if(Offline::priority(ms)){
    if(Offline::configuring()||Offline::ringing)Marquee::stop();
    if(ms-lastFrame>=40){lastFrame=ms;IkeaMatrix::Frame f;Offline::draw(f,ms);Offline::indicators(f);Display::brightness=Offline::sleeping?0:(Offline::nightNow(config)?config.nightBrightness:config.brightness);Display::show(f);activeMode=-99;transitioning=false;}publishStatus(ms);delay(1);return;
  }
  {IkeaMatrix::Frame f;bool changed=false;
    if(Offline::configuring()||Offline::ringing)Marquee::stop();
    if(Marquee::draw(f,ms,changed)){
      diagnostic.enabled=false;activeMode=-99;transitioning=false;
      time_t epoch=time(nullptr);tm now={};localtime_r(&epoch,&now);
      bool night=config.nightEnabled&&(config.nightStart<config.nightEnd?(now.tm_hour>=config.nightStart&&now.tm_hour<config.nightEnd):(config.nightStart>config.nightEnd&&(now.tm_hour>=config.nightStart||now.tm_hour<config.nightEnd)));
      Display::brightness=Offline::sleeping?0:(timeReady&&night?config.nightBrightness:config.brightness);
      if(changed){Offline::indicators(f);Display::show(f);++frameCount;}publishStatus(ms);delay(1);return;
    }
  }
  if(diagnostic.enabled){
    if(diagnostic.first||ms-lastFrame>=uint32_t((1000+diagnostic.hz/2)/diagnostic.hz)){lastFrame=ms;++frameCount;runDiagnostic(ms);}
    publishStatus(ms);delay(1);return;
  }
  int fps=forcedMode==60?int(HiddenVideoData::FPS):config.fps?config.fps:(transitioning||activeMode==3||activeMode==4||activeMode==6?15:10);
  uint32_t frameInterval=(1000+fps/2)/fps;
  if(ms-lastFrame<frameInterval){delay(1);return;}
  if(lastFrame)maxFrameGap=max(maxFrameGap,ms-lastFrame);
  lastFrame=ms;++frameCount;
  int mode=Offline::sleeping?0:(forcedMode<0?automaticMode(ms):forcedMode);
  if(Offline::dateUnknown&&(mode==1||mode==12||mode==15))mode=0;
  if(!timeReady&&(mode==0||mode==1))mode=11;
  if(mode!=activeMode){
    outgoingMode=activeMode;outgoingStart=sceneStart;
    transitionKind=(mode==0&&activeMode>=40&&activeMode<=49)?0:mode==0?config.transitionClock:config.transitionArt;
    if(transitionKind==5)transitionKind=1+esp_random()%4;
    transitioning=activeMode!=-99&&transitionKind!=0;
    transitionStart=sceneStart=ms;activeMode=mode;
    if(mode==60){transitioning=false;playUntil=ms+HiddenVideo::DURATION_MS;}
  }
  IkeaMatrix::Frame next,frame;next.clear();frame.clear();
  time_t epoch=time(nullptr);tm now={};localtime_r(&epoch,&now);
  bool night=config.nightEnabled&&(config.nightStart<config.nightEnd?(now.tm_hour>=config.nightStart&&now.tm_hour<config.nightEnd):(config.nightStart>config.nightEnd&&(now.tm_hour>=config.nightStart||now.tm_hour<config.nightEnd)));
  Display::brightness=Offline::sleeping?0:(timeReady&&night?config.nightBrightness:config.brightness);
  renderScene(next,mode,ms-sceneStart,now,ms);
  if(transitioning&&ms-transitionStart<TRANSITION_MS){
    IkeaMatrix::Frame outgoing;
    renderScene(outgoing,outgoingMode,ms-outgoingStart,now,ms);
    float t=float(ms-transitionStart)/TRANSITION_MS;
    float eased=t*t*(3-2*t);
    if(transitionKind==1||transitionKind==2){
      // Clock enters from the left and travels right; outgoing animation stays live.
      int shift=int(42*eased+0.5f);
      for(int y=0;y<9;++y)for(int x=0;x<42;++x)
        {bool on=transitionKind==1?(x<shift?next.getPixel(x+42-shift,y):outgoing.getPixel(x-shift,y)):(x+shift<42?outgoing.getPixel(x+shift,y):next.getPixel(x+shift-42,y));if(on)frame.drawPixel(x,y);}
    }else{
      // Incoming face opens top-to-bottom, compressing old content toward the bottom.
      int rows=int(9*eased+0.5f),remaining=9-rows;
      for(int y=0;y<9;++y)for(int x=0;x<42;++x){
        int yy=transitionKind==4?8-y:y;
        int source=yy<rows?yy*9/rows:(yy-rows)*9/remaining;
        if(transitionKind==4)source=8-source;
        bool on=yy<rows?next.getPixel(x,source):outgoing.getPixel(x,source);
        if(on)frame.drawPixel(x,y);
      }
    }
  }else{transitioning=false;frame=next;}
  // Indicators are physical side LEDs; do not rotate or blend them as pixels.
  if(timeReady&&(mode==0||(mode>=40&&mode<=49))&&config.showAmPm){
    frame.setIndicator(static_cast<IkeaMatrix::Indicator>(now.tm_hour<12?config.amIndicator:config.pmIndicator));
  }
  Offline::indicators(frame);
  Display::show(frame);
  publishStatus(ms);
  // No periodic USB writes: an attached host that stops reading must not stall rendering.
}
