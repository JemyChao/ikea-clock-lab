#pragma once
#include "EnglishFont.h"
#include <string.h>
// Only the display task changes game state; fixed steps do not block Wi-Fi or buttons.
namespace MiniGames {
enum Kind {NONE,DINO,PONG,BRICKS};
enum Phase {READY,PLAY,POINT,RESULT};
struct Game {
 Kind kind=NONE;Phase phase=READY;uint32_t at=0,lastTick=0,lastInput=0,started=0,jumpAt=0;
 int score=0,best[4]={},left=0,right=0,rally=0,maxRally=0,lives=3;
 int obstacle=41,jump=0,paddle=18,lp=3,rp=3,x=21,y=4,dx=1,dy=1,ticks=0,countdown=-1;bool jumping=false,bricks[16]={};
 void (*sound)(int)=nullptr;void (*record)(int,int)=nullptr;
 bool active()const{return kind!=NONE;}
 void beep(int n){if(sound)sound(n);}
 void stop(){kind=NONE;}
 void start(Kind k,uint32_t now){kind=k;phase=READY;at=lastTick=lastInput=started=now;score=left=right=rally=maxRally=0;lives=3;obstacle=41;jump=0;jumping=false;paddle=18;lp=rp=3;x=21;y=k==BRICKS?6:4;dx=k==BRICKS?0:1;dy=k==BRICKS?-1:1;ticks=0;countdown=-1;for(auto &b:bricks)b=true;beep(1);}
 void finish(uint32_t now){if(phase==RESULT)return;phase=RESULT;at=now;int value=kind==PONG?maxRally:score;if(value>best[kind]){best[kind]=value;if(record)record(kind,value);}beep(kind==PONG&&(left>=3||right>=3)?2:3);}
 void input(int key,uint32_t now){lastInput=now;if(phase==RESULT)return;
  if(kind==DINO&&key==8&&phase==PLAY&&!jumping){jumping=true;jumpAt=now;beep(4);}
  if(kind==PONG){if(key==5)lp=max(0,lp-1);if(key==6)lp=min(6,lp+1);if(key==8)rp=max(0,rp-1);if(key==7)rp=min(6,rp+1);}
  if(kind==BRICKS){if(key==5)paddle=max(0,paddle-2);if(key==8)paddle=min(36,paddle+2);}
 }
 void point(bool leftWins,uint32_t now){if(leftWins)++left;else ++right;maxRally=max(maxRally,rally);rally=0;beep(2);if(left>=3||right>=3)finish(now);else{phase=POINT;at=now;x=21;y=4;dx=leftWins?-1:1;dy=1;}}
 bool dinoHit()const{const uint8_t rows[]={30,23,94,124,40};for(int yy=6;yy<8;yy++)for(int xx=obstacle;xx<=obstacle+1;xx++){int row=yy-(3-jump),col=xx-7;if(row>=0&&row<5&&col>=0&&col<7&&(rows[row]&(1<<(6-col))))return true;}return false;}
 int dinoInterval()const{return max(55,130-score/8);}
 void update(uint32_t now){if(!active())return;if(phase==RESULT){if(uint32_t(now-at)>=6000u)stop();return;}
  if(uint32_t(now-lastInput)>=90000||uint32_t(now-started)>=600000){finish(now);return;}
  if(phase==READY||phase==POINT){uint32_t age=now-at;
   if(phase==READY&&kind==BRICKS){int cue=min(3,int(age/1000));if(cue!=countdown){countdown=cue;beep(cue==3?1:4);}}
   if(age<(phase==READY?(kind==BRICKS?3500u:1800u):1600u))return;phase=PLAY;lastTick=now;return;}
  if(kind==DINO){uint32_t j=now-jumpAt;jump=jumping?(j<180?int(j*3/180)+1:j<1250?3:j<1500?int((1500-j)*3/250):0):0;if(jumping&&j>=1500){jumping=false;jump=0;}
   if(uint32_t(now-lastTick)<uint32_t(dinoInterval()))return;lastTick=now;++ticks;score=min(99999,score+1);--obstacle;if(dinoHit()){finish(now);return;}if(obstacle<0){obstacle=31;}if(score%100==0)beep(2);return;}
  if(uint32_t(now-lastTick)<120)return;lastTick=now;++ticks;
  int nx=x+dx,ny=y+dy;
  if(kind==PONG){ny=y+(ticks%3==0?dy:0);if(ny<0||ny>8){dy=-dy;ny=y+(ticks%3==0?dy:0);}if(nx==1&&dx<0&&ny>=lp&&ny<lp+3){dx=1;nx=2;++rally;maxRally=max(maxRally,rally);beep(4);}if(nx==40&&dx>0&&ny>=rp&&ny<rp+3){dx=-1;nx=39;++rally;maxRally=max(maxRally,rally);beep(4);}if(nx<0||nx>41){point(nx>41,now);return;}}
  else{
   if(nx<0||nx>41){dx=-dx;nx=x+dx;}if(ny<0){dy=1;ny=1;}
   if(ny==8&&dy>0){if(nx>=paddle&&nx<paddle+6){dy=-1;ny=7;dx=nx<paddle+3?-1:1;beep(4);}else{--lives;if(!lives){finish(now);return;}phase=POINT;at=now;x=paddle+3;y=6;dx=0;dy=-1;beep(3);return;}}
   if(ny==0||ny==2){int col=(nx-1)/5,row=ny/2;if(nx>=1&&col<8&&nx>=col*5+1&&nx<=col*5+3&&bricks[row*8+col]){bricks[row*8+col]=false;++score;dy=-dy;ny=y;beep(2);if(score==16){finish(now);return;}}}
  }x=nx;y=ny;
 }
 void number(IkeaMatrix::Frame &f,int n,int xx,int yy=2){char s[8];snprintf(s,sizeof(s),"%d",n);tinyText(f,s,xx,yy);}
 void draw(IkeaMatrix::Frame &f,uint32_t now){
  if(phase==READY){if(kind==BRICKS){uint32_t age=now-at;if(age<3000){char n[]={char('3'-age/1000),0};English::centre(f,n);}else English::centre(f,"GO!");}else English::centre(f,kind==DINO?"DINO":"PONG");return;}
  if(phase==RESULT){uint32_t age=now-at;
   if(kind==PONG&&left!=right){
    // Keep both paddles and the center line; show WIN only on the winner's half.
    line(f,1,lp,1,lp+2);line(f,40,rp,40,rp+2);for(int yy=0;yy<9;yy+=2)f.drawPixel(21,yy);
    int wx=left>right?3:24;English::text(f,"W",wx);const uint8_t letterI[]={7,2,2,2,2,2,7};glyph(f,letterI,3,7,wx+6,1);English::text(f,"N",wx+10);return;
   }
   if(age<3000){if(kind==PONG)English::centre(f,"DRAW");else{tinyText(f,"SCORE",0,2);number(f,score,22);}}else{tinyText(f,"HI",0,2);number(f,best[kind],14);}return;}

  if(phase==POINT){if(kind==PONG){number(f,left,12);tinyText(f,":",20,2);number(f,right,27);}else{tinyText(f,"LIFE",4,2);number(f,lives,27);}return;}
  if(kind==DINO){const uint8_t dinosaur[]={30,23,94,124,40};glyph(f,dinosaur,7,5,7,3-jump);for(int i=0;i<42;i++)if((i+ticks)%5)f.drawPixel(i,8);for(int ox:{obstacle,obstacle+32}){line(f,ox,6,ox,7);line(f,ox+1,6,ox+1,7);}char digits[8];snprintf(digits,sizeof(digits),"%d",score);number(f,score,42-int(strlen(digits))*4,0);return;}
  if(kind==PONG){line(f,1,lp,1,lp+2);line(f,40,rp,40,rp+2);for(int yy=0;yy<9;yy+=2)f.drawPixel(21,yy);number(f,left,12,0);number(f,right,27,0);}
  else{for(int r=0;r<2;r++)for(int c=0;c<8;c++)if(bricks[r*8+c])line(f,c*5+1,r*2,c*5+3,r*2);line(f,paddle,8,paddle+5,8);}
  f.drawPixel(x,y);
 }
};
// Hold the game's final frame, then slide into the live clock; alarms or settings may interrupt.
struct ReturnTransition {
 bool active=false;uint32_t started=0;IkeaMatrix::Frame from;
 void start(const IkeaMatrix::Frame &f,uint32_t now){from=f;started=now;active=true;}
 void draw(IkeaMatrix::Frame &out,const IkeaMatrix::Frame &clock,uint32_t now){
  uint32_t age=now-started;if(age>=700){out=clock;active=false;return;}
  float t=float(age)/700;int shift=int(42*t*t*(3-2*t));
  for(int x=0;x<42;x++)for(int y=0;y<9;y++)if(x<shift?clock.getPixel(x+42-shift,y):from.getPixel(x-shift,y))out.drawPixel(x,y);
 }
};
Game game;
ReturnTransition returning;IkeaMatrix::Frame lastFrame;
}
