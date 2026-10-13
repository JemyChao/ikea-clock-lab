#pragma once
#include "ButtonDecoder.h"
#include "UiTiming.h"
// All alarm/edit state and persistence are owned by the display task.
namespace Offline {
Preferences prefs;
ClockRules::ResetGesture resetGesture;PhraseStore::Entry alarmText[2];
struct Alarm {int hour=7,minute=0;bool enabled=false;long lastDay=-1;uint32_t ringAt=0,snoozeAt=0;};
Alarm alarms[2];
bool menuOpen=false;int menuIndex=0,menuScreen=0,brightnessShown=-1;uint32_t brightnessAt=0;
const char *menuLabels[]={"TIME","DATE","1","2","","","","WIFI","IP","AP","OTA","EXIT"};
IkeaMatrix::Frame menuFrom;uint32_t menuSlideAt=0;int menuDirection=0;
void drawMenuContent(IkeaMatrix::Frame &f,uint32_t ms);
constexpr bool menuVisible(int i,bool online){return i>=0&&i<12&&i!=4&&i!=5&&i!=6&&(!online||i>1);}
static_assert(!menuVisible(0,true)&&menuVisible(0,false)&&!menuVisible(4,false)&&!menuVisible(5,true));
void moveMenu(int d){menuFrom.clear();drawMenuContent(menuFrom,millis());menuScreen=0;do{menuIndex=(menuIndex+d+12)%12;}while(!menuVisible(menuIndex,NetworkClock::connected));menuDirection=d;menuSlideAt=millis();}
int selected=0,edit=0,editHour=0,editMinute=0,editYear=2026,editMonth=1,editDay=1,manualPage=0;
bool editEnabled=false,edit12=true,clockOnly=false,sleeping=false,ringing=false,snoozing=false,dateUnknown=false,decoderOK=false,saveOK=true,peeking=false;
uint8_t ringMask=0,snoozeMask=0;constexpr uint32_t SNOOZE_MS=9*60*1000;
constexpr bool snoozeDue(uint32_t now,uint32_t started){return uint32_t(now-started)>=SNOOZE_MS;}
static_assert(!snoozeDue(539999,0)&&snoozeDue(540000,0)&&snoozeDue(539900,0xffffff9cU));
uint32_t lastSample=0,lastAction=0,messageAt=0,toneAt=0,events=0,peekAt=0,ledAt=0;
uint32_t soundNoticeAt=0;bool soundNotice=false,lastSound=true;
int ledTest=-1;time_t previousEpoch=0;
char message[12]={};int lastKey=0;bool lastLong=false;ButtonInput::Debouncer keys[2];
const char *keyNames[]={"none","plus","minus","set","alarm","snooze","brightness","cycle","bell"};
void toast(const char *text){strlcpy(message,text,sizeof(message));messageAt=millis();}
uint32_t packed(const Alarm &a){return a.hour|(a.minute<<5)|(uint32_t(a.enabled)<<11);}
void unpack(Alarm &a,uint32_t p,int fallback){a.hour=p&31;a.minute=(p>>5)&63;a.enabled=(p>>11)&1;if(a.hour>23||a.minute>59){a.hour=fallback;a.minute=0;a.enabled=false;}}
bool save(){saveOK=prefs.putULong64("alarms-v2",uint64_t(packed(alarms[0])|(uint32_t(clockOnly)<<12))|(uint64_t(packed(alarms[1]))<<16))==8;if(!saveOK)toast("SAVE ERR");return saveOK;}
void begin(){decoderOK=ButtonInput::selfTest();prefs.begin("clock-buttons",false);uint64_t p=prefs.isKey("alarms-v2")?prefs.getULong64("alarms-v2"):uint64_t(prefs.getUInt("state",7))|(uint64_t(8)<<16);unpack(alarms[0],uint32_t(p),7);unpack(alarms[1],uint32_t(p>>16),8);clockOnly=(p>>12)&1;if(clockOnly)forcedMode=0;sleeping=prefs.getBool("sleeping",false);HardwareTest::quiet=sleeping;}
void setSleeping(bool value){sleeping=value;HardwareTest::quiet=value;if(value)HardwareTest::stop();prefs.putBool("sleeping",value);}
int nextAlarm(){time_t epoch=time(nullptr);tm n={};localtime_r(&epoch,&n);int best=-1,delay=86401;for(int i=0;i<2;i++)if(alarms[i].enabled){int seconds=alarms[i].hour*3600+alarms[i].minute*60-(n.tm_hour*3600+n.tm_min*60+n.tm_sec);if(seconds<=0)seconds+=86400;if(seconds<delay){delay=seconds;best=i;}}return best;}
void flags(){ringing=ringMask!=0;snoozing=snoozeMask!=0;}
void cancelRing(uint8_t mask=3){ringMask&=~mask;snoozeMask&=~mask;flags();if(!ringing)HardwareTest::stop();}
void sound(uint32_t ms,uint8_t mask){if(MiniGames::game.active())endGame();cancelSpecial();if(playUntil){forcedMode=playRestore;playUntil=0;}Marquee::stop();if(diagnostic.enabled)endDiagnostic();edit=0;menuOpen=false;brightnessShown=-1;soundNotice=false;peeking=false;ledTest=-1;message[0]=0;ringMask|=mask;snoozeMask&=~mask;for(int i=0;i<2;i++)if(mask&(1<<i))alarms[i].ringAt=ms;for(int i=0;i<2;i++)if(mask&(1<<i)){int id=PhraseStore::choose(16+i*4,4,0);alarmText[i]=id>=0?PhraseStore::get(id):PhraseStore::Entry();}setSleeping(false);toneAt=ms;flags();HardwareTest::start((mask&1)?PetSettings::get().alarmSound1:PetSettings::get().alarmSound2);}
void snooze(){if(!ringMask)return;uint32_t ms=millis();for(int i=0;i<2;i++)if(ringMask&(1<<i))alarms[i].snoozeAt=ms;snoozeMask|=ringMask;ringMask=0;flags();HardwareTest::stop();toast("ZZ 9 MIN");}
bool nightNow(const Settings::Config &c){time_t e=time(nullptr);tm n={};localtime_r(&e,&n);return timeReady&&c.nightEnabled&&(c.nightStart<c.nightEnd?(n.tm_hour>=c.nightStart&&n.tm_hour<c.nightEnd):(c.nightStart>c.nightEnd&&(n.tm_hour>=c.nightStart||n.tm_hour<c.nightEnd)));}
void brightness(int delta,bool cycle=false){auto c=Settings::get();int &b=nightNow(c)?c.nightBrightness:c.brightness;int level=ClockRules::brightnessLevel(b);int next=ClockRules::brightnessRaw(cycle?level%4+1:constrain(level+delta,1,4));if(next!=b){b=next;if(!Settings::save(c)){toast("SAVE ERR");return;}config=c;settingsRevision=Settings::revision;}if(sleeping)setSleeping(false);brightnessShown=b;brightnessAt=millis();message[0]=0;soundNotice=false;}
int daysInMonth(int y,int m){static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};return days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0));}
void startEdit(bool alarm,bool full=false){if(!alarm&&NetworkClock::connected){toast("WIFI ON");return;}menuOpen=false;brightnessShown=-1;soundNotice=false;edit=alarm?3:(full?5:1);peeking=false;if(alarm){editHour=alarms[selected].hour;editMinute=alarms[selected].minute;editEnabled=alarms[selected].enabled;}else{time_t e=time(nullptr);tm n={};localtime_r(&e,&n);editHour=timeReady?n.tm_hour:12;editMinute=timeReady?n.tm_min:0;editYear=timeReady?n.tm_year+1900:2026;editMonth=timeReady?n.tm_mon+1:1;editDay=timeReady?n.tm_mday:1;edit12=config.hour12;}lastAction=millis();message[0]=0;}
bool fullTimeEdit=false;
void commitTime(){if(NetworkClock::connected){edit=0;toast("WIFI ON");return;}time_t e=time(nullptr);tm n={};if(timeReady)localtime_r(&e,&n);else{n.tm_year=126;n.tm_mon=0;n.tm_mday=1;dateUnknown=true;}if(fullTimeEdit){n.tm_year=editYear-1900;n.tm_mon=editMonth-1;n.tm_mday=min(editDay,daysInMonth(editYear,editMonth));dateUnknown=false;auto c=Settings::get();c.hour12=edit12;Settings::save(c);config=c;settingsRevision=Settings::revision;}
 n.tm_hour=editHour;n.tm_min=editMinute;n.tm_sec=0;n.tm_isdst=-1;timeval tv={mktime(&n),0};settimeofday(&tv,nullptr);timeReady=true;previousEpoch=0;resetAuto(millis());toast("TIME OK");}
void setAlarm(int i,int h,int m,bool enabled){if(i<0||i>1||h<0||h>23||m<0||m>59)return;alarms[i].hour=h;alarms[i].minute=m;alarms[i].enabled=enabled;if(!enabled)cancelRing(1<<i);save();}
void closeMenu(){menuOpen=false;menuScreen=0;edit=0;peeking=false;message[0]=0;brightnessShown=-1;forcedMode=clockOnly?0:-1;resetAuto(millis());toast("EXIT");}
void confirmMenu(){
 if(menuScreen){menuScreen=0;brightnessShown=-1;return;}
 if(menuIndex==0){fullTimeEdit=false;startEdit(false);}
 else if(menuIndex==1){fullTimeEdit=true;startEdit(false,true);edit=6;}
 else if(menuIndex==2||menuIndex==3){selected=menuIndex-2;menuOpen=false;peeking=true;peekAt=millis();message[0]=0;}
 else if(menuIndex==7||menuIndex==8){menuScreen=2;}
 else if(menuIndex==9){moveMenu(1);}
 else if(menuIndex==10){moveMenu(1);}
 else closeMenu();
}
struct KeyFeedback {int cue=0;~KeyFeedback(){HardwareTest::feedback(cue);}};
void press(int key,bool held=false){
 if(key<1||key>8)return;
 if(MiniGames::game.active()){lastKey=key;lastLong=held;++events;lastAction=millis();if(key<=4)endGame();else MiniGames::game.input(key,millis());return;}
 if(held&&(key==ButtonInput::BELL||key==ButtonInput::CYCLE||key==ButtonInput::BRIGHTNESS)&&!ringing&&!snoozing){lastKey=key;lastLong=true;++events;lastAction=millis();startGame(key==ButtonInput::BELL?1:key==ButtonInput::CYCLE?2:3);return;}
 KeyFeedback feedback;bool wasVideo=forcedMode==60;
 cancelSpecial();if(playUntil){forcedMode=playRestore;playUntil=0;}Marquee::stop();
 lastKey=key;lastLong=held;++events;lastAction=millis();ledTest=-1;
 if(wasVideo&&!(held&&key==ButtonInput::SNOOZE)){forcedMode=clockOnly?0:-1;resetAuto(millis());return;}
 if(diagnostic.enabled){endDiagnostic();forcedMode=clockOnly?0:-1;resetAuto(millis());}
 if(key==ButtonInput::BELL){menuOpen=false;peeking=false;brightnessShown=-1;message[0]=0;if(sleeping){setSleeping(false);if(AudioSettings::get().enabled){soundNotice=true;soundNoticeAt=millis();lastSound=true;return;}}if(!AudioSettings::toggle()){toast("SAVE ERR");feedback.cue=3;}HardwareTest::stop();return;}
 if(!ringing)HardwareTest::stop();
 if(ringing||snoozing){if(key==ButtonInput::SNOOZE&&!held)snooze();else{cancelRing();toast("AL STOP");feedback.cue=3;}return;}
 if(held&&key==ButtonInput::SET){if(peeking&&!edit){startEdit(true);feedback.cue=1;return;}if(menuOpen||edit){closeMenu();feedback.cue=3;}else{menuOpen=true;menuIndex=NetworkClock::connected?2:0;menuScreen=0;menuDirection=0;peeking=false;brightnessShown=-1;soundNotice=false;message[0]=0;feedback.cue=1;}return;}
 if(menuOpen){if(key==ButtonInput::SET){confirmMenu();feedback.cue=1;return;}if(key==ButtonInput::PLUS||key==ButtonInput::MINUS){int d=key==ButtonInput::PLUS?1:-1;if(menuIndex==9){NetworkClock::requestAPStop=d<0;NetworkClock::requestAP=d>0;}else if(menuIndex==10){auto c=Settings::get();c.ideOta=d>0;if(Settings::save(c)){config=c;settingsRevision=Settings::revision;}else toast("SAVE ERR");}else moveMenu(d);feedback.cue=4;return;}menuOpen=false;menuScreen=0;}
 if(held){
  if(key==ButtonInput::ALARM){startEdit(true);feedback.cue=1;return;}
  if(key==ButtonInput::CYCLE){clockOnly=!clockOnly;forcedMode=clockOnly?0:-1;resetAuto(millis());if(save())toast(clockOnly?"CLOCK":"AUTO");return;}
  if(key==ButtonInput::SNOOZE){startHiddenVideo();return;}
 }
 if(key==ButtonInput::PLUS||key==ButtonInput::MINUS){
  int d=key==ButtonInput::PLUS?1:-1;feedback.cue=4;
  if(edit==1||edit==3)editHour=(editHour+d+24)%24;
  else if(edit==2||edit==4)editMinute=(editMinute+d+60)%60;
  else if(edit==5)edit12=!edit12;
  else if(edit==6)editYear=2000+(editYear-2000+d+100)%100;
  else if(edit==7)editMonth=1+(editMonth-1+d+12)%12;
  else if(edit==8)editDay=1+(editDay-1+d+daysInMonth(editYear,editMonth))%daysInMonth(editYear,editMonth);
  else if(peeking){setAlarm(selected,alarms[selected].hour,alarms[selected].minute,d>0);toast(saveOK?(alarms[selected].enabled?"ON":"OFF"):"SAVE ERR");peekAt=millis();}
  return;
 }
 if((key==ButtonInput::ALARM||key==ButtonInput::SET)&&(edit==3||edit==4)){
  if(edit==3){edit=4;return;}
  setAlarm(selected,editHour,editMinute,editEnabled);edit=0;peeking=true;peekAt=millis();toast(saveOK?(editEnabled?"ON":"OFF"):"SAVE ERR");feedback.cue=saveOK?2:3;return;
 }
 if(key==ButtonInput::SET&&peeking){peeking=false;message[0]=0;forcedMode=clockOnly?0:-1;resetAuto(millis());feedback.cue=2;return;}
 if(key==ButtonInput::SET){
  if(edit==5){edit=1;return;}if(edit==1){edit=2;return;}
  if(edit==2){if(fullTimeEdit){edit=6;return;}commitTime();edit=0;feedback.cue=2;return;}
  if(edit==6){edit=7;return;}if(edit==7){editDay=min(editDay,daysInMonth(editYear,editMonth));edit=8;return;}
  if(edit==8){commitTime();edit=0;feedback.cue=2;return;}
  menuOpen=true;menuIndex=NetworkClock::connected?2:0;menuScreen=0;menuDirection=0;peeking=false;brightnessShown=-1;soundNotice=false;message[0]=0;feedback.cue=1;return;
 }
 if(key==ButtonInput::ALARM){if(edit){edit=0;toast("CANCEL");feedback.cue=3;return;}if(peeking)selected=1-selected;peeking=true;peekAt=millis();message[0]=0;soundNotice=false;brightnessShown=-1;return;}
 if(edit){edit=0;toast("CANCEL");feedback.cue=3;return;}
 if(key==ButtonInput::SNOOZE){peeking=false;brightnessShown=-1;soundNotice=false;message[0]=0;forcedMode=clockOnly?0:-1;resetAuto(millis());setSleeping(!sleeping);if(sleeping){int next=nextAlarm();if(next>=0){selected=next;peeking=true;peekAt=millis();}else toast("NO ALRM");}else toast("WAKE");}
 if(key==ButtonInput::BRIGHTNESS){peeking=false;brightness(1,true);}
 if(key==ButtonInput::CYCLE){peeking=false;brightnessShown=-1;soundNotice=false;message[0]=0;manualPage=(manualPage+1)%3;const int modes[]={0,1,12};if(modes[manualPage]==12)prepareWeather();if(modes[manualPage])openInfo(modes[manualPage]);else{forcedMode=clockOnly?0:-1;resetAuto(millis());}}
}
void poll(uint32_t ms){
 bool enabled=AudioSettings::get().enabled;if(enabled!=lastSound){lastSound=enabled;soundNotice=true;soundNoticeAt=ms;}
 if(soundNotice&&ms-soundNoticeAt>=1600)soundNotice=false;
 if(decoderOK&&HardwareTest::sampled!=lastSample){lastSample=HardwareTest::sampled;
 auto event=resetGesture.update(ButtonInput::decode(0,HardwareTest::mv[0])==ButtonInput::SET,ButtonInput::decode(1,HardwareTest::mv[1])==ButtonInput::CYCLE,ms);
 if(event==ClockRules::ResetGesture::START){HardwareTest::stop();keys[0]=ButtonInput::Debouncer();keys[1]=ButtonInput::Debouncer();}
 if(event==ClockRules::ResetGesture::CANCEL){keys[0]=ButtonInput::Debouncer();keys[1]=ButtonInput::Debouncer();activeMode=-99;}
 if(event==ClockRules::ResetGesture::FIRE){if(!FactoryReset::request())toast("RESET ERR");}
 if(resetGesture.suppress())return;
 int a=keys[0].update(0,HardwareTest::mv[0],ms,MiniGames::game.active()),b=keys[1].update(1,HardwareTest::mv[1],ms,MiniGames::game.active());if(a)press(a>16?a-16:a,a>16);if(b)press(b>16?b-16:b,b>16);}
 if(NetworkClock::connected&&edit&&edit!=3&&edit!=4){edit=0;toast("WIFI ON");}
 if(menuOpen&&!menuVisible(menuIndex,NetworkClock::connected)){menuIndex=2;menuScreen=0;menuDirection=0;}
 ms=millis(); // Refresh after physical press() updated lastAction/peekAt/brightnessAt.
 if(edit&&UiTiming::expired(ms,lastAction,30000)){edit=0;toast("CANCEL");HardwareTest::feedback(3);}
 if(menuOpen&&UiTiming::expired(ms,lastAction,60000))closeMenu();
 if(brightnessShown>=0&&!menuOpen&&UiTiming::expired(ms,brightnessAt,2400))brightnessShown=-1;
 if(peeking&&UiTiming::expired(ms,peekAt,8000))peeking=false;
 if(ledTest>=0&&UiTiming::expired(ms,ledAt,5000))ledTest=-1;
 for(int i=0;i<2;i++){uint8_t bit=1<<i;if((ringMask&bit)&&ms-alarms[i].ringAt>=120000)cancelRing(bit);if((snoozeMask&bit)&&snoozeDue(ms,alarms[i].snoozeAt))sound(ms,bit);}
 if(ringing&&ms-toneAt>=2000){toneAt=ms;HardwareTest::start((ringMask&1)?PetSettings::get().alarmSound1:PetSettings::get().alarmSound2);}
 if(!timeReady)return;time_t epoch=time(nullptr);if(epoch==previousEpoch)return;bool continuous=previousEpoch!=0&&epoch>previousEpoch&&epoch-previousEpoch<=5&&epoch/60!=previousEpoch/60;previousEpoch=epoch;tm n={};localtime_r(&epoch,&n);long day=(n.tm_year+1900)*366L+n.tm_yday;
 uint8_t due=0;for(int i=0;i<2;i++){auto &a=alarms[i];if(continuous&&a.enabled&&n.tm_hour==a.hour&&n.tm_min==a.minute&&a.lastDay!=day){a.lastDay=day;due|=1<<i;}}if(due)sound(ms,due);
}
void indicators(IkeaMatrix::Frame &f){
 // Installed orientation: right top = raw 2, centre ZZ = raw 1, bottom = raw 0.
 f.setIndicator(IkeaMatrix::LEFT_BOTTOM,alarms[0].enabled||(ringMask&1)||(snoozeMask&1));
 f.setIndicator(IkeaMatrix::LEFT_MIDDLE,sleeping||(snoozing&&(millis()/600)%2==0));
 f.setIndicator(IkeaMatrix::LEFT_TOP,alarms[1].enabled||(ringMask&2)||(snoozeMask&2));

 if(peeking||edit==3||edit==4||(menuOpen&&menuIndex>=2&&menuIndex<=3))f.setIndicator((menuOpen?menuIndex==3:selected)?IkeaMatrix::LEFT_TOP:IkeaMatrix::LEFT_BOTTOM,(millis()/400)%2==0);
 if(ledTest>=0){for(int i=0;i<3;i++)f.setIndicator(static_cast<IkeaMatrix::Indicator>(i),i==ledTest);}
}
bool configuring(){return menuOpen||edit||brightnessShown>=0;}
bool priority(uint32_t ms){return menuOpen||brightnessShown>=0||soundNotice||edit||ringing||peeking||ledTest>=0||(message[0]&&ms-messageAt<1300);}
void drawBrightness(IkeaMatrix::Frame &f,uint32_t ms){
 int b=brightnessShown>=0?brightnessShown:(nightNow(config)?config.nightBrightness:config.brightness);
 const uint8_t sun[]={8,0,42,28,62,28,42,0,8};glyph(f,sun,7,9,0,0);
 int level=ClockRules::brightnessLevel(b);for(int i=0;i<4;i++){int height=2*(i+1),x=12+i*5;for(int y=9-height;y<9;y++){f.drawPixel(x,y,i<level||y==8);if(i<level)f.drawPixel(x+1,y);}}
 char n[2]={char('0'+level),0};English::text(f,n,36);
}
void drawIP(IkeaMatrix::Frame &f,IPAddress ip){
 // Leave one blank column after digits; indent the dot to match adjacent glyphs without touching strokes.
 char text[16];snprintf(text,sizeof(text),"%u.%u.%u.%u",ip[0],ip[1],ip[2],ip[3]);
 int pos[16],width=0,n=strlen(text);
 for(int i=0;i<n;i++){if(i){char prev=text[i-1],c=text[i];int gap=1;if(c=='.')gap=(TINY_DIGITS[prev-'0'][4]&1)?1:0;else if(prev=='.')gap=(TINY_DIGITS[c-'0'][4]&4)?1:0;width+=gap;}pos[i]=width;width+=text[i]=='.'?1:3;}
 int offset=UiTiming::offset(width,140,millis()-lastAction);
 for(int i=0;i<n;i++)if(text[i]=='.')f.drawPixel(pos[i]-offset,6);else glyph(f,TINY_DIGITS[text[i]-'0'],3,5,pos[i]-offset,2);
}
void alarmIcon(IkeaMatrix::Frame &f,int dx=0){const uint8_t rows[]={34,28,34,73,77,65,34,28,34};glyph(f,rows,7,9,1+dx,0);}
void alarmView(IkeaMatrix::Frame &f,int hour,int minute,uint32_t ms,bool editing=false){
 alarmIcon(f);char h[3],m[3];snprintf(h,sizeof(h),"%d",config.hour12?(hour%12?hour%12:12):hour);snprintf(m,sizeof(m),"%02d",minute);
 bool blink=editing&&ms-lastAction>600&&(ms/550)%2==0;int colon=12+English::width(h)+1;
 if(!blink||edit!=3)English::text(f,h,12);English::text(f,":",colon);if(!blink||edit!=4)English::text(f,m,colon+2);
 if(config.showAmPm)f.setIndicator(static_cast<IkeaMatrix::Indicator>(hour<12?config.amIndicator:config.pmIndicator));
}
void drawMenuContent(IkeaMatrix::Frame &f,uint32_t ms){
 if(menuScreen==2&&menuIndex==8){drawIP(f,WiFi.localIP());return;}
 if(menuIndex==9){String label=NetworkClock::apActive?NetworkClock::apName:"AP OFF";English::scroll(f,label.c_str(),ms-lastAction,110);return;}
 if(menuIndex==10){English::centre(f,Settings::get().ideOta?"OTA ON":"OTA OFF");return;}
 if(!menuScreen&&(menuIndex==2||menuIndex==3)){auto &a=alarms[menuIndex-2];alarmView(f,a.hour,a.minute,ms);return;}

 String label=menuLabels[menuIndex];
 if(menuScreen==2){if(menuIndex==7)label=NetworkClock::connected?"WIFI ON":"NO WIFI";else if(menuIndex==9)label="AP OFF";else if(menuIndex==10)label=NetworkClock::connected?"OTA READY":"NO WIFI";}
 if(English::width(label.c_str())>42)English::scroll(f,label.c_str(),ms-lastAction,110);else English::centre(f,label.c_str());
}
void drawMenu(IkeaMatrix::Frame &f,uint32_t ms){
 IkeaMatrix::Frame next;drawMenuContent(next,ms);uint32_t age=ms-menuSlideAt;
 if(menuDirection&&age<220){int shift=min(42,int(age*42/220));for(int x=0;x<42;x++)for(int y=0;y<9;y++){int oldx=x+menuDirection*shift,newx=x-menuDirection*(42-shift);if((oldx>=0&&oldx<42&&menuFrom.getPixel(oldx,y))||(newx>=0&&newx<42&&next.getPixel(newx,y)))f.drawPixel(x,y);}}
 else{menuDirection=0;f=next;}
}
bool draw(IkeaMatrix::Frame &f,uint32_t ms){
 if(ringing){int i=(ringMask&1)?0:1;const auto &word=alarmText[i];uint32_t span=PhraseStore::duration(word,PetSettings::get().textStep),age=(ms-alarms[i].ringAt)%(span+3000);if(word.width&&age>=3000){PhraseStore::draw(f,word,age-3000,PetSettings::get().textStep);return true;}tm n={};time_t e=time(nullptr);localtime_r(&e,&n);alarmView(f,n.tm_hour,n.tm_min,ms);for(int x=0;x<10;x++)for(int y=0;y<9;y++)f.drawPixel(x,y,false);bool audible=HardwareTest::frequency>0&&!HardwareTest::quiet&&AudioSettings::get().enabled;alarmIcon(f,audible?int((ms/90)%2):0);if(audible){f.drawPixel(0,1);f.drawPixel(0,3);f.drawPixel(9,1);f.drawPixel(10,3);}return true;}

 if(menuOpen){drawMenu(f,ms);return true;}
 if(brightnessShown>=0){drawBrightness(f,ms);return true;}

 if(soundNotice){const uint8_t bell[]={8,28,34,34,34,65,127,0,8};glyph(f,bell,7,9,7,0);if(!lastSound){line(f,5,8,15,0);line(f,6,8,16,0);}else{f.drawPixel(4,2);f.drawPixel(16,2);}English::text(f,lastSound?"ON":"OFF",22);return true;}
 if(message[0]&&ms-messageAt<1300){if(peeking&&(!strcmp(message,"ON")||!strcmp(message,"OFF"))){alarmIcon(f);English::text(f,message,16);}else English::label(f,message);return true;}
 if(edit||peeking){
  if(edit==9){alarmIcon(f);English::text(f,editEnabled?"ON":"OFF",16);return true;}
  if(edit>=5){char text[12];if(edit==5)snprintf(text,sizeof(text),"%dH",edit12?12:24);else if(edit==6)snprintf(text,sizeof(text),"Y %04d",editYear);else if(edit==7)snprintf(text,sizeof(text),"M %02d",editMonth);else snprintf(text,sizeof(text),"D %02d",editDay);English::centre(f,text);return true;}
  if(peeking||edit==3||edit==4){alarmView(f,peeking?alarms[selected].hour:editHour,peeking?alarms[selected].minute:editMinute,ms,!peeking);return true;}
  tm n={};n.tm_hour=peeking?alarms[selected].hour:editHour;n.tm_min=peeking?alarms[selected].minute:editMinute;renderClock(f,n,ms,false);if(edit&&ms-lastAction>600&&(ms/550)%2==0){int x=(edit==1||edit==3)?0:17;for(int y=0;y<9;y++)for(int i=x;i<x+11;i++)f.drawPixel(i,y,false);}if(config.showAmPm)f.setIndicator(static_cast<IkeaMatrix::Indicator>(n.tm_hour<12?config.amIndicator:config.pmIndicator));return true;}

 if(ledTest>=0){tinyText(f,ledTest==2?"AL1":ledTest==1?"ZZ":"AL2",14,2);return true;}
 if(message[0]&&ms-messageAt<1300){if(peeking&&(!strcmp(message,"ON")||!strcmp(message,"OFF"))){alarmIcon(f);English::text(f,message,16);}else English::label(f,message);return true;}return false;
}
void json(JsonDocument &d){auto b=d["buttons"].to<JsonObject>();b["reset_pending"]=resetGesture.active;b["reset_remaining_ms"]=resetGesture.active?max(0L,5000L-long(millis()-resetGesture.start)):0;b["menu_sliding"]=menuDirection!=0;b["manual_time_allowed"]=!NetworkClock::connected;b["menu_open"]=menuOpen;b["menu_index"]=menuIndex;b["menu_label"]=menuLabels[menuIndex];b["menu_screen"]=menuScreen;b["next_alarm"]=nextAlarm()+1;b["brightness_popup"]=brightnessShown;b["decoder_ok"]=decoderOK;b["last_key"]=keyNames[lastKey];b["long_press"]=lastLong;b["events"]=events;b["edit"]=edit;b["edit_enabled"]=editEnabled;b["edit_hour"]=editHour;b["edit_minute"]=editMinute;b["alarm_hour"]=alarms[0].hour;b["alarm_minute"]=alarms[0].minute;b["alarm_enabled"]=alarms[0].enabled;b["ringing"]=ringing;b["snoozing"]=snoozing;b["sleeping"]=sleeping;b["clock_only"]=clockOnly;b["date_unknown"]=dateUnknown;b["selected_alarm"]=selected+1;b["peeking"]=peeking;b["save_ok"]=saveOK;b["snooze_minutes"]=9;b["ring_mask"]=ringMask;b["snooze_mask"]=snoozeMask;
 auto list=b["alarms"].to<JsonArray>();for(int i=0;i<2;i++){auto a=list.add<JsonObject>();a["id"]=i+1;a["hour"]=alarms[i].hour;a["minute"]=alarms[i].minute;a["enabled"]=alarms[i].enabled;a["ringing"]=bool(ringMask&(1<<i));a["snoozing"]=bool(snoozeMask&(1<<i));a["remaining_seconds"]=(snoozeMask&(1<<i))?max(0L,long(SNOOZE_MS-(millis()-alarms[i].snoozeAt)))/1000:0;}
 auto leds=b["indicator_bits"].to<JsonArray>();for(int i=0;i<5;i++){auto a=IkeaMatrix::INDICATORS[i];leds.add(bool(Display::previousRam[a.chip][a.index/8]&(1<<(a.index%8))));}
}
}
