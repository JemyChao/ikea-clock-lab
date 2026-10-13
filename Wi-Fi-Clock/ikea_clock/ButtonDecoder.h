#pragma once
#include <stdint.h>
namespace ButtonInput {
enum Key { NONE=0, PLUS, MINUS, SET, ALARM, SNOOZE, BRIGHTNESS, CYCLE, BELL };
constexpr int distance(int a,int b){return a>b?a-b:b-a;}
// User-measured levels in mV. Non-overlapping windows; unknown levels do nothing.
constexpr Key decode(int channel,int mv){
 return channel==0?(mv<=110?SET:distance(mv,1630)<=110?ALARM:distance(mv,2150)<=110?PLUS:distance(mv,2450)<=110?MINUS:NONE):
                   (mv<=110?SNOOZE:distance(mv,1650)<=110?BELL:distance(mv,2190)<=110?BRIGHTNESS:distance(mv,2470)<=110?CYCLE:NONE);
}
static_assert(decode(0,2150)==PLUS&&decode(0,2450)==MINUS&&decode(0,0)==SET&&decode(0,1630)==ALARM);
static_assert(decode(1,0)==SNOOZE&&decode(1,2190)==BRIGHTNESS&&decode(1,2470)==CYCLE&&decode(1,1650)==BELL);
static_assert(decode(0,3300)==NONE&&decode(1,3300)==NONE&&decode(0,2300)==NONE&&decode(1,2330)==NONE);
struct Debouncer {
 int candidate=-1;Key held=NONE;bool armed=false,longSent=false;uint32_t since=0,pressedAt=0,repeatedAt=0;
 Key update(int channel,int mv,uint32_t ms,bool game=false){
  int next=mv>=2850?0:int(decode(channel,mv));if(next==0&&mv<2850)next=-1;
  if(next!=candidate){candidate=next;since=ms;}
  if(ms-since<(game?30u:80u))return NONE;
  if(next==0){Key released=held;held=NONE;armed=true;if(!longSent&&!(game&&released>=SNOOZE)&&(released==SET||released==ALARM||released==CYCLE||released==SNOOZE||released==BELL||released==BRIGHTNESS))return released;return NONE;}
  if(next<0)return NONE;
  if(armed){armed=false;held=Key(next);pressedAt=repeatedAt=ms;longSent=false;return game&&held>=SNOOZE?held:held==SET||held==ALARM||held==CYCLE||held==SNOOZE||held==BELL||held==BRIGHTNESS?NONE:held;}
  if(!game&&next==held&&!longSent&&(held==SET||held==ALARM||held==SNOOZE||held==CYCLE||held==BELL||held==BRIGHTNESS)&&ms-pressedAt>=(held==CYCLE?3000u:2000u)){longSent=true;return Key(int(held)+16);}
  if(next==held&&!longSent&&((held==PLUS||held==MINUS)||(game&&held>=SNOOZE))&&ms-pressedAt>=(game?180u:650u)&&ms-repeatedAt>=(game?100u:180u)){repeatedAt=ms;return held;}
  return NONE;
 }
};
// Runs on the device using synthetic samples; never touches GPIO or dispatches actions.
inline bool selfTest(){
 const int levels[2][4]={{2150,2450,0,1630},{0,2190,2470,1650}};
 const Key expected[2][4]={{PLUS,MINUS,SET,ALARM},{SNOOZE,BRIGHTNESS,CYCLE,BELL}};
 for(int c=0;c<2;c++)for(int k=0;k<4;k++){
  Debouncer d;uint32_t t=0;int count=0;
  for(int i=0;i<20;i++,t+=20)if(d.update(c,0,t)!=NONE)return false;
  for(int i=0;i<10;i++,t+=20)if(d.update(c,3300,t)!=NONE)return false;
  for(int i=0;i<12;i++,t+=20){Key e=d.update(c,levels[c][k],t);if(e!=NONE){if(e!=expected[c][k])return false;++count;}}
  for(int i=0;i<10;i++,t+=20){Key e=d.update(c,3300,t);if(e!=NONE){if(e!=expected[c][k])return false;++count;}}
  if(count!=1)return false;
 }
 for(int key: {SET,ALARM,CYCLE,SNOOZE,BELL,BRIGHTNESS}){
  Debouncer d;uint32_t t=0;int c=key>=SNOOZE?1:0,mv=(key==SET||key==SNOOZE)?0:key==ALARM?1630:key==BELL?1650:key==BRIGHTNESS?2190:2470,count=0;
  for(int i=0;i<10;i++,t+=20)d.update(c,3300,t);
  for(int i=0;i<200;i++,t+=20){int e=d.update(c,mv,t);if(e){if(e!=key+16)return false;++count;}}
  for(int i=0;i<10;i++,t+=20)if(d.update(c,3300,t)!=NONE)return false;
  if(count!=1)return false;
 }
 return true;
}
}
