#pragma once
#include <cstring>
#include <algorithm>
#include "P4Geometry.h"
namespace RGB565Blit {
template<bool Invert,bool Swap>inline void row(uint16_t*dst,int stride,const uint16_t*src,int count){
 if(!Invert&&!Swap&&stride==1){std::memcpy(dst,src,size_t(count)*2);return;}
 for(int i=0;i<count;++i){uint16_t c=src[i];if(Swap)c=(c&0x07e0)|((c&31)<<11)|((c>>11)&31);if(Invert)c=uint16_t(~c);*dst=c;if(i+1<count)dst+=stride;}
}
inline P4Geometry::Rect draw(uint16_t*pixels,int width,int height,uint8_t rotation,bool invert,bool swap,int x,int y,const uint16_t*src,int w,int h){
 if(!pixels||!src||w<=0||h<=0)return {0,0,0,0};
 int left=std::max(0,-x),top=std::max(0,-y),right=std::min(w,width-x),bottom=std::min(h,height-y);
 if(left>=right||top>=bottom)return {0,0,0,0};
 int stride=rotation%4==0?1024:rotation%4==2?-1024:rotation%4==3?-1:1;
 for(int r=top;r<bottom;++r){auto p=P4Geometry::physical(x+left,y+r,1,1,rotation);auto*dst=pixels+p.y*1024+p.x;const auto*data=src+r*w+left;int n=right-left;
  if(invert){if(swap)row<true,true>(dst,stride,data,n);else row<true,false>(dst,stride,data,n);}
  else{if(swap)row<false,true>(dst,stride,data,n);else row<false,false>(dst,stride,data,n);}
 }
 return P4Geometry::physical(x+left,y+top,right-left,bottom-top,rotation);
}
}
