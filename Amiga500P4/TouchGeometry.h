#pragma once
#include <cstdint>
namespace TouchGeometry {
struct Point{int x,y;};
inline Point logical(int x,int y,uint8_t rotation){switch(rotation&3){case 0:return {y,1023-x};case 2:return {599-y,x};case 3:return {1023-x,599-y};default:return {x,y};}}
}
