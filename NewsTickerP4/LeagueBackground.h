#pragma once
#include "HudTheme.h"
#include "LeagueBackgroundAssets.h"
#include <algorithm>
namespace LeagueBackground {
inline int xOrigin(int width){return (width-LeagueBackgroundAssets::Size)/2;}
inline int yOrigin(int height){return (height+58-LeagueBackgroundAssets::Size)/2;}
inline uint16_t themed[6][2][16]{};inline uint32_t cachedRevision=UINT32_MAX;
inline void updatePalette(){if(cachedRevision==Hud::themeRevision)return;cachedRevision=Hud::themeRevision;
 for(int l=0;l<6;++l)for(int panel=0;panel<2;++panel)for(int i=0;i<16;++i){uint16_t old=panel?LeagueBackgroundAssets::images[l].panel[i]:LeagueBackgroundAssets::images[l].background[i];if(Hud::currentTheme==DisplayTheme::Division){themed[l][panel][i]=old;continue;}
  int base=panel?0x2944:0x18c2;int r=std::max(0,int(old>>11)-(base>>11))*8,g=std::max(0,int((old>>5)&63)-((base>>5)&63))*4,b=std::max(0,int(old&31)-(base&31))*8;int alpha=std::min(3,(std::max(r,std::max(g,b))+10)/20);
  themed[l][panel][i]=SmoothText::blend(panel?Hud::PANEL:Hud::BACKGROUND,r>b+g?Hud::SECONDARY:Hud::ORANGE,alpha);
 }
}
inline uint16_t pixel(uint8_t league,int x,int y,bool panel){
 const auto&im=LeagueBackgroundAssets::images[league];unsigned offset=unsigned(y)*LeagueBackgroundAssets::Size+x;
 uint8_t packed=im.pixels[offset/2],index=(offset&1)?packed&15:packed>>4;if(Hud::currentTheme==DisplayTheme::Division)return panel?im.panel[index]:im.background[index];updatePalette();return themed[league][panel?1:0][index];
}
template<class Surface>void paint(Surface&d,uint8_t league,int x,int y,int w,int h,bool panel=false){
 if(Hud::dashboard()||league>=6)return;int left=xOrigin(d.width()),top=yOrigin(d.height());
 int x0=std::max(0,std::max(x,left)),y0=std::max(0,std::max(y,top));
 int x1=std::min(int(d.width()),std::min(x+w,left+LeagueBackgroundAssets::Size)),y1=std::min(int(d.height()),std::min(y+h,top+LeagueBackgroundAssets::Size));
 for(int py=y0;py<y1;++py)for(int px=x0;px<x1;++px)d.drawPixel(px,py,pixel(league,px-left,py-top,panel));
}
template<class Surface>void frame(Surface&d,uint8_t league,int x,int y,int w,int h){
 if(Hud::dashboard()){Hud::frame(d,x,y,w,h);return;}
 d.fillRect(x,y,w,h,Hud::PANEL);paint(d,league,x,y,w,h,true);
 if(Hud::cyber()){CyberGraphics::border(d,x,y,w,h,Hud::LINE,Hud::SECONDARY);return;}
 d.drawFastHLine(x,y,w,Hud::LINE);d.drawFastHLine(x,y+h-1,w,Hud::LINE);d.drawFastVLine(x,y,h,Hud::LINE);d.drawFastVLine(x+w-1,y,h,Hud::LINE);
}
}
