#pragma once
#include <cstddef>
#include <cstdint>
namespace TickerMotion {
constexpr int32_t glyphWidth=29, endGap=60;
struct Window {size_t first,count;int16_t x;};
inline Window visible(int32_t x,size_t length,int16_t width,int32_t glyph=glyphWidth) {
  if(width<=0 || x>=width)return {0,0,0};
  size_t first=x<0?size_t(-int64_t(x)/glyph):0;
  if(first>=length)return {length,0,0};
  int32_t local=x+int32_t(first*glyph);
  size_t count=size_t((width-local+glyph-1)/glyph);
  if(count>length-first)count=length-first;
  return {first,count,int16_t(local)};
}
inline int32_t textWidth(size_t length,int32_t glyph=glyphWidth) {return int32_t(length)*glyph;}
inline bool finished(int32_t x,size_t length,int32_t glyph=glyphWidth){return x < -textWidth(length,glyph)-endGap;}
inline int progress(int32_t x,size_t length,int width,int barWidth,int32_t glyph=glyphWidth) {
  int64_t extent=int64_t(textWidth(length,glyph))+width+endGap;
  int64_t value=extent>0?(int64_t(width)-x)*barWidth/extent:0;
  return int(value<0?0:value>barWidth?barWidth:value);
}
}
