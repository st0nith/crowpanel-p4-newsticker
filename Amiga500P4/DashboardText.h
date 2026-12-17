#pragma once
#include "DashboardFont.h"
#include "DashboardMetrics.h"
#include <cstring>
#include "SmoothText.h"
namespace DashboardText {
inline int index(int size){return size==0?3:size<=1?0:size==2?1:2;}
inline const DashboardFont::Font& font(int size){return DashboardFont::fonts[index(size)];}
inline int width(const char*s,int size=1){int w=0;const auto&f=font(size);for(;*s;++s){unsigned c=(unsigned char)*s;if(c<32||c>126)c='?';w+=f.glyphs[c-32].advance;}return w;}
template<class S>void draw(S&d,int x,int y,const char*s,uint16_t color,int size=1,int maxWidth=32767){const auto&f=font(size);int at=0;for(;*s;++s){unsigned c=(unsigned char)*s;if(c<32||c>126)c='?';const auto&g=f.glyphs[c-32];if(at+g.advance>maxWidth)break;if(x+at+g.width<=0){at+=g.advance;continue;}if(x+at>=d.width())break;for(int gy=0;gy<f.height;++gy)for(int gx=0;gx<g.width;++gx){int px=x+at+gx,py=y+gy;if(px<0||py<0||px>=d.width()||py>=d.height()||at+gx>=maxWidth)continue;unsigned k=gy*g.width+gx,a=(f.data[g.offset+k/2]>>((k&1)?0:4))&15;if(a)d.drawPixel(px,py,SmoothText::blend(d.getPixel(px,py),color,a));}at+=g.advance;}}

struct Bounds{int top=255,bottom=-1,advance=0;int height()const{return bottom>=top?bottom-top+1:0;}};
inline Bounds bounds(const char*s,int size=1,int maxWidth=32767){Bounds b;const auto&f=font(size);for(;*s;++s){unsigned c=(unsigned char)*s;if(c<32||c>126)c='?';const auto&g=f.glyphs[c-32];if(b.advance+g.advance>maxWidth)break;b.advance+=g.advance;auto ink=DashboardMetrics::glyphs[index(size)][c-32];if(ink.top!=255){if(ink.top<b.top)b.top=ink.top;if(ink.bottom>b.bottom)b.bottom=ink.bottom;}}if(!b.height())b.top=0;return b;}
inline int centerY(int y,int h,const char*s,int size=1,int maxWidth=32767){auto b=bounds(s,size,maxWidth);return y+(h-b.height())/2-b.top;}
template<class S>void inBox(S&d,int x,int y,int w,int h,const char*s,uint16_t color,int size=1,bool centered=false){auto b=bounds(s,size,w);draw(d,centered?x+(w-b.advance)/2:x,y+(h-b.height())/2-b.top,s,color,size,w);}
struct Lines{char text[2][160]{};int count=0;};
inline Lines wrap(const char*s,int w,int size){Lines out;size_t pos=0,n=strlen(s);while(pos<n&&out.count<2){size_t end=pos;char probe[160];while(end<n&&end-pos<159){memcpy(probe,s+pos,end-pos+1);probe[end-pos+1]=0;if(width(probe,size)>w)break;++end;}if(end==pos)break;if(end<n){size_t split=end;while(split>pos&&s[split]!=' ')--split;if(split>pos)end=split;}auto*line=out.text[out.count++];memcpy(line,s+pos,end-pos);line[end-pos]=0;pos=end;while(pos<n&&s[pos]==' ')++pos;}return out;}
inline int blockHeight(const Lines&l,int size){if(!l.count)return 0;auto first=bounds(l.text[0],size),last=bounds(l.text[l.count-1],size);return (l.count-1)*font(size).height+last.bottom-first.top+1;}
template<class S>void block(S&d,int x,int inkY,int w,const Lines&l,uint16_t color,int size){if(!l.count)return;int top=bounds(l.text[0],size).top;for(int row=0;row<l.count;++row)draw(d,x,inkY-top+row*font(size).height,l.text[row],color,size,w);}
template<class S>void wrappedInBox(S&d,int x,int y,int w,int h,const char*s,uint16_t color,int size){auto l=wrap(s,w,size);block(d,x,y+(h-blockHeight(l,size))/2,w,l,color,size);}
inline int pairY(int y,int h,const char*first,int firstSize,const char*second,int secondSize,int delta,int w){auto a=bounds(first,firstSize,w),b=bounds(second,secondSize,w);int height=delta+b.bottom-a.top+1;return y+(h-height)/2-a.top;}
}
