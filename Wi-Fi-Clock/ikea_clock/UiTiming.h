#pragma once
#include <stdint.h>
namespace UiTiming {
// The input handler may timestamp a key after the caller sampled its frame time.
// A slightly future timestamp must never count as an expired timeout.
constexpr bool expired(uint32_t now,uint32_t since,uint32_t wait){return int32_t(now-since)>=int32_t(wait);}
static_assert(!expired(1000,1002,2400),"Fresh physical key must not expire");
static_assert(!expired(1000,1002,30000),"Fresh edit must not expire");
static_assert(!expired(3399,1000,2400)&&expired(3400,1000,2400));
static_assert(!expired(50,0xfffffff0U,67)&&expired(51,0xfffffff0U,67),"Wrap-safe timeout");
constexpr uint32_t HOLD=1200;
constexpr int distance(int width){return width>42?width-42:0;}
constexpr uint32_t duration(int width,int step){return 2*HOLD+uint32_t(distance(width))*step;}
constexpr int offsetOnce(int width,int step,uint32_t age){return age<HOLD?0:((age-HOLD)/step>=uint32_t(distance(width))?distance(width):int((age-HOLD)/step));}
constexpr int offset(int width,int step,uint32_t age){return age%duration(width,step)<HOLD?0:((age%duration(width,step)-HOLD)/step>=uint32_t(distance(width))?distance(width):int((age%duration(width,step)-HOLD)/step));}
static_assert(offset(80,90,0)==0&&offset(80,90,1199)==0&&offset(80,90,1290)==1);
static_assert(offset(80,90,4620)==38&&offset(80,90,5819)==38&&offset(80,90,5820)==0);
static_assert(offset(20,90,9999)==0);
}
