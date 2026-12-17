#pragma once
#include "DashboardFont.h"
#include "SmoothText.h"
namespace DashboardText {
inline const DashboardFont::Font& font(int size){return DashboardFont::fonts[size==0?3:size<=1?0:size==2?1:2];}
inline int width(const char*s,int size=1){int w=0;const auto&f=font(size);for(;*s;++s){unsigned c=(unsigned char)*s;if(c<32||c>126)c='?';w+=f.glyphs[c-32].advance;}return w;}
template<class S>void draw(S&d,int x,int y,const char*s,uint16_t color,int size=1,int maxWidth=32767){const auto&f=font(size);int at=0;for(;*s;++s){unsigned c=(unsigned char)*s;if(c<32||c>126)c='?';const auto&g=f.glyphs[c-32];if(at+g.advance>maxWidth)break;if(x+at+g.width<=0){at+=g.advance;continue;}if(x+at>=d.width())break;for(int gy=0;gy<f.height;++gy)for(int gx=0;gx<g.width;++gx){int px=x+at+gx,py=y+gy;if(px<0||py<0||px>=d.width()||py>=d.height()||at+gx>=maxWidth)continue;unsigned k=gy*g.width+gx,a=(f.data[g.offset+k/2]>>((k&1)?0:4))&15;if(a)d.drawPixel(px,py,SmoothText::blend(d.getPixel(px,py),color,a));}at+=g.advance;}}
}
