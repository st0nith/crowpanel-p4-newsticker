#pragma once
#include "HudTheme.h"
#include "LeagueModel.h"
#include "LeagueBackground.h"
#include "ThemeLogoAlpha.h"
#include "EsperView.h"
#include <time.h>
namespace LeagueView {
struct Layout {int gameX,gameY,gameW,gameRows,tableX,tableY,tableW,tableRows;};
constexpr int GameStep=47,GameHeight=44,GamesPerPage=8;
inline int gameStart(int count,int page){return std::max(0,std::min(page*GamesPerPage,count-GamesPerPage));}
inline Layout layout(int w,int h){
 if(Hud::cyber()&&w>h){int games=(w-72)*3/5;return {24,158,games,GamesPerPage,48+games,158,w-72-games,(h-222)/50};}
 if(w>h)return {24,158,(w-64)/2,GamesPerPage,w/2+8,158,(w-64)/2,(h-222)/50};
 int tableY=158+GamesPerPage*GameStep+42;return {24,158,w-48,GamesPerPage,24,tableY,w-48,(h-62-tableY)/50};
}
template<class Surface>void logo(Surface&d,int x,int y,uint8_t league,uint32_t id){auto*t=LeagueAssets::find(league,id);if(t)Hud::logoBitmap(d,x,y,t->logo,ThemeLogoAlpha::large[t-LeagueAssets::teams],40);else{d.fillRect(x,y,40,40,Hud::PANEL);Hud::text(d,x+14,y+6,"?",Hud::MUTED);}}
inline void dateText(int64_t epoch,char*out,size_t cap,bool withTime=true){time_t t=epoch;struct tm local;localtime_r(&t,&local);strftime(out,cap,withTime?"%d.%m %H:%M":"%d.%m",&local);}
template<class Surface>void draw(Surface&d,uint8_t league,const Leagues::State&s,uint32_t turn,uint32_t now,bool offline){
 if(EsperView::active(d)){EsperView::league(d,league,s,turn,now,offline);return;}
 Hud::base(d);LeagueBackground::paint(d,league,0,120,d.width(),d.height()-180);d.fillRect(88,12,d.width()-276,80,Hud::BACKGROUND);char title[40];snprintf(title,sizeof(title),"LIGA // %s",Leagues::names[league]);Hud::fitText(d,92,16,d.width()-292,title,Hud::TEXT,2);Hud::text(d,92,62,"ERGEBNISSE & TABELLE",Hud::ORANGE);
 Layout l=layout(d.width(),d.height());int gp=turn%Leagues::pages(s.gameCount,l.gameRows),tp=turn%Leagues::pages(s.rowCount,l.tableRows);char info[56];
 snprintf(info,sizeof(info),"ERGEBNISSE %d/%d",gp+1,Leagues::pages(s.gameCount,l.gameRows));Hud::text(d,l.gameX,l.gameY-34,info,Hud::ORANGE);
 snprintf(info,sizeof(info),"TABELLE %d/%d",tp+1,Leagues::pages(s.rowCount,l.tableRows));Hud::text(d,l.tableX,l.tableY-34,info,Hud::ORANGE);
 if(!s.gameCount)Hud::fitText(d,l.gameX,l.gameY,l.gameW,s.gamesError?"ABRUF FEHLER / ERNEUTER VERSUCH":s.gamesUpdated?"KEINE SPIELE IM ZEITFENSTER":"ERGEBNISSE WERDEN GELADEN",Hud::MUTED);
 for(int j=0;j<l.gameRows;++j){int i=gameStart(s.gameCount,gp)+j;if(i>=s.gameCount)break;auto&g=s.games[i];int y=l.gameY+j*GameStep;LeagueBackground::frame(d,league,l.gameX,y,l.gameW,GameHeight);logo(d,l.gameX+6,y+2,league,g.home);logo(d,l.gameX+l.gameW-46,y+2,league,g.away);
  if(Hud::dashboard()){DashboardText::inBox(d,l.gameX+52,y,72,22,g.homeName,Hud::TEXT);DashboardText::inBox(d,l.gameX+l.gameW-122,y,72,22,g.awayName,Hud::TEXT);}else{Hud::fitText(d,l.gameX+52,y,72,g.homeName,Hud::TEXT);Hud::fitText(d,l.gameX+l.gameW-122,y,72,g.awayName,Hud::TEXT);}
  char score[20];if(g.homeScore<0||g.awayScore<0)snprintf(score,sizeof(score),"- : -");else snprintf(score,sizeof(score),"%d:%d",g.homeScore,g.awayScore);
  int sw=int(strlen(score))*12;if(Hud::dashboard())DashboardText::inBox(d,l.gameX,y,l.gameW,22,score,g.state==2?Hud::ORANGE:Hud::TEXT,1,true);else Hud::text(d,l.gameX+(l.gameW-sw)/2,y,score,g.state==2?Hud::ORANGE:Hud::TEXT);
  bool stale=offline||s.gamesError||!s.gamesUpdated||now-s.gamesUpdated>180000;
  char dt[22];dateText(g.start,dt,sizeof(dt));snprintf(info,sizeof(info),"%s / %s",dt,g.state==2?(stale?"ALT / LIVE?":"LIVE"):g.state==1?"ENDE":"START");if(Hud::dashboard())DashboardText::inBox(d,l.gameX+52,y+22,l.gameW-104,22,info,g.state==2?Hud::ORANGE:Hud::MUTED);else Hud::fitText(d,l.gameX+52,y+20,l.gameW-104,info,g.state==2?Hud::ORANGE:Hud::MUTED);
 }
 if(!s.rowCount)Hud::fitText(d,l.tableX,l.tableY,l.tableW,s.tableError?"TABELLE NICHT ERREICHBAR":"TABELLE WIRD GELADEN",Hud::MUTED);
 for(int j=0;j<l.tableRows;++j){int i=tp*l.tableRows+j;if(i>=s.rowCount)break;auto&r=s.rows[i];int y=l.tableY+j*50;LeagueBackground::frame(d,league,l.tableX,y,l.tableW,47);logo(d,l.tableX+32,y+3,league,r.team);
  char rank[8];snprintf(rank,sizeof(rank),"%02d",r.rank);if(Hud::dashboard()){DashboardText::inBox(d,l.tableX+3,y,26,47,rank,Hud::MUTED);DashboardText::inBox(d,l.tableX+80,y,130,23,r.name,Hud::TEXT);}else{Hud::text(d,l.tableX+3,y+10,rank,Hud::MUTED);Hud::fitText(d,l.tableX+80,y+2,130,r.name,Hud::TEXT);}
  snprintf(info,sizeof(info),"%s / %d SP",Leagues::groupName(league,r.group),r.played);if(Hud::dashboard())DashboardText::inBox(d,l.tableX+80,y+24,150,23,info,Hud::MUTED);else Hud::fitText(d,l.tableX+80,y+24,150,info,Hud::MUTED);
  if(league==Leagues::NBA||league==Leagues::NFL)snprintf(info,sizeof(info),"%d-%d",r.wins,r.losses);else snprintf(info,sizeof(info),"%d PKT",r.points);
  int tw=int(strlen(info))*12;if(Hud::dashboard()){tw=DashboardText::width(info);DashboardText::inBox(d,l.tableX+l.tableW-tw-8,y,tw,23,info,Hud::ORANGE);}else Hud::text(d,l.tableX+l.tableW-tw-8,y+1,info,Hud::ORANGE);
  if(league==Leagues::NBA||league==Leagues::NFL)snprintf(info,sizeof(info),"%s%s",r.pct," PCT");else if(league==Leagues::Bundesliga)snprintf(info,sizeof(info),"S%d U%d N%d",r.wins,r.ties,r.losses);else snprintf(info,sizeof(info),"S%d N%d OT%d",r.wins,r.losses,r.ot);
  if(league==Leagues::NFL)snprintf(info,sizeof(info),"T%d %s",r.ties,r.pct);
  tw=int(strlen(info))*12;if(Hud::dashboard()){tw=DashboardText::width(info);DashboardText::inBox(d,l.tableX+l.tableW-tw-8,y+24,tw,23,info,Hud::MUTED);}else Hud::text(d,l.tableX+l.tableW-tw-8,y+24,info,Hud::MUTED);
 }
 int foot=d.height()-54;d.drawFastHLine(24,foot-7,d.width()-48,Hud::LINE);
 uint32_t gameAge=s.gamesUpdated?(now-s.gamesUpdated)/1000:0,tableAge=s.tableUpdated?(now-s.tableUpdated)/1000:0;
 snprintf(info,sizeof(info),"%s%s / E%lus T%lus / AUTO 8s",offline?"OFFLINE":s.gamesError||s.tableError?"TEILABRUF":"ONLINE",s.truncated?" / LIMIT":"",(unsigned long)gameAge,(unsigned long)tableAge);Hud::fitText(d,24,foot,d.width()-48,info,Hud::MUTED);
 snprintf(info,sizeof(info),"HAUPTSEITE OBEN / %s",Leagues::names[league]);Hud::fitText(d,24,foot+25,d.width()-48,info,Hud::TEXT);
}
}
