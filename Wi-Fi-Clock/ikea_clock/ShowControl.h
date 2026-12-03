#pragma once
// State is owned by the display task. No delays, sleeps or network operations.
bool hourlyFxFired=false;
int choosePet(){int choices[PetArt::COUNT+HourlyArt::COUNT+CustomArt::SLOTS],count=0;for(int i=0;i<PetArt::COUNT;i++)if(config.animationMask&(1<<i))choices[count++]=PetArt::scenes[i].mode;for(int i=0;i<HourlyArt::COUNT;i++)if(config.hourlyPickMask&(1<<i))choices[count++]=40+i;count=CustomArt::choices(choices,count);return count?choices[esp_random()%count]:2;}
void cancelSpecial(){if(HardwareTest::kind)HardwareTest::stop();if(infoUntil||hourlyUntil)forcedMode=specialRestore;infoUntil=hourlyUntil=0;infoStage=0;}
void openInfo(int mode){cancelSpecial();Marquee::stop();if(playUntil){forcedMode=playRestore;playUntil=0;}specialRestore=Offline::clockOnly?0:-1;forcedMode=mode;infoStage=PetSettings::get().infoReturn?1:0;infoUntil=PetSettings::get().infoReturn?millis()+PetSettings::get().infoSeconds*1000:0;activeMode=-99;transitioning=false;resetAuto(millis());}
void startHourly(int id){if(Offline::ringing||Offline::edit||Offline::menuOpen||Offline::sleeping||Offline::snoozing||!timeReady)return;cancelSpecial();if(playUntil){forcedMode=playRestore;playUntil=0;}Marquee::stop();if(diagnostic.enabled)endDiagnostic();Offline::peeking=false;Offline::message[0]=0;Offline::ledTest=-1;specialRestore=forcedMode==0?0:-1;auto p=PetSettings::get();if(id<0){int ids[PetArt::COUNT+HourlyArt::COUNT],n=0;for(int i=0;i<PetArt::COUNT;i++)if(p.petPickMask&(1<<i))ids[n++]=i;for(int i=0;i<HourlyArt::COUNT;i++)if(p.hourlyMask&(1<<i))ids[n++]=PetArt::COUNT+i;if(!n)return;id=ids[esp_random()%n];}hourlyFxFired=false;hourlyStarted=millis();hourlyLength=p.hourlyDuration*1000;hourlyUntil=hourlyStarted+hourlyLength;time_t e=time(nullptr);localtime_r(&e,&hourlyTime);forcedMode=id<PetArt::COUNT?PetArt::scenes[id].mode:40+(id-PetArt::COUNT);activeMode=-99;transitioning=false;}
void pollShows(uint32_t ms){
 if(Marquee::isActive()){cancelSpecial();if(playUntil){forcedMode=playRestore;playUntil=0;}}
 if(infoUntil&&int32_t(ms-infoUntil)>=0){if(infoStage==1){infoStage=2;forcedMode=choosePet();infoUntil=ms+(forcedMode>=50?max(uint32_t(6000),CustomArt::duration(forcedMode-50)):6000);}else{forcedMode=specialRestore;infoUntil=0;infoStage=0;resetAuto(ms);}}
 if(hourlyUntil&&!hourlyFxFired&&ms-hourlyStarted>=hourlyLength*48/100){hourlyFxFired=true;if(!Offline::ringing&&(AudioSettings::get().hourlyChime||AudioSettings::get().sceneSounds))HardwareTest::startChime(2);}
 if(hourlyUntil&&int32_t(ms-hourlyUntil)>=0){hourlyUntil=0;forcedMode=specialRestore;resetAuto(ms);}
 static time_t previous=0,lastHour=-1;time_t epoch=time(nullptr);if(!timeReady){previous=0;return;}if(epoch==previous)return;
 bool crossing=previous>0&&epoch>previous&&epoch-previous<=5&&epoch/60!=previous/60;previous=epoch;tm n={};localtime_r(&epoch,&n);auto p=PetSettings::get();
 bool within=p.hourlyStart==p.hourlyEnd||(p.hourlyStart<p.hourlyEnd?(n.tm_hour>=p.hourlyStart&&n.tm_hour<p.hourlyEnd):(n.tm_hour>=p.hourlyStart||n.tm_hour<p.hourlyEnd));
 if(crossing&&n.tm_min==0&&lastHour!=epoch/60){lastHour=epoch/60;if(within&&!Offline::priority(ms)&&!Offline::snoozing&&!Offline::sleeping&&!Marquee::isActive()&&!diagnostic.enabled&&!playUntil&&!infoUntil&&(forcedMode==-1||forcedMode==0)){if(p.hourlyEnabled)startHourly(-1);if(!p.hourlyEnabled&&AudioSettings::get().hourlyChime)HardwareTest::startChime(2);}}
}
void hourlyArt(IkeaMatrix::Frame &f,int style,uint32_t age,float phase){HourlyArt::render(f,style,age,phase);}
void hourlyFrame(IkeaMatrix::Frame &f,int style,uint32_t age,uint32_t length,bool reveal){
 float phase=min(1.0f,float(age)/max(uint32_t(1),length));
 hourlyArt(f,style,age,min(phase,.479f));
 if(reveal&&phase>=.48f){
  // Animations share the clock layout; reveal columns while keeping live seconds, with no font jump at the end.
  time_t epoch=time(nullptr);tm now={};localtime_r(&epoch,&now);
  IkeaMatrix::Frame clock;renderClock(clock,now,millis(),config.showSeconds,config.showWeekday&&timeReady);
  int reveal=min(42,int((phase-.48f)*42/.22f));
  for(int y=0;y<9;y++)for(int x=0;x<reveal;x++)f.drawPixel(x,y,clock.getPixel(x,y));
 }
}
