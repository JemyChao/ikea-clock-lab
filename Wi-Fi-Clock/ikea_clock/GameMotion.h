#pragma once
#include <stdint.h>
// Pure deterministic geometry: frame-rate independent, no retained drawing state.
namespace GameMotion {
struct Dino {int obstacle,jump;};
constexpr Dino dino(uint32_t ms){int t=ms%4000;int jump=t<=2080||t>=3520?0:t<2400?(3*(t-2080)+319)/320:t<=3040?3:(3*(3520-t)+479)/480;return {43-t/80,jump};}
struct Bricks {int x,y,paddle,hits,targetX,targetY;bool complete;};
constexpr int HALF_SHOT=1000,SHOT=2*HALF_SHOT,BRICK_CYCLE=16*SHOT+800;
constexpr int target(int shot){return 2+5*(shot<8?shot:15-shot);}
constexpr int landing(int shot){return shot>=15?2:(target(shot)+target(shot+1))/2;}
constexpr int lerp(int a,int b,int n){return a+(b-a)*n/HALF_SHOT;}
// Each hit moves 0-3 columns and 5-7 rows; the angle stays within 45 degrees of vertical.
constexpr Bricks bricks(uint32_t ms){int t=ms%BRICK_CYCLE;if(t>=16*SHOT)return {2,7,2,16,2,0,true};int shot=t/SHOT,p=t%SHOT,tx=target(shot),ty=shot<8?2:0,start=shot?landing(shot-1):0,end=landing(shot);bool hit=p>=HALF_SHOT;int q=hit?p-HALF_SHOT:p;int x=hit?lerp(tx,end,q):lerp(start,tx,q);return {x,hit?ty+((7-ty)*q+HALF_SHOT-1)/HALF_SHOT:7-(7-ty)*q/HALF_SHOT,hit?lerp(start,end,q):start,shot+int(hit),tx,ty,false};}
constexpr bool alive(int row,int col,int hits){return (row==1?col:15-col)>=hits;}
constexpr bool validateDino(){for(int t=0;t<4000;t++){auto d=dino(t);if(d.jump<0||d.jump>3)return false;if(d.obstacle<=13&&d.obstacle+1>=7&&7-d.jump>=5)return false;}return true;}
constexpr bool validateBricks(){for(int t=0;t<16*SHOT;t+=10){auto b=bricks(t);if(b.x<0||b.x>41||b.y<0||b.y>7)return false;for(int row=0;row<2;row++)for(int col=0;col<8;col++)if(alive(row,col,b.hits)&&b.y==row*2&&b.x>=col*5+1&&b.x<=col*5+3)return false;if(t%SHOT==HALF_SHOT&&(b.x!=b.targetX||b.y!=b.targetY||b.hits!=t/SHOT+1))return false;if(t%SHOT==0&&(b.x<b.paddle-2||b.x>b.paddle+3))return false;}return true;}
static_assert(validateDino(),"Dinosaur must clear every obstacle without clipping");
static_assert(validateBricks(),"Ball contact must remove its brick and return to paddle");
}
