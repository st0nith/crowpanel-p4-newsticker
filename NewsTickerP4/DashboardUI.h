#pragma once
#include <algorithm>
#include <cmath>
#include "SmoothText.h"
#include "DisplayTheme.h"
namespace DashboardUI {
// Scanline rounded geometry: no framebuffer allocation, clipped on all edges.
template<class S>void round(S&d,int x,int y,int w,int h,int radius,uint16_t color){if(w<=0||h<=0)return;int r=std::min(radius,std::min(w,h)/2);for(int row=0;row<h;++row){int inset=0;if(row<r||row>=h-r){float dy=row<r?r-row-.5f:row-(h-r)+.5f;inset=int(std::ceil(r-std::sqrt(std::max(0.f,float(r*r)-dy*dy))));}int left=std::max(0,x+inset),right=std::min(int(d.width()),x+w-inset);if(y+row>=0&&y+row<d.height()&&right>left)d.drawFastHLine(left,y+row,right-left,color);}}
template<class S>void card(S&d,int x,int y,int w,int h,bool accent=false){auto p=DisplayTheme::dashboard;int r=std::min(22,h/3);round(d,x,y,w,h,r,p.line);round(d,x+1,y+1,w-2,h-2,r-1,p.panel);if(h<64)return;for(int row=1;row<h-1;++row){int inset=1;if(row<r||row>=h-r){float dy=row<r?r-row-.5f:row-(h-r)+.5f;inset=std::max(1,int(std::ceil(r-std::sqrt(std::max(0.f,float(r*r)-dy*dy))))+1);}int scale=accent?110:65,a=scale*row/h;int left=std::max(0,x+inset),right=std::min(int(d.width()),x+w-inset);if(y+row<0||y+row>=d.height())continue;for(int px=left;px<right;++px){uint32_t noise=uint32_t(px+row*1024)*747796405u+2891336453u;noise=((noise>>((noise>>28)+4))^noise)*277803737u;int jitter=int(((noise>>22)^noise)&31)-15;int v=std::max(0,std::min(255,a+jitter));int red=12+(112-12)*v/255,green=21+(40-21)*v/255,blue=38+(108-38)*v/255;d.drawPixel(px,y+row,DisplayTheme::rgb(red,green,blue));}}}

template<class S>void button(S&d,int x,int y,int w,int h,bool primary=false){auto p=DisplayTheme::dashboard;if(primary){round(d,x,y,w,h,h/2,p.primary);if(w>h+8)round(d,x+h/2,y+2,w-h,2,1,DisplayTheme::rgb(174,249,251));}else{round(d,x,y,w,h,h/2,p.line);round(d,x+1,y+1,w-2,h-2,h/2-1,p.panel);}}
template<class S>void background(S&d){d.fillScreen(DisplayTheme::dashboard.background);}
}
