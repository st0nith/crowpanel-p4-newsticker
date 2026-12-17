#pragma once
#include <cstdint>
namespace P4Geometry {
constexpr int Width=1024,Height=600,Scale=1;
struct Rect{int x,y,w,h;};
inline Rect physical(int x,int y,int w,int h,uint8_t rotation){
  switch(rotation&3){
    case 0:return {Width-Scale*(y+h),Scale*x,Scale*h,Scale*w};
    case 2:return {Scale*y,Height-Scale*(x+w),Scale*h,Scale*w};
    case 3:return {Width-Scale*(x+w),Height-Scale*(y+h),Scale*w,Scale*h};
    default:return {Scale*x,Scale*y,Scale*w,Scale*h};
  }
}
}
