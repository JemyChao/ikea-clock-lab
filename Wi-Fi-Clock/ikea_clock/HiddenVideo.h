#pragma once
#include "HiddenVideoData.h"
#include "IkeaMatrixMap.h"
namespace HiddenVideo {
constexpr uint32_t DURATION_MS=(HiddenVideoData::COUNT*1000u+HiddenVideoData::FPS-1)/HiddenVideoData::FPS;
constexpr uint32_t frameAt(uint32_t age){uint32_t n=uint64_t(age)*HiddenVideoData::FPS/1000;return n<HiddenVideoData::COUNT?n:HiddenVideoData::COUNT-1;}
// Read frames directly from flash without video decoding, large RAM buffers, or network waits.
void render(IkeaMatrix::Frame &f,uint32_t age){
 const uint8_t *data=HiddenVideoData::FRAMES[frameAt(age)];
 for(int y=0;y<9;y++)for(int x=0;x<42;x++){
  int bit=y*42+x;
  f.drawPixel(x,y,(pgm_read_byte(data+bit/8)>>(bit%8))&1);
 }
}
}
