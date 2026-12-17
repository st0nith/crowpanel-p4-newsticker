#pragma once
#include "HudTheme.h"
#include "DisplayPages.h"
#include "HomeLeagueLogos.h"
namespace HomeView {
constexpr int Entries=11;
struct Rect{int x,y,w,h;bool contains(int px,int py)const{return px>=x&&py>=y&&px<x+w&&py<y+h;}};
inline Rect tile(int width,int height,int index){
 if(Hud::dashboard()){
  const int gap=12,total=width-64;
  if(width>height){int hero=118,small=(height-194-hero-3*gap)/3;if(index<2)return {32+index*((total-gap)/2+gap),132,(total-gap)/2,hero};int n=index-2,w=(total-2*gap)/3;return {32+(n%3)*(w+gap),132+hero+gap+(n/3)*(small+gap),w,small};}
  int w=(total-gap)/2,h=(height-194-5*gap)/6;return {index==10?32:32+index%2*(w+gap),132+index/2*(h+gap),index==10?total:w,h};
 }
 if(Hud::cyber()){
  const int gap=12,total=width-64;
  if(width>height){int row=index<2?0:index<6?1:2,cols=row==0?2:row==1?4:5,start=row==0?0:row==1?2:6;int w=(total-(cols-1)*gap)/cols,h=(height-194-2*gap)/3;return {32+(index-start)*(w+gap),132+row*(h+gap),w,h};}
  int cols=2,rows=6,w=(width-64-gap)/2,h=(height-194-5*gap)/rows;return {index==10?32:32+(index%2)*(w+gap),132+(index/2)*(h+gap),index==10?total:w,h};
 }
 int columns=width>height?3:2,rows=(Entries+columns-1)/columns,gap=12;
 int w=(width-64-(columns-1)*gap)/columns,h=(height-194-(rows-1)*gap)/rows;
 bool lastWide=index==Entries-1&&(Entries%columns)==1;
 return {(lastWide?32:32+(index%columns)*(w+gap)),132+(index/columns)*(h+gap),lastWide?width-64:w,h};
}
inline int hit(int width,int height,int x,int y){for(int i=0;i<Entries;++i)if(tile(width,height,i).contains(x,y))return i;return -1;}
inline uint8_t target(int entry){return entry>=0&&entry<Entries?entry>=9?uint8_t(entry+1):uint8_t(entry):uint8_t(DisplayPages::Home);}
inline int destination(uint8_t current,int width,int height,int x,int y){
 if(current==DisplayPages::Home){int entry=hit(width,height,x,y);return entry>=0?target(entry):-1;}
 return Hud::homeHit(width,x,y)?int(DisplayPages::Home):-1;
}
template<class Surface>void connection(Surface& d,const char* address,bool online){
 d.fillRect(24,d.height()-45,d.width()-48,40,Hud::BACKGROUND);
 char status[96];snprintf(status,sizeof(status),"%s / %s",online?"ONLINE":"OFFLINE",address);Hud::fitText(d,32,d.height()-36,d.width()-64,status,Hud::MUTED);
}
template<class Surface>void draw(Surface& d,const char* time,const char* address,bool online){
 Hud::base(d);d.fillRect(88,12,d.width()-276,80,Hud::BACKGROUND);
 Hud::fitText(d,92,16,d.width()-272,"HAUPTSEITE",Hud::TEXT,2);Hud::text(d,92,62,"SEITE WAEHLEN",Hud::ORANGE);
 d.fillRect(d.width()-180,50,156,40,Hud::BACKGROUND);Hud::clock(d,time);
 const char* names[]={"NEWS","NEWS + SPORT","NHL","DEL","DEL2","BUNDESLIGA","NFL","NBA","PODCASTS","MEINE TEAMS","AMIGA 500"};
 const char* details[]={"4 RSS-LAUFZEILEN","6 LIGEN + NEWS","EISHOCKEY / NHL","EISHOCKEY / DEL","EISHOCKEY / DEL2","FUSSBALL","FOOTBALL","BASKETBALL","ABOS & WIEDERGABE","9 FAVORITEN / LIVE","EMULATOR / BLUETOOTH"};
 if(Hud::dashboard()){
  d.fillRect(88,12,d.width()-276,80,Hud::BACKGROUND);Hud::fitText(d,92,16,d.width()-272,"Dein Dashboard",Hud::TEXT,3);Hud::text(d,92,66,"Was moechtest du entdecken?",Hud::MUTED);
  for(int i=0;i<Entries;++i){auto r=tile(d.width(),d.height(),i);bool hero=i<2&&d.width()>d.height();DashboardUI::card(d,r.x,r.y,r.w,r.h,hero);
   int iy=r.y+(r.h-40)/2;if(i>=2&&i<=7)HomeLeagueLogos::draw(d,i-2,r.x+14,iy);else{DashboardUI::button(d,r.x+14,iy,40,40,i==0);CyberGraphics::icon(d,i,r.x+21,iy+7,26,i==0?Hud::ON_ACCENT:Hud::TEXT,Hud::ORANGE);}
   int dy=DashboardText::pairY(r.y,r.h,names[i],hero?2:1,details[i],1,hero?38:26,r.w-88);Hud::fitText(d,r.x+68,dy,r.w-88,names[i],Hud::TEXT,hero?2:1);Hud::fitText(d,r.x+68,dy+(hero?38:26),r.w-88,details[i],Hud::MUTED);
   if(hero){DashboardUI::button(d,r.x+r.w-50,r.y+r.h-40,32,28,true);DashboardText::inBox(d,r.x+r.w-50,r.y+r.h-40,32,28,">",Hud::ON_ACCENT,1,true);}
  }connection(d,address,online);return;
 }
 if(Hud::cyber()){
  d.fillRect(88,12,d.width()-276,80,Hud::BACKGROUND);Hud::fitText(d,92,16,d.width()-272,"ACCESS // 77",Hud::ORANGE,2);Hud::text(d,92,62,"PERSONAL NETWORK",Hud::SECONDARY);
  for(int i=0;i<Entries;++i){auto r=tile(d.width(),d.height(),i);d.fillRect(r.x,r.y,r.w,r.h,Hud::PANEL);CyberGraphics::border(d,r.x,r.y,r.w,r.h,Hud::ORANGE,Hud::SECONDARY);
   d.fillRect(r.x+1,r.y+8,5,r.h-16,Hud::ORANGE);if(i>=2&&i<=7)HomeLeagueLogos::draw(d,i-2,r.x+16,r.y+8);else CyberGraphics::icon(d,i,r.x+18,r.y+16,42,Hud::ORANGE,Hud::SECONDARY);
   char number[8];snprintf(number,sizeof(number),"/%02d",i+1);Hud::text(d,r.x+r.w-70,r.y+12,number,Hud::SECONDARY);
   Hud::fitText(d,r.x+16,r.y+60,r.w-28,names[i],Hud::ORANGE,1);Hud::fitText(d,r.x+16,r.y+92,r.w-28,details[i],Hud::MUTED);
   CyberGraphics::barcode(d,r.x+r.w-50,r.y+r.h-14,32,6,Hud::SECONDARY);
  }
  connection(d,address,online);return;
 }
 for(int i=0;i<Entries;++i){auto r=tile(d.width(),d.height(),i);Hud::frame(d,r.x,r.y,r.w,r.h);d.fillRect(r.x,r.y,4,r.h,Hud::ORANGE);
  if(r.h<120){
   if(i>=2&&i<=7)HomeLeagueLogos::draw(d,i-2,r.x+14,r.y+8);else CyberGraphics::icon(d,i,r.x+16,r.y+10,42,Hud::ORANGE,Hud::SECONDARY);
   Hud::fitText(d,r.x+76,r.y+10,r.w-90,names[i],Hud::TEXT);Hud::fitText(d,r.x+76,r.y+42,r.w-90,details[i],Hud::MUTED);continue;
  }
  if(i>=2&&i<=7){HomeLeagueLogos::draw(d,i-2,r.x+16,r.y+8);Hud::fitText(d,r.x+16,r.y+60,r.w-32,names[i],Hud::TEXT);Hud::fitText(d,r.x+16,r.y+92,r.w-32,details[i],Hud::MUTED);continue;}
  char number[4];snprintf(number,sizeof(number),"%02d",i+1);d.fillRect(r.x+14,r.y+12,38,26,Hud::ORANGE);Hud::text(d,r.x+20,r.y+12,number,Hud::ON_ACCENT);
  Hud::fitText(d,r.x+16,r.y+44,r.w-32,names[i],Hud::TEXT,2);
  Hud::fitText(d,r.x+16,r.y+92,r.w-32,details[i],Hud::MUTED);
  d.drawFastHLine(r.x+r.w-34,r.y+22,16,Hud::ORANGE);d.fillRect(r.x+r.w-22,r.y+18,4,9,Hud::ORANGE);
 }
 d.drawFastHLine(24,d.height()-46,d.width()-48,Hud::LINE);
 connection(d,address,online);
}
}
