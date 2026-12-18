#pragma once
#include <stdint.h>
#include <math.h>
#include "SmoothText.h"
#include "DisplayTheme.h"
#include "CyberGraphics.h"
#include "DashboardText.h"
#include "DashboardUI.h"
namespace Hud {
inline uint8_t currentTheme=DisplayTheme::Division;inline uint32_t themeRevision=0;
inline uint16_t BACKGROUND=0x18c2,PANEL=0x2944,LINE=0x5acb,ORANGE=0xfc40,TEXT=0xef5b,MUTED=0xad34,SECONDARY=0xfc40,ON_ACCENT=0xef5b;
inline bool dashboard(){return currentTheme==DisplayTheme::Dashboard;}
inline bool cyber(){return currentTheme==DisplayTheme::Cyberpunk;}
inline bool blade(){return currentTheme==DisplayTheme::BladeRunner;}
inline bool esper(){return currentTheme==DisplayTheme::Esper;}
inline void applyTheme(uint8_t id){currentTheme=DisplayTheme::normalized(id);const auto&p=DisplayTheme::palette(currentTheme);BACKGROUND=p.background;PANEL=p.panel;LINE=p.line;ORANGE=p.primary;TEXT=p.text;MUTED=p.muted;SECONDARY=p.secondary;ON_ACCENT=p.onAccent;++themeRevision;}
// Logos remain in their brand colors; only their original warm matte is rebased.
inline uint16_t logoPixel(uint16_t c,unsigned alpha){
 if(currentTheme==DisplayTheme::Division||alpha>=15)return c;
 int old[]={5,10,4},now[]={int(PANEL>>11),int((PANEL>>5)&63),int(PANEL&31)},v[]={int(c>>11),int((c>>5)&63),int(c&31)};
 for(int k=0;k<3;++k){v[k]+=(now[k]-old[k])*int(15-alpha)/15;int max=k==1?63:31;if(v[k]<0)v[k]=0;if(v[k]>max)v[k]=max;}
 return uint16_t(v[0]<<11|v[1]<<5|v[2]);
}
template<class Surface>void logoBitmap(Surface&d,int x,int y,const uint16_t*pixels,const uint8_t*alpha,int size){if(currentTheme==DisplayTheme::Division){d.drawRGBBitmap(x,y,pixels,size,size);return;}for(int row=0;row<size;++row)for(int col=0;col<size;++col){unsigned n=row*size+col,a=(alpha[n/2]>>((n&1)?0:4))&15;d.drawPixel(x+col,y+row,logoPixel(pixels[n],a));}}
constexpr int TICKER_X=32,TICKER_HEIGHT=84,MARGIN=32;
inline int tickerY(int height){return height/2-14;}
template<class Surface>
void text(Surface& d,int x,int y,const char* value,uint16_t color=TEXT,int size=1){if(dashboard())DashboardText::draw(d,x,y,value,color,size);else SmoothText::draw(d,x,y,value,color,size);}
template<class Surface>
void fitText(Surface& d,int x,int y,int width,const char* value,uint16_t color=TEXT,int size=1){if(dashboard())DashboardText::draw(d,x,y,value,color,size,width);else SmoothText::draw(d,x,y,value,color,size,width);}
template<class Surface>
void ring(Surface& d,int cx,int cy,int radius,uint16_t color){
  for(int y=-radius-2;y<=radius+2;++y)for(int x=-radius-2;x<=radius+2;++x){
    float distance=fabsf(sqrtf(float(x*x+y*y))-radius);
    int a=int((1.5f-distance)*15);if(a>15)a=15;
    if(a>0&&cx+x>=0&&cy+y>=0&&cx+x<d.width()&&cy+y<d.height())d.drawPixel(cx+x,cy+y,SmoothText::blend(d.getPixel(cx+x,cy+y),color,a));
  }
}
template<class Surface>
void segments(Surface& d,int x,int y,int width,int count,int filled,uint16_t color=TEXT){
  if(dashboard()){DashboardUI::round(d,x,y,width,7,3,LINE);if(filled>0)DashboardUI::round(d,x,y,width*filled/count,7,3,color);return;}
  int gap=4,cell=(width-gap*(count-1))/count;
  for(int i=0;i<count;++i){d.fillRect(x+i*(cell+gap),y,cell,9,i<filled?color:LINE);if(blade())d.fillRect(x+i*(cell+gap),y+3,cell,3,BACKGROUND);}
}
template<class Surface>
void frame(Surface& d,int x,int y,int w,int h){
  if(dashboard()){DashboardUI::card(d,x,y,w,h);return;}
  d.fillRect(x,y,w,h,PANEL);
  if(esper()){d.drawFastHLine(x,y,w,LINE);d.drawFastHLine(x,y+h-1,w,LINE);d.drawFastVLine(x,y,h,LINE);d.drawFastVLine(x+w-1,y,h,LINE);
    d.fillRect(x,y,12,2,ORANGE);d.fillRect(x,y,2,12,ORANGE);d.fillRect(x+w-12,y,12,2,ORANGE);d.fillRect(x+w-2,y,2,12,ORANGE);
    d.fillRect(x,y+h-2,12,2,ORANGE);d.fillRect(x,y+h-12,2,12,ORANGE);d.fillRect(x+w-12,y+h-2,12,2,ORANGE);d.fillRect(x+w-2,y+h-12,2,12,ORANGE);return;}
  if(cyber()){CyberGraphics::border(d,x,y,w,h,LINE,SECONDARY);return;}
  d.drawFastHLine(x,y,w,LINE);d.drawFastHLine(x,y+h-1,w,LINE);
  d.drawFastVLine(x,y,h,LINE);d.drawFastVLine(x+w-1,y,h,LINE);
  if(blade()){d.drawFastHLine(x+2,y+2,w-4,SmoothText::blend(PANEL,ORANGE,4));d.drawFastHLine(x+w-22,y+h-3,18,SECONDARY);}
}
template<class Surface>
void mark(Surface& d,int x,int y){
  if(dashboard()){DashboardUI::button(d,x-24,y-24,48,48,true);DashboardText::inBox(d,x-24,y-24,48,48,"+",ON_ACCENT,3,true);return;}
  if(esper()){ring(d,x,y,23,ORANGE);ring(d,x,y,14,LINE);d.fillRect(x-3,y-3,7,7,SECONDARY);d.drawFastHLine(x-30,y,12,ORANGE);d.drawFastHLine(x+19,y,12,ORANGE);d.drawFastVLine(x,y-30,12,ORANGE);d.drawFastVLine(x,y+19,12,ORANGE);return;}
  if(cyber()){CyberGraphics::chip(d,x-28,y-28,ORANGE,SECONDARY,BACKGROUND);return;}
  if(blade()){ring(d,x,y,23,ORANGE);ring(d,x,y,14,SECONDARY);d.fillRect(x-3,y-3,7,7,ORANGE);d.drawFastHLine(x-30,y,16,SECONDARY);d.drawFastHLine(x+15,y,16,SECONDARY);d.drawFastVLine(x,y-30,16,ORANGE);d.drawFastVLine(x,y+15,16,ORANGE);return;}
  d.fillRect(x-25,y-25,50,50,ORANGE);ring(d,x,y,18,TEXT);
  d.fillRect(x-2,y-11,4,22,TEXT);d.fillRect(x-11,y-2,22,4,TEXT);
}
inline bool homeHit(int width,int x,int y){return x>=width-180&&x<width-24&&y>=50&&y<90;}
template<class Surface>void homeButton(Surface& d){if(dashboard()){DashboardUI::button(d,d.width()-180,50,156,40);DashboardText::inBox(d,d.width()-180,50,156,40,"Hauptseite",TEXT,1,true);return;}frame(d,d.width()-180,50,156,40);fitText(d,d.width()-166,57,128,"HAUPTSEITE",TEXT);}
template<class Surface>
void base(Surface& d){
  d.fillScreen(BACKGROUND);
  if(esper()){
    // Dunst am unteren Rand: wenige Zeilen, guenstig zu zeichnen
    for(int row=0;row<140;row+=2){int a=row*6/140;if(a>0)d.fillRect(0,d.height()-140+row,d.width(),2,SmoothText::blend(BACKGROUND,LINE,a));}
    mark(d,49,49);text(d,92,16,"ESPER // SPORT",ORANGE,2);text(d,92,62,"ANALYSIS UNIT 07",MUTED);
    homeButton(d);text(d,d.width()-168,16,"--:--",MUTED);
    d.drawFastHLine(24,98,d.width()-48,ORANGE);
    for(int x=24;x<d.width()-24;x+=8)d.drawFastVLine(x,99,(x-24)%64==0?9:4,LINE);
    return;
  }
  if(dashboard()){mark(d,49,49);text(d,92,16,"Dein Dashboard",TEXT,2);text(d,92,62,"ALLES AUF EINEN BLICK",MUTED);homeButton(d);text(d,d.width()-168,16,"--:--",MUTED);d.drawFastHLine(24,110,d.width()-48,LINE);return;}
  if(cyber()){
    CyberGraphics::circuit(d,d.width(),d.height(),SmoothText::blend(BACKGROUND,SECONDARY,5));
    mark(d,49,49);text(d,90,16,"NETWORK // 77",ORANGE,2);text(d,92,62,"PERSONAL DATA TERMINAL",SECONDARY);
    homeButton(d);text(d,d.width()-168,16,"--:--",MUTED);
    d.fillRect(24,99,d.width()-48,3,ORANGE);d.fillRect(24,105,d.width()/3,7,SECONDARY);
    CyberGraphics::barcode(d,d.width()-154,105,130,7,ORANGE);
    return;
  }
  if(blade()){uint16_t grid=SmoothText::blend(BACKGROUND,LINE,3);for(int x=24;x<d.width()-24;x+=64)d.drawFastVLine(x,120,d.height()-168,grid);for(int y=120;y<d.height()-48;y+=64)d.drawFastHLine(24,y,d.width()-48,grid);}
  mark(d,49,49);
  text(d,90,16,blade()?"NEON // TERMINAL":"NEWS // TERMINAL",TEXT,2);text(d,92,62,blade()?"CITY SIGNAL // RSS":"NACHRICHTEN / 01",MUTED);
  text(d,d.width()-168,16,"--:--",MUTED);homeButton(d);
  segments(d,24,96,d.width()-48,32,28);
  d.fillRect(24,109,d.width()-48,5,ORANGE);if(blade())d.drawFastHLine(24,114,d.width()-48,SECONDARY);d.fillRect(d.width()-28,109,4,9,TEXT);
}
template<class Surface>
void clock(Surface& d,const char* value){d.fillRect(d.width()-180,12,156,32,BACKGROUND);text(d,d.width()-168,16,value,TEXT);}
template<class Surface>
void screen(Surface& d,const char* source,const char* channel,const char* total,int active){
  base(d);int y=tickerY(d.height()),right=d.width()-24,meta=d.height()-118;
  text(d,32,128,"EINGEHENDER FEED",MUTED);text(d,d.width()-150,128,channel,ORANGE);
  fitText(d,32,170,d.width()-64,source,ORANGE,2);
  d.fillRect(24,y-12,d.width()-48,TICKER_HEIGHT+24,PANEL);
  d.fillRect(24,y-16,24,2,ORANGE);d.fillRect(20,y-12,2,20,ORANGE);
  d.drawFastHLine(right-24,y-16,24,LINE);d.fillRect(right+2,y+TICKER_HEIGHT-8,2,20,ORANGE);
  for(int x=24;x<=right;x+=74)d.drawFastVLine(x,y+110,6,LINE);
  text(d,32,meta,"KANAL",MUTED);
  for(int i=0;i<8;++i)d.fillRect(130+i*16,meta+7,10,12,i==active?ORANGE:LINE);
  fitText(d,d.width()-260,meta,228,total,MUTED);
  d.drawFastHLine(24,d.height()-78,d.width()-48,LINE);
}
template<class Surface>
void status(Surface& d,const char* time,const char* address,bool online){
  clock(d,time);d.fillRect(24,d.height()-73,d.width()-48,67,BACKGROUND);
  d.fillRect(32,d.height()-59,8,8,online?ORANGE:MUTED);
  text(d,52,d.height()-68,online?"ONLINE / HAUPTSEITE OBEN":"OFFLINE / HAUPTSEITE OBEN",online?TEXT:MUTED);
  fitText(d,32,d.height()-34,d.width()-160,address,MUTED);
  segments(d,d.width()-118,d.height()-36,94,5,online?5:0,ORANGE);
}
template<class Surface>
void progress(Surface& d,int width){
  if(width<0)width=0;if(width>d.width()-48)width=d.width()-48;
  d.fillRect(24,tickerY(d.height())+96,d.width()-48,3,LINE);
  if(width)d.fillRect(24,tickerY(d.height())+96,width,3,ORANGE);
}
}
