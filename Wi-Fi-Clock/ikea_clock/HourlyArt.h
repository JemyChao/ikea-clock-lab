#pragma once
#include "PetArt.h"
namespace HourlyArt {
constexpr int COUNT=10;
void render(IkeaMatrix::Frame &f,int style,uint32_t t,float phase){
 if(style==0){int x=15+int(roundf(sinf(t*.012f))),lift=phase>.28f?min(5,int((phase-.28f)*30)):0;line(f,x,3,x,8);line(f,x+12,3,x+12,8);line(f,x,8,x+12,8);line(f,x,3,x+12,3);line(f,x+6,3,x+6,8);line(f,x-1,2-lift,x+13,2-lift);line(f,x+3,0-lift,x+6,2-lift);line(f,x+9,0-lift,x+6,2-lift);if(lift>0){PetArt::star(f,5,4,1);PetArt::star(f,36,4,2);}}
 else if(style==1){if(phase<.3f){const uint8_t bomb[]={62,127,119,127,62};glyph(f,bomb,7,5,14,4);line(f,17,3,17,1);int tip=29-int(phase*25);line(f,17,1,tip,1);PetArt::star(f,tip,1,(t/180)%2?1:2);}else{int r=1+int((phase-.3f)*100);for(int a=0;a<12;a++){float angle=a*3.14159f/6;f.drawPixel(21+int(r*cosf(angle)),4+int(r*.35f*sinf(angle)));}}}
 else if(style==2){catFace(f,t);if(phase>.3f){PetArt::star(f,3,3,1);PetArt::star(f,39,3,1);}}
 else if(style==3)PetArt::gamePong(f,t);
 else if(style==4){hearts(f,t);}
 else if(style==5){for(int i=0;i<3;i++){float p=fmodf(t*.0007f+i*.33f,1.f);int x=7+i*14,y=8-int(p*8);if(p<.45f){line(f,x,y,x,y+2);f.drawPixel(x-1,y+2);f.drawPixel(x+1,y+2);}else{int r=1+int((p-.45f)*6);PetArt::star(f,x,3,r);if(r>2){f.drawPixel(x-r,3-r/2);f.drawPixel(x+r,3+r/2);}}}}
 else if(style==6){const uint8_t bell[]={8,28,34,34,34,65,127,0,8};int shift=int(roundf(sinf(t*.012f)));glyph(f,bell,7,9,17+shift,0);if((t/180)%2){line(f,11,2,10,5);line(f,30,2,31,5);f.drawPixel(7,4);f.drawPixel(34,4);}}
 else if(style==7){int x=int(t/70%58)-8;const uint8_t ship[]={8,28,28,62,62,127,85};for(int y=0;y<7;y++)for(int col=0;col<7;col++)if(ship[y]&(1<<(6-col)))f.drawPixel(x+6-y,1+col);line(f,x-1,4,x-2-int(t/100%3),4);PetArt::star(f,28,2,1);PetArt::star(f,37,6,1);}
 else if(style==8){for(int c=7;c<42;c+=14){int r=1+int((t/140+c/14)%6);line(f,c-r,4,c,4-r);line(f,c,4-r,c+r,4);line(f,c+r,4,c,4+r);line(f,c,4+r,c-r,4);}}
 else if(style==9){for(int c=7;c<42;c+=14){float a=t*.002f+c*.08f;int px[4],py[4];for(int k=0;k<4;k++){float angle=a+k*1.5707963f;px[k]=c+int(roundf(4*cosf(angle)));py[k]=4+int(roundf(4*sinf(angle)));}for(int k=0;k<4;k++)line(f,px[k],py[k],px[(k+1)%4],py[(k+1)%4]);}}
}
// Representative frames are rendered by exactly the same routines as the display.
void thumbnail(IkeaMatrix::Frame &f,int style){const uint32_t t[]={400,700,1200,850,500,900,130,1680,420,620};render(f,style,t[style],style==0?.38f:style==1?.15f:.36f);}
}
