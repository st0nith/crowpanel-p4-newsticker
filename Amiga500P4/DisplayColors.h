#pragma once
#include <stdint.h>
namespace DisplayColors {
// Match each driver's rotation bits and toggle only the RGB/BGR bit (0x08).
// Address offsets and logical dimensions are still handled by setRotation().
inline uint8_t madctl(bool st7789,uint8_t rotation,bool swapRedBlue) {
  const uint8_t st[]={0xc0,0xa0,0x00,0x60};
  const uint8_t ili[]={0x48,0x28,0x88,0xe8};
  return (st7789?st[rotation&3]:ili[rotation&3])^(swapRedBlue?0x08:0x00);
}
}
