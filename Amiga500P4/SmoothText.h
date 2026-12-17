#pragma once
#include "SmoothFont.h"
namespace SmoothText {
inline const SmoothFont::Font& font(int size){return SmoothFont::fonts[size<1?0:size>4?3:size-1];}
inline uint16_t blend(uint16_t bg,uint16_t fg,int alpha){
  int inv=15-alpha;
  int r=(((fg>>11)&31)*alpha+((bg>>11)&31)*inv+7)/15;
  int g=(((fg>>5)&63)*alpha+((bg>>5)&63)*inv+7)/15;
  int b=((fg&31)*alpha+(bg&31)*inv+7)/15;
  return uint16_t((r<<11)|(g<<5)|b);
}
template<class Surface>
void draw(Surface& d,int x,int y,const char* text,uint16_t color,int size=1,int maxWidth=-1){
  const auto& f=font(size);int origin=x,right=maxWidth>=0?x+maxWidth:d.width();
  for(const unsigned char* p=(const unsigned char*)text;*p;++p,x+=f.advance){
    if(x>=right||x>=d.width())break;
    if(x+f.advance<=0)continue;
    if(maxWidth>=0 && x+f.advance>origin+maxWidth)break;
    unsigned c=*p<32||*p>126?'?':*p;
    const uint8_t* bits=f.data+(c-32)*f.stride;
    for(int row=0;row<f.height;++row){int py=y+row;if(py<0||py>=d.height())continue;
      for(int col=0;col<f.advance;++col){int px=x+col;if(px<0||px>=d.width()||px>=right)continue;
        unsigned n=row*f.advance+col;int a=(bits[n/2]>>((n&1)?0:4))&15;
        if(a)d.drawPixel(px,py,a==15?color:blend(d.getPixel(px,py),color,a));
      }
    }
  }
}
}
