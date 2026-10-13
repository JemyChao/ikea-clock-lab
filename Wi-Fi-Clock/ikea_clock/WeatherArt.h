#pragma once
#include "EnglishFont.h"
namespace WeatherArt {
void pixels(IkeaMatrix::Frame &f,const uint16_t *rows,int x=0){for(int y=0;y<9;y++)for(int k=0;k<9;k++)if(rows[y]&(1<<(8-k)))f.drawPixel(x+k,y);}
void icon(IkeaMatrix::Frame &f,int code,bool day,uint32_t age){
 const uint16_t sun[]={16,146,56,124,254,124,56,146,16},moon[]={28,56,112,96,96,96,112,56,28},cloud[]={0,56,68,198,257,257,254,0,0},rain[]={56,68,198,257,254,0,68,136,34},snow[]={56,68,198,257,254,0,146,56,146},storm[]={56,68,198,257,254,16,32,120,16},fog[]={0,56,68,198,254,0,511,0,254};
 const uint16_t *p=cloud;if(code==0||code==1)p=day?sun:moon;else if(code==45||code==48)p=fog;else if(code>=95)p=storm;else if((code>=71&&code<=77)||code==85||code==86)p=snow;else if(code>=51&&code<=82)p=rain;pixels(f,p);
 if(p==rain&&((age/450)%2)){for(int x=0;x<9;x++)for(int y=6;y<9;y++)f.drawPixel(x,y,false);f.drawPixel(1,6);f.drawPixel(4,7);f.drawPixel(7,8);}
}
void detailIcon(IkeaMatrix::Frame &f,int kind){
 const uint16_t drop[]={16,16,56,56,124,254,254,124,56},heart[]={0,108,254,254,124,56,16,0,0},wind[]={0,12,2,254,0,508,256,96,0},rain[]={56,68,198,257,254,0,68,136,34};pixels(f,kind==1?heart:kind==2?drop:kind==3?wind:rain);
}
void value(IkeaMatrix::Frame &f,const char *s){
 char number[20];strlcpy(number,s,sizeof(number));char *degree=strstr(number,"°");if(degree)*degree=0;
 int w=English::width(number),x=11+max(0,(31-w-7)/2);
 if(w+7<=31){English::text(f,number,x);x+=w+1;}else{for(const char *p=number;*p;p++){if(*p=='.'){f.drawPixel(x,7);x+=2;}else{char one[]={*p,0};tinyText(f,one,x,2);x+=4;}}}
 const uint8_t c[]={3,4,4,4,3};f.drawPixel(x,1);f.drawPixel(x+1,1);f.drawPixel(x,2);f.drawPixel(x+1,2);glyph(f,c,3,5,x+3,3);
}
}
