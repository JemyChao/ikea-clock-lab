#pragma once
#include <Arduino.h>
#include <math.h>
#include "IkeaMatrixMap.h"

// Rounded 5x9 digits for the nine-row panel; each element represents one row.
const uint8_t BIG_DIGITS[10][9]={
 {14,17,17,17,17,17,17,17,14},
 {4,12,20,4,4,4,4,4,31},
 {14,17,1,1,2,4,8,16,31},
 {14,17,1,2,6,1,1,17,14},
 {2,6,10,18,18,31,2,2,2},
 {31,16,16,30,1,1,1,17,14},
 {6,8,16,16,30,17,17,17,14},
 {31,1,1,2,2,4,4,8,8},
 {14,17,17,17,14,17,17,17,14},
 {14,17,17,17,15,1,1,2,12}
};
const uint8_t TINY_DIGITS[10][5]={
 {7,5,5,5,7},{1,1,1,1,1}, // 1 = segments b+c only, matching the seven-segment shape of the other nine.
 {7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
 {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}
};
// 3x5 A-Z font for weekday and date abbreviations.
const uint8_t LETTERS[26][5]={
 {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},
 {7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},
 {5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},{2,5,5,5,2},
 {6,5,6,4,4},{2,5,5,7,3},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},
 {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},{7,1,2,4,7}
};
// 7x7 weekday characters indexed by tm_wday: 日一二三四五六.
// Five columns cannot hold 四: its frame eats two, leaving three for the two
// inner strokes that need five. Seven is the narrowest width that renders it.
const uint8_t CJK_WEEKDAY[7][7]={
 {62,34,34,62,34,34,62},     // 日 Sun — narrow character, centred in the cell
 {0,0,0,127,0,0,0},          // 一 Mon
 {0,62,0,0,0,127,0},         // 二 Tue
 {62,0,0,28,0,0,127},        // 三 Wed — strokes graduate short/shorter/long
 {127,85,85,85,87,65,127},   // 四 Thu — frame, two inner strokes, 乚 hooks right
 {62,16,16,62,18,18,127},    // 五 Fri
 {8,127,0,20,20,34,65}       // 六 Sat
};

void glyph(IkeaMatrix::Frame &f,const uint8_t *rows,int width,int height,int x,int y) {
  for(int j=0;j<height;++j)for(int i=0;i<width;++i)
    if(rows[j]&(1<<(width-1-i))) f.drawPixel(x+i,y+j);
}
void tinyText(IkeaMatrix::Frame &f,const char *text,int x,int y) {
  while(*text){char c=*text++;
    if(c>='0'&&c<='9')glyph(f,TINY_DIGITS[c-'0'],3,5,x,y);
    if(c>='A'&&c<='Z')glyph(f,LETTERS[c-'A'],3,5,x,y);
    if(c=='-')for(int i=0;i<3;++i)f.drawPixel(x+i,y+2);
    if(c=='/')for(int i=0;i<5;++i)f.drawPixel(x+2-i/2,y+i);
    x+=4;
  }
}
void line(IkeaMatrix::Frame &f,int x0,int y0,int x1,int y1) {
  int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy;
  while(true){f.drawPixel(x0,y0);if(x0==x1&&y0==y1)break;int e=2*err;
    if(e>=dy){err+=dy;x0+=sx;}if(e<=dx){err+=dx;y0+=sy;}}
}
void eye(IkeaMatrix::Frame &f,int x,int gaze,int opening) {
  if(opening<=1){line(f,x+1,4,x+10,4);f.drawPixel(x,3);f.drawPixel(x+11,3);return;}
  int top=4-opening/2,bottom=4+opening/2;
  line(f,x+2,top,x+9,top);line(f,x+2,bottom,x+9,bottom);
  f.drawPixel(x+1,top+1);f.drawPixel(x+10,top+1);
  f.drawPixel(x+1,bottom-1);f.drawPixel(x+10,bottom-1);
  // Narrow eyelids have no straight side wall. Reversed endpoints used to
  // draw a taller line during the blink, briefly lighting pixels outside it.
  if(top+2<=bottom-2){line(f,x,top+2,x,bottom-2);line(f,x+11,top+2,x+11,bottom-2);}
  for(int yy=top+1;yy<bottom;++yy)for(int xx=0;xx<3;++xx)f.drawPixel(x+4+gaze+xx,yy);
  f.drawPixel(x+4+gaze,top+1,false); // Leave a small highlight in the pupil.
}
void eyes(IkeaMatrix::Frame &f,uint32_t ms) {
  int gaze=int(roundf(2*sinf(ms/750.0f)));
  uint32_t blink=ms%2700;
  int opening=blink<140?max(1,8-int(blink/20)):blink<280?min(8,1+int((blink-140)/20)):8;
  eye(f,6,gaze,opening);eye(f,25,gaze,opening);
}
void scanLines(IkeaMatrix::Frame &f,uint32_t ms) {
  // Scan back and forth in two clean lines, then vertically; do not scatter particles.
  if(ms%7000<4000){
    int step=(ms/70)%82;
    int x=step<=41?step:82-step;
    line(f,x,0,x,8);line(f,41-x,0,41-x,8);
  }else{
    int step=((ms%7000-4000)/150)%16;
    int y=step<=8?step:16-step;
    line(f,0,y,41,y);line(f,0,8-y,41,8-y);
  }
}
void wave(IkeaMatrix::Frame &f,uint32_t ms) {
  for(int x=0;x<42;++x){int y=4+roundf(3*sinf(x*.32f-ms*.004f));
    // Continuous reflected wave instead of rapidly flashing sparse dots.
    f.drawPixel(x,y);f.drawPixel(x,8-y);}
}
void hearts(IkeaMatrix::Frame &f,uint32_t ms) {
  const uint8_t heart[7]={54,127,127,127,62,28,8};
  for(int n=0;n<4;++n){int bob=roundf(sinf(ms*.006f+n));
    glyph(f,heart,7,7,2+n*10,1+bob);}
}
void equalizer(IkeaMatrix::Frame &f,uint32_t ms) {
  // Decorative animation with no microphone input.
  for(int b=0;b<14;++b){int h=1+int(7*(.5f+.5f*sinf(ms*.005f+b*.83f)*cosf(ms*.002f-b)));
    for(int y=8;y>8-h;--y){f.drawPixel(b*3,y);f.drawPixel(b*3+1,y);}
    f.drawPixel(b*3,max(0,7-h));}
}

void catFace(IkeaMatrix::Frame &f,uint32_t ms) {
  int gaze=roundf(sinf(ms*.0025f));
  // Two ears, cat eyes, a nose tip, and alternating raised whiskers.
  line(f,9,3,11,0);line(f,11,0,14,3);
  line(f,27,3,30,0);line(f,30,0,32,3);
  bool blink=(ms%3100)>2850;
  if(blink){line(f,15,5,16,5);line(f,26,5,27,5);}
  else{line(f,15+gaze,5,15+gaze,6);line(f,26+gaze,5,26+gaze,6);}
  f.drawPixel(20,5);f.drawPixel(21,5);f.drawPixel(20,6);f.drawPixel(21,6);
  line(f,18,7,19,8);line(f,19,8,20,7);line(f,21,7,22,8);line(f,22,8,23,7);
  int tilt=(ms/600)%2;
  line(f,4,4+tilt,11,5);line(f,5,8-tilt,11,7);
  line(f,30,5,37,4+tilt);line(f,30,7,36,8-tilt);
}
void sleepyFace(IkeaMatrix::Frame &f,uint32_t ms) {
  for(int x: {7,25}){line(f,x,3,x+3,5);line(f,x+3,5,x+7,3);}
  tinyText(f,"Z",36,roundf(sinf(ms*.003f))+1);
  int width=1+(ms/500)%2;line(f,20-width,7,21+width,7);
}
