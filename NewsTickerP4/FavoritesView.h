#pragma once
#include "FavoritesModel.h"
#include "DashboardView.h"
#include "FavoritesExtraLogos.h"
#include "EsperView.h"
namespace FavoritesView {
struct Rect{int x,y,w,h;};
inline Rect card(int w,int h,int index){int cols=w>h?3:2,rows=(Favorites::Count+cols-1)/cols,gap=8,cw=(w-48-(cols-1)*gap)/cols,ch=(h-180-(rows-1)*gap)/rows;return {24+(index%cols)*(cw+gap),124+(index/cols)*(ch+gap),cols==2&&index==8?w-48:cw,ch};}
template<class S>void logo(S&d,int index,int x,int y){const auto&t=Favorites::teams[index];if(t.league<Leagues::Count)LeagueView::logo(d,x,y,t.league,t.id);else FavoritesExtraLogos::draw(d,index==2?0:index==3?1:2,x,y);}
inline void line(char*out,size_t cap,const char*label,const Leagues::Game&g,uint32_t team,bool live,bool stale){
 if(!g.start){snprintf(out,cap,"%s %s",label,live?(stale?"KEIN AKTUELLER STAND":"KEIN LAUFENDES SPIEL"):"KEINE DATEN");return;}
 char caption[16];snprintf(caption,sizeof(caption),"%s%s",label,!strncmp(g.phase,"CHL",3)?" CHL":"");label=caption;
 bool home=g.home==team;const char*opp=home?g.awayName:g.homeName;time_t epoch=g.start;struct tm local{};localtime_r(&epoch,&local);char date[24];strftime(date,sizeof(date),g.state==0?"%d.%m %H:%M":"%d.%m",&local);
 if(g.state==0){if(!strcmp(g.phase,"ZEIT OFFEN"))strftime(date,sizeof(date),"%d.%m ZEIT OFFEN",&local);snprintf(out,cap,"%s %s %c %.8s",label,date,home?'H':'A',opp);}
 else{int a=home?g.homeScore:g.awayScore,b=home?g.awayScore:g.homeScore;char score[16];if(a<0||b<0)snprintf(score,sizeof(score),"--:--");else snprintf(score,sizeof(score),"%d:%d",a,b);
  if(live)snprintf(out,cap,"%s %c %.6s %s %.12s",stale?"ALT":"LIVE",home?'H':'A',opp,score,g.phase);
  else snprintf(out,cap,"%s %s %c %.8s %s",label,date,home?'H':'A',opp,score);
 }
}
template<class S>void draw(S&d,const Favorites::Entry*entries,uint32_t now,bool offline){
 if(EsperView::active(d)){EsperView::favorites(d,entries,now,offline,[&](int i,int x,int y){logo(d,i,x,y);});return;}
 Hud::base(d);d.fillRect(88,12,d.width()-276,80,Hud::BACKGROUND);Hud::fitText(d,92,16,d.width()-292,"MEINE TEAMS",Hud::TEXT,2);Hud::fitText(d,92,62,d.width()-292,"LETZTE 2 / LIVE / NAECHSTES",Hud::ORANGE);
 for(int i=0;i<Favorites::Count;++i){auto r=card(d.width(),d.height(),i);Hud::frame(d,r.x,r.y,r.w,r.h);logo(d,i,r.x+6,r.y+4);DashboardView::small(d,r.x+52,r.y+5,Favorites::teams[i].name,Hud::TEXT,r.w-60);
  const auto&e=entries[i];bool old=Favorites::stale(e,now,offline);char info[100];snprintf(info,sizeof(info),"%s",!e.updated?e.error?"ABRUF FEHLER":"LADE DATEN":old?"DATEN VERALTET":"ABRUF OK");DashboardView::small(d,r.x+52,r.y+23,info,old?Hud::SECONDARY:Hud::MUTED,r.w-60);
  if(e.live.start){const auto&g=e.live;bool home=g.home==Favorites::teams[i].id;char pairing[48],score[24];snprintf(pairing,sizeof(pairing),"%s / %c %.10s",old?"ALT":"LIVE",home?'H':'A',home?g.awayName:g.homeName);DashboardView::small(d,r.x+8,r.y+46,pairing,old?Hud::MUTED:Hud::ORANGE,r.w-16);
   int a=home?g.homeScore:g.awayScore,b=home?g.awayScore:g.homeScore;if(a<0||b<0)snprintf(score,sizeof(score),"-- : --");else snprintf(score,sizeof(score),"%d : %d",a,b);int size=Hud::dashboard()?3:r.h>=155?3:2;const auto&font=SmoothText::font(size);int width=Hud::dashboard()?DashboardText::width(score,size):strlen(score)*font.advance;if(Hud::dashboard())DashboardText::inBox(d,r.x+8,r.y+62,r.w-16,r.h-81,score,old?Hud::MUTED:Hud::ORANGE,size,true);else Hud::text(d,r.x+(r.w-width)/2,r.y+62,score,old?Hud::MUTED:Hud::ORANGE,size);DashboardView::small(d,r.x+8,r.y+r.h-19,g.phase,Hud::MUTED,r.w-16);continue;
  }
  int step=(r.h-55)/4;for(int row=0;row<4;++row){const auto&g=row<2?e.last[row]:row==2?e.live:e.next;line(info,sizeof(info),row==0?"L1":row==1?"L2":row==2?"LIVE":"N",g,Favorites::teams[i].id,row==2,old);DashboardView::small(d,r.x+8,r.y+48+row*step,info,row==2&&g.start&&!old?Hud::ORANGE:Hud::MUTED,r.w-16);}
 }
 Hud::fitText(d,24,d.height()-43,d.width()-48,"L1/2 = LETZTE SPIELE / H=HEIM A=AUSWAERTS",Hud::MUTED);
}
}
