#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
namespace FrameUpdates {
constexpr int Width=1024,Height=600;
struct Result {size_t first=Width*Height,last=0,pixels=0;};
// Track physical scanlines. The display sees final rows only, never drawing clears.
class Rows {
 uint16_t left[Height],right[Height];bool pending=false;
public:
 Rows(){for(int y=0;y<Height;++y){left[y]=Width;right[y]=0;}}
 void pixel(int x,int y){pending=true;left[y]=std::min(int(left[y]),x);right[y]=std::max(int(right[y]),x+1);}
 void mark(int x,int y,int w,int h){int x0=std::max(0,x),x1=std::min(Width,x+w),y0=std::max(0,y),y1=std::min(Height,y+h);if(x1<=x0||y1<=y0)return;pending=true;for(int row=y0;row<y1;++row){left[row]=std::min(int(left[row]),x0);right[row]=std::max(int(right[row]),x1);}}
 Result commit(uint16_t* scanout,const uint16_t* drawing){
  Result result;if(!pending||!scanout||!drawing)return result;pending=false;
  for(int y=0;y<Height;++y){int l=left[y],r=right[y];left[y]=Width;right[y]=0;if(r<=l)continue;
   size_t start=size_t(y)*Width+l,count=r-l;
   if(std::memcmp(scanout+start,drawing+start,count*2)==0)continue;
   std::memcpy(scanout+start,drawing+start,count*2);result.first=std::min(result.first,start);result.last=start+count;result.pixels+=count;
  }return result;
 }
};
}
