#pragma once
#include <stdint.h>
namespace ClockRules {
constexpr int brightnessRaw(int level){return level*2-1;}
constexpr int brightnessLevel(int raw){return raw<=1?1:raw<=3?2:raw<=5?3:4;}
constexpr bool inWindow(int minute,int start,int end){return start==end||(start<end?(minute>=start&&minute<end):(minute>=start||minute<end));}
constexpr bool minuteCrossed(int64_t previous,int64_t now){return previous>0&&now>previous&&now-previous<=5&&now/60!=previous/60;}
static_assert(brightnessRaw(1)==1&&brightnessRaw(4)==7);
static_assert(inWindow(60,1320,420)&&!inWindow(800,1320,420)&&inWindow(800,0,1440));
static_assert(minuteCrossed(119,120)&&!minuteCrossed(60,120)&&!minuteCrossed(121,120));
// Requires a released pair after boot/cancellation. Never synthesizes individual keys.
struct ResetGesture {
 bool armed=false,active=false,blocked=false,candidate=false;uint32_t start=0,candidateAt=0;
 enum Event {NONE,START,CANCEL,FIRE};
 constexpr Event update(bool set,bool cycle,uint32_t now){
  if(!set&&!cycle){armed=true;candidate=false;blocked=false;if(active){active=false;return CANCEL;}return NONE;}
  if(active){if(!set||!cycle){active=false;blocked=true;return CANCEL;}if(uint32_t(now-start)>=5000){active=false;blocked=true;armed=false;return FIRE;}return NONE;}
  if(blocked||!armed)return NONE;
  if(!(set&&cycle)){candidate=false;return NONE;}
  if(!candidate){candidate=true;candidateAt=now;}
  if(uint32_t(now-candidateAt)>=80){active=true;start=now;return START;}
  return NONE;
 }
 constexpr bool suppress()const{return active||blocked||candidate;}
};
constexpr bool resetGestureTest(){
 ResetGesture g;
 if(g.update(true,true,0)!=ResetGesture::NONE||g.update(true,true,9000)!=ResetGesture::NONE)return false;
 g.update(false,false,9010);g.update(true,true,9020);
 if(g.update(true,true,9099)!=ResetGesture::NONE||g.update(true,true,9100)!=ResetGesture::START)return false;
 if(g.update(true,true,14099)!=ResetGesture::NONE||g.update(true,true,14100)!=ResetGesture::FIRE)return false;
 if(g.update(true,true,20000)!=ResetGesture::NONE)return false;
 for(int key=0;key<2;key++){
  g.update(false,false,21000);g.update(true,true,21001);g.update(true,true,21081);
  if(g.update(key==0,key==1,22000)!=ResetGesture::CANCEL)return false;
  if(g.update(true,true,30000)!=ResetGesture::NONE)return false;
 }
 g.update(false,false,0xffffff00u);g.update(true,true,0xffffff01u);
 if(g.update(true,true,0xffffff51u)!=ResetGesture::START)return false;
 if(g.update(true,true,uint32_t(0xffffff51u+4999u))!=ResetGesture::NONE)return false;
 return g.update(true,true,uint32_t(0xffffff51u+5000u))==ResetGesture::FIRE;
}
static_assert(resetGestureTest(),"Reset requires uninterrupted hold, release to rearm, and handles timer rollover");
}
