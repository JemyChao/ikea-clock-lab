#pragma once
#include <stdint.h>
#include <string.h>

// Coordinates follow the clock's normal mounting orientation; rotate180 flips the panel.
namespace IkeaMatrix {
inline bool rotate180=true;
constexpr uint8_t WIDTH = 42;
constexpr uint8_t HEIGHT = 9;
struct Address { uint8_t chip; uint8_t index; };
enum Indicator : uint8_t { LEFT_TOP, LEFT_MIDDLE, LEFT_BOTTOM, RIGHT_TOP, RIGHT_BOTTOM };
constexpr Address INDICATORS[5] = {{1,127}, {2,126}, {1,126}, {0,127}, {0,126}};

inline bool pixelAddress(int x, int y, Address &out) {
  if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return false;
  if(rotate180){x=WIDTH-1-x;y=HEIGHT-1-y;}
  const int localX = x % 14;
  out.chip = 2 - x / 14; // chip 0=U1、1=U2、2=U4
  out.index = localX < 6 ? 125 - 6*y - localX : 71 - 8*y - (localX-6);
  return true;
}

class Frame {
public:
  uint8_t ram[3][16] = {};
  void clear() { memset(ram, 0, sizeof(ram)); }
  void set(Address address, bool on = true) {
    if (address.chip >= 3 || address.index >= 128) return;
    uint8_t &value = ram[address.chip][address.index / 8];
    const uint8_t mask = uint8_t(1U << (address.index % 8));
    if (on) value |= mask; else value &= uint8_t(~mask);
  }
  void drawPixel(int x, int y, bool on = true) {
    Address address;
    if (pixelAddress(x, y, address)) set(address, on);
  }
  bool getPixel(int x,int y) const {
    Address address;
    return pixelAddress(x,y,address) && (ram[address.chip][address.index/8] & (1U << (address.index%8)));
  }
  void setIndicator(Indicator indicator, bool on = true) {
    if (uint8_t(indicator) < 5) set(INDICATORS[uint8_t(indicator)], on);
  }
};
} // namespace IkeaMatrix
