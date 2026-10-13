#pragma once
#include "EnglishFont.h"
#include "GameMotion.h"
namespace PetArt {
struct Scene{int mode;const char *name,*label;};
const Scene scenes[]={{2,"EYES","Eyes"},{3,"SCAN","Scan"},{4,"WAVE","Ripple"},{5,"HEART","Hearts"},{6,"BARS","Groove"},{7,"CAT","Cat"},{8,"WINK","Wink"},{9,"CURIOUS","Curious"},{10,"SLEEPY","Sleepy"},{16,"PONG","Pong"},{17,"PAWS","Paws"},{18,"PURR","Purr"},{19,"MOUTH","Toothy grin"},{20,"CHASE","Chase"},{21,"FISH","Fish"},{22,"BUTTERFLY","Butterfly"},{23,"BRICKS","Breakout"},{24,"MOON","Moon"},{25,"SPARKLE","Stardust"},{26,"UMBRELLA","Rain walk"},{27,"YAWN","Yawn"},{28,"SNIFF","Sniff"},{29,"RUNNER","Dino jump"},{30,"LOVE","Love eyes"}};
constexpr int COUNT=sizeof(scenes)/sizeof(scenes[0]);
int index(int mode){for(int i=0;i<COUNT;i++)if(scenes[i].mode==mode)return i;return -1;}
const char *name(int mode){int i=index(mode);return i>=0?scenes[i].name:mode==0?"CLOCK":mode==1?"DATE":mode==12?"WEATHER":mode==14?"STATUS":mode==60?"BAD APPLE":mode>=40&&mode<=49?"HOURLY":mode>=50&&mode<54?"DRAW":"SYNC";}
void star(IkeaMatrix::Frame &f,int x,int y,int r){line(f,x-r,y,x+r,y);line(f,x,y-r,x,y+r);if(r>1){f.drawPixel(x-1,y-1);f.drawPixel(x+1,y+1);}}
void paw(IkeaMatrix::Frame &f,int x,int y){const uint8_t rows[]={10,27,0,14,31,31,14};glyph(f,rows,5,7,x,y);}
void smallCat(IkeaMatrix::Frame &f,int x,int y,bool step=false){const uint8_t rows[]={17,27,31,21,21,14,31,17};glyph(f,rows,5,8,x,y);if(step){f.drawPixel(x,y+7,false);f.drawPixel(x+4,y+7,false);f.drawPixel(x+1,y+7);f.drawPixel(x+3,y+7);}}
int bounce(int tick,int range){int a=tick%(range*2);return a<=range?a:range*2-a;}
void gamePong(IkeaMatrix::Frame &f,uint32_t t){int x=3+bounce(t/65,35),y=bounce(t/110,8);line(f,1,constrain(y-1,0,6),1,constrain(y-1,0,6)+2);line(f,40,constrain(y-1,0,6),40,constrain(y-1,0,6)+2);for(int yy=0;yy<9;yy+=2)f.drawPixel(21,yy);f.drawPixel(x,y);}
void mouth(IkeaMatrix::Frame &f,uint32_t t){int top=int(roundf(1+sinf(t*.003f))),bottom=8-top;line(f,3,top,38,top);line(f,3,bottom,38,bottom);line(f,1,top+1,1,bottom-1);line(f,40,top+1,40,bottom-1);f.drawPixel(2,top);f.drawPixel(39,top);f.drawPixel(2,bottom);f.drawPixel(39,bottom);for(int x=4;x<38;x+=4)for(int k=0;k<3;k++){f.drawPixel(x+k,top+1);f.drawPixel(x+k,top+2);f.drawPixel(x+k,bottom-1);f.drawPixel(x+k,bottom-2);}if(top==0&&(t/500)%2)line(f,18,5,23,5);}
void gameBricks(IkeaMatrix::Frame &f,uint32_t t){auto b=GameMotion::bricks(t);if(b.complete){English::centre(f,"CLEAR!");return;}for(int row=0;row<2;row++)for(int col=0;col<8;col++)if(GameMotion::alive(row,col,b.hits))line(f,col*5+1,row*2,col*5+3,row*2);line(f,b.paddle-2,8,b.paddle+3,8);f.drawPixel(b.x,b.y);}
void gameRunner(IkeaMatrix::Frame &f,uint32_t t){auto d=GameMotion::dino(t);const uint8_t dinosaur[]={30,23,94,124,40};glyph(f,dinosaur,7,5,7,3-d.jump);if(!d.jump&&(t/160)%2){f.drawPixel(8,7,false);f.drawPixel(10,7,false);f.drawPixel(9,7);f.drawPixel(11,7);}for(int x=0;x<42;x++)if((x+int(t/80))%5!=0)f.drawPixel(x,8);line(f,d.obstacle,6,d.obstacle,7);line(f,d.obstacle+1,6,d.obstacle+1,7);}
void render(IkeaMatrix::Frame &f,int mode,uint32_t t){
 uint32_t phase=t%4000;int gaze=int(roundf(2*sinf(t*.0018f)));
 switch(mode){
 case 2:eyes(f,t);break;case 3:scanLines(f,t);break;case 4:wave(f,t);break;case 5:hearts(f,t);break;case 6:equalizer(f,t);break;case 7:catFace(f,t);break;
 case 8:eye(f,6,gaze,phase>2400&&phase<2800?1:8);eye(f,25,gaze,8);break;
 case 9:eye(f,5,gaze,phase<2000?5:8);eye(f,25,gaze,phase<2000?8:5);f.drawPixel(20,7);f.drawPixel(21,7);break;
 case 10:sleepyFace(f,t);break;
 case 16:gamePong(f,t);break;
 case 17:{int bob=int(roundf(sinf(t*.003f)));paw(f,9,1+bob);paw(f,28,1-bob);break;}
 case 18:catFace(f,t/2);if(phase<1200){f.drawPixel(1,3);f.drawPixel(40,3);}else{line(f,1,4,2,5);line(f,39,5,40,4);}break;
 case 19:mouth(f,t);break;
 case 20:{int x=2+int(6*(.5f+.5f*sinf(t*.0012f)));smallCat(f,x,1,(t/240)%2);int gap=7+int(16*(.5f+.5f*sinf(t*.0021f)));int bx=x+gap;int by=6-int(2*fabsf(sinf(t*.004f)));f.drawPixel(bx,by-1);line(f,bx-1,by,bx+1,by);f.drawPixel(bx,by+1);break;}
 case 21:{const uint8_t fish[]={4,22,31,22,4};for(int i=0;i<3;i++){int x=int((t/130+i*16)%58)-6;glyph(f,fish,5,5,x,2+int(roundf(sinf(t*.002f+i))));}break;}
 case 22:{int x=8+int(6*sinf(t*.0015f));int y=1+int(roundf(sinf(t*.002f)));const uint8_t open[]={20,107,127,62,127,107,8},closed[]={8,28,28,8,28,28,8};glyph(f,(t/350)%2?open:closed,7,7,x,y);const uint8_t flower[]={28,42,99,42,28,8,42,28,8};glyph(f,flower,7,9,33,0);break;}
 case 23:gameBricks(f,t);break;
 case 24:{const uint8_t moon[]={14,28,56,48,48,48,56,28,14};glyph(f,moon,7,9,17,0);star(f,6,2,1);star(f,34,6,1);if((t/900)%2)f.drawPixel(29,1);break;}
 case 25:for(int n=0;n<4;n++){int r=1+(((t/450)+n)%4==0);star(f,5+10*n,4+int(roundf(sinf(t*.002f+n))),r);}break;
 case 26:{// Separate the canopy, ribs, and curved handle; draw raindrops only outside the umbrella.
 int c=20+int(roundf(sinf(t*.0012f)));line(f,c-2,0,c+2,0);line(f,c-5,1,c-3,1);line(f,c+3,1,c+5,1);line(f,c-7,2,c-6,2);line(f,c+6,2,c+7,2);line(f,c-8,3,c+8,3);line(f,c,1,c,7);f.drawPixel(c-3,2);f.drawPixel(c+3,2);line(f,c-2,8,c-1,8);f.drawPixel(c-3,7);for(int x:{3,8,33,39}){int y=(t/180+x)%12;line(f,x,y-1,x,y);}break;}
 case 27:{int opening=phase<1400?8:phase<2500?4:8;eye(f,5,0,opening);eye(f,25,0,opening);if(phase>1300&&phase<2800){line(f,19,6,22,6);line(f,19,8,22,8);f.drawPixel(19,7);f.drawPixel(22,7);}break;}
 case 28:catFace(f,t);f.drawPixel(20,5,false);f.drawPixel(21,5,false);f.drawPixel(20+(t/220)%2,5);break;
 case 29:gameRunner(f,t);break;
 case 30:{const uint8_t h[]={54,127,127,127,62,28,8};int y=1+int(roundf(sinf(t*.003f)));glyph(f,h,7,7,7,y);glyph(f,h,7,7,28,2-y);break;}
 default:eyes(f,t);break;
 }
}
}
