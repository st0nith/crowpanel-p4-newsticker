#pragma once
#include "HudTheme.h"
#include <algorithm>
#include <cstdio>
namespace FourNewsView {
constexpr int Rows=4,TickerHeight=44,GlyphWidth=19,FontSize=2;
inline int span(int height){return (height-238)/Rows;}
inline int sourceY(int height,int row){return 120+row*span(height);}
inline int tickerY(int height,int row){return sourceY(height,row)+30+std::max(0,(span(height)-90)/2);}
template<class Surface>void begin(Surface&d){Hud::base(d);d.drawFastHLine(24,d.height()-78,d.width()-48,Hud::LINE);}
template<class Surface>void header(Surface&d,int row,const char*source,const char*channel){
 int top=sourceY(d.height(),row),y=tickerY(d.height(),row);d.fillRect(24,top,d.width()-48,28,Hud::BACKGROUND);
 char number[4];snprintf(number,sizeof(number),"%02d",row+1);if(Hud::dashboard())DashboardUI::button(d,24,top+1,36,26,true);else d.fillRect(24,top+1,36,26,Hud::ORANGE);if(Hud::dashboard())DashboardText::inBox(d,24,top+1,36,26,number,Hud::ON_ACCENT,1,true);else Hud::text(d,30,top+1,number,Hud::ON_ACCENT);
 if(Hud::cyber()){d.fillRect(62,top+1,d.width()-202,2,Hud::SECONDARY);CyberGraphics::barcode(d,d.width()-172,top+7,36,12,Hud::SECONDARY);}
 if(Hud::dashboard()){DashboardText::inBox(d,72,top,d.width()-220,28,source,Hud::TEXT);DashboardText::inBox(d,d.width()-114,top,90,28,channel,Hud::MUTED);}else{Hud::fitText(d,72,top,d.width()-220,source,Hud::TEXT);Hud::text(d,d.width()-114,top,channel,Hud::MUTED);}
 Hud::frame(d,24,y-2,d.width()-48,TickerHeight+4);if(!Hud::dashboard())for(int i=0;i<4;++i)d.fillRect(16,y+2+i*11,5,7,Hud::ORANGE);
}
template<class Surface>void progress(Surface&d,int row,int value){int width=d.width()-48;value=std::max(0,std::min(value,width));int y=tickerY(d.height(),row)+TickerHeight+4;d.fillRect(24,y,width,3,Hud::LINE);if(value)d.fillRect(24,y,value,3,Hud::ORANGE);}
template<class Surface>void meta(Surface&d,uint32_t active,const char*total){int y=d.height()-118;d.fillRect(24,y,d.width()-48,30,Hud::BACKGROUND);Hud::text(d,32,y,"4 FEEDS",Hud::MUTED);for(int i=0;i<8;++i)d.fillRect(130+i*16,y+7,10,12,active&(1UL<<i)?Hud::ORANGE:Hud::LINE);Hud::fitText(d,d.width()-260,y,228,total,Hud::MUTED);}
}
