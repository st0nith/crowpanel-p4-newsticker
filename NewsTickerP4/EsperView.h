#pragma once
// Theme "Esper" (Tuerkis): Kachel-Ansichten fuer Liga, Meine Teams und News.
// Nur Querformat (1024x600). Im Hochformat bleiben die bisherigen Ansichten aktiv.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <time.h>
#include "HudTheme.h"
#include "LeagueModel.h"
#include "LeagueAssets.h"
#include "ThemeLogoAlpha.h"
#include "FavoritesModel.h"
namespace EsperView {
constexpr uint16_t LIVE=DisplayTheme::rgb(255,61,129);
constexpr int GamesPerPage=8,TableRows=6,NewsDwell=2400;

template<class S>bool active(S&d){return Hud::esper()&&d.width()>d.height();}
inline uint16_t mix(uint16_t color,int alpha){return SmoothText::blend(Hud::BACKGROUND,color,alpha);}
inline int textWidth(const char*s,int size){return int(strlen(s))*SmoothText::font(size).advance;}

// Eck-Klammern (je 12 px lang, 2 px stark)
template<class S>void brackets(S&d,int x,int y,int w,int h,uint16_t c){
 d.fillRect(x,y,12,2,c);d.fillRect(x,y,2,12,c);d.fillRect(x+w-12,y,12,2,c);d.fillRect(x+w-2,y,2,12,c);
 d.fillRect(x,y+h-2,12,2,c);d.fillRect(x,y+h-12,2,12,c);d.fillRect(x+w-12,y+h-2,12,2,c);d.fillRect(x+w-2,y+h-12,2,12,c);
}
// Kachel; live = pinker Rahmen mit schwachem Leuchten
template<class S>void tile(S&d,int x,int y,int w,int h,bool live){
 uint16_t edge=live?LIVE:Hud::LINE,corner=live?LIVE:Hud::ORANGE;
 if(live){uint16_t glow=mix(LIVE,5);d.drawFastHLine(x-2,y-2,w+4,glow);d.drawFastHLine(x-2,y+h+1,w+4,glow);d.drawFastVLine(x-2,y-2,h+4,glow);d.drawFastVLine(x+w+1,y-2,h+4,glow);}
 d.fillRect(x,y,w,h,live?mix(LIVE,2):Hud::PANEL);
 d.drawFastHLine(x,y,w,edge);d.drawFastHLine(x,y+h-1,w,edge);d.drawFastVLine(x,y,h,edge);d.drawFastVLine(x+w-1,y,h,edge);
 brackets(d,x,y,w,h,corner);d.drawFastHLine(x+w-24,y+h-3,18,Hud::LINE);
}
// Bildfenster (Logo 40x40 in 48x48 Rahmen) mit Fadenkreuz-Marken
template<class S,class L>void window(S&d,int x,int y,int size,L&&drawLogo){
 d.fillRect(x,y,size,size,Hud::BACKGROUND);
 d.drawFastHLine(x,y,size,Hud::LINE);d.drawFastHLine(x,y+size-1,size,Hud::LINE);d.drawFastVLine(x,y,size,Hud::LINE);d.drawFastVLine(x+size-1,y,size,Hud::LINE);
 int m=size/2;d.drawFastHLine(x-4,y+m,4,Hud::ORANGE);d.drawFastVLine(x+m,y-4,4,Hud::ORANGE);
 drawLogo(x+(size-40)/2,y+(size-40)/2);
}
template<class S>void leagueLogo(S&d,int x,int y,uint8_t league,uint32_t id){
 auto*t=LeagueAssets::find(league,id);
 if(t)Hud::logoBitmap(d,x,y,t->logo,ThemeLogoAlpha::large[t-LeagueAssets::teams],40);else Hud::text(d,x+14,y+6,"?",Hud::MUTED);
}
inline void dateText(int64_t epoch,char*out,size_t cap){time_t t=epoch;struct tm local;localtime_r(&t,&local);strftime(out,cap,"%d.%m %H:%M",&local);}
inline void dayText(int64_t epoch,char*out,size_t cap){time_t t=epoch;struct tm local;localtime_r(&t,&local);strftime(out,cap,"%d.%m",&local);}
template<class S>void rightText(S&d,int right,int y,int maxWidth,const char*s,uint16_t c,int size=1){int w=std::min(textWidth(s,size),maxWidth);Hud::fitText(d,right-w,y,maxWidth,s,c,size);}
template<class S>void centerText(S&d,int x,int y,int width,const char*s,uint16_t c,int size=1){int w=std::min(textWidth(s,size),width);Hud::fitText(d,x+(width-w)/2,y,width,s,c,size);}
template<class S>void header(S&d,const char*title,const char*sub){
 Hud::base(d);d.fillRect(88,12,d.width()-276,80,Hud::BACKGROUND);
 Hud::fitText(d,92,16,d.width()-292,title,Hud::ORANGE,2);Hud::fitText(d,92,62,d.width()-292,sub,Hud::MUTED);
}

// ------------------------------------------------------------------ Liga
inline int gameStart(int count,int page){return std::max(0,std::min(page*GamesPerPage,count-GamesPerPage));}
template<class S>void league(S&d,uint8_t league,const Leagues::State&s,uint32_t turn,uint32_t now,bool offline){
 char title[40],info[64];snprintf(title,sizeof(title),"ESPER // LIGA %s",Leagues::names[league]);header(d,title,"ERGEBNISSE & TABELLE");
 int gamePages=Leagues::pages(s.gameCount,GamesPerPage),tablePages=Leagues::pages(s.rowCount,TableRows),gp=turn%gamePages,tp=turn%tablePages;
 snprintf(info,sizeof(info),"ERGEBNISSE %d/%d",gp+1,gamePages);Hud::text(d,24,108,info,Hud::ORANGE);
 const int gap=8,top=136,tw=(d.width()-48-3*gap)/4,th=134;
 if(!s.gameCount)Hud::fitText(d,24,top,d.width()-48,s.gamesError?"ABRUF FEHLER / ERNEUTER VERSUCH":s.gamesUpdated?"KEINE SPIELE IM ZEITFENSTER":"ERGEBNISSE WERDEN GELADEN",Hud::MUTED);
 bool stale=offline||s.gamesError||!s.gamesUpdated||now-s.gamesUpdated>180000;
 for(int j=0;j<GamesPerPage;++j){int i=gameStart(s.gameCount,gp)+j;if(i>=s.gameCount)break;auto&g=s.games[i];
  int x=24+(j%4)*(tw+gap),y=top+(j/4)*(th+gap);bool live=g.state==2&&!stale;tile(d,x,y,tw,th,live);
  snprintf(info,sizeof(info),"TGT %02d",i+1);Hud::text(d,x+10,y+4,info,Hud::MUTED);
  if(g.state==2)rightText(d,x+tw-10,y+4,60,stale?"ALT":"LIVE",stale?Hud::MUTED:LIVE);
  window(d,x+10,y+30,48,[&](int px,int py){leagueLogo(d,px,py,league,g.home);});
  window(d,x+tw-58,y+30,48,[&](int px,int py){leagueLogo(d,px,py,league,g.away);});
  char score[16];if(g.homeScore<0||g.awayScore<0)snprintf(score,sizeof(score),"-:-");else snprintf(score,sizeof(score),"%d:%d",g.homeScore,g.awayScore);
  int size=strlen(score)<=3?3:2;uint16_t sc=live?LIVE:g.state==0?Hud::MUTED:Hud::ORANGE;
  centerText(d,x+62,y+54-SmoothText::font(size).height/2,tw-124,score,sc,size);
  Hud::fitText(d,x+10,y+82,104,g.homeName,Hud::TEXT);rightText(d,x+tw-10,y+82,104,g.awayName,Hud::TEXT);
  char dt[22];dateText(g.start,dt,sizeof(dt));snprintf(info,sizeof(info),"%s %s",dt,g.state==2?(stale?"LIVE ALT":"LIVE"):g.state==1?"ENDE":"START");
  centerText(d,x+8,y+106,tw-16,info,live?LIVE:Hud::MUTED);
 }
 snprintf(info,sizeof(info),"TABELLE %d/%d",tp+1,tablePages);Hud::text(d,24,414,info,Hud::ORANGE);
 if(!s.rowCount)Hud::fitText(d,24,444,d.width()-48,s.tableError?"TABELLE NICHT ERREICHBAR":"TABELLE WIRD GELADEN",Hud::MUTED);
 const int cw=(d.width()-48-5*gap)/6,ch=60,cy=442;
 for(int j=0;j<TableRows;++j){int i=tp*TableRows+j;if(i>=s.rowCount)break;auto&r=s.rows[i];int x=24+j*(cw+gap);
  Hud::frame(d,x,cy,cw,ch);snprintf(info,sizeof(info),"%02d",r.rank);Hud::text(d,x+8,cy+17,info,Hud::MUTED);
  window(d,x+34,cy+8,44,[&](int px,int py){leagueLogo(d,px,py,league,r.team);});
  Hud::fitText(d,x+84,cy+3,cw-88,r.name,Hud::TEXT);
  if(league==Leagues::NBA||league==Leagues::NFL)snprintf(info,sizeof(info),"%d-%d",r.wins,r.losses);else snprintf(info,sizeof(info),"%dP",r.points);
  Hud::fitText(d,x+84,cy+29,cw-88,info,Hud::SECONDARY);
 }
 int foot=d.height()-54;uint32_t gameAge=s.gamesUpdated?(now-s.gamesUpdated)/1000:0,tableAge=s.tableUpdated?(now-s.tableUpdated)/1000:0;
 snprintf(info,sizeof(info),"%s%s / E%lus T%lus / AUTO 8s",offline?"OFFLINE":s.gamesError||s.tableError?"TEILABRUF":"ONLINE",s.truncated?" / LIMIT":"",(unsigned long)gameAge,(unsigned long)tableAge);
 Hud::fitText(d,24,foot,d.width()-48,info,Hud::MUTED);
 snprintf(info,sizeof(info),"HAUPTSEITE OBEN / %s",Leagues::names[league]);Hud::fitText(d,24,foot+25,d.width()-48,info,Hud::TEXT);
}

// ------------------------------------------------------------------ Meine Teams
// logo(i,x,y) zeichnet das 40x40-Logo von Favorit i.
template<class S,class L>void favorites(S&d,const Favorites::Entry*entries,uint32_t now,bool offline,L&&logo){
 header(d,"ESPER // MEINE TEAMS","LETZTES ERGEBNIS / LIVE / NAECHSTES");
 const int gap=10,top=126,tw=(d.width()-48-2*gap)/3,th=(d.height()-top-66-2*gap)/3;
 for(int i=0;i<Favorites::Count;++i){
  const auto&team=Favorites::teams[i];const auto&e=entries[i];bool old=Favorites::stale(e,now,offline);bool live=e.live.start&&!old;
  int x=24+(i%3)*(tw+gap),y=top+(i/3)*(th+gap);tile(d,x,y,tw,th,live);
  window(d,x+10,y+8,48,[&](int px,int py){logo(i,px,py);});
  Hud::fitText(d,x+68,y+10,tw-76,team.name,Hud::TEXT);
  const char*status=!e.updated?(e.error?"ABRUF FEHLER":"LADE DATEN"):old?"DATEN VERALTET":nullptr;
  if(status)Hud::fitText(d,x+68,y+32,tw-76,status,Hud::SECONDARY);
  char left[48]="",score[20]="",third[64]="";uint16_t lc=Hud::MUTED,sc=Hud::ORANGE;
  const Leagues::Game*g=e.live.start?&e.live:e.last[0].start?&e.last[0]:nullptr;
  if(g){bool home=g->home==team.id;int a=home?g->homeScore:g->awayScore,b=home?g->awayScore:g->homeScore;
   if(a<0||b<0)snprintf(score,sizeof(score),"-:-");else snprintf(score,sizeof(score),"%d:%d",a,b);
   if(g==&e.live){snprintf(left,sizeof(left),"LIVE / %c %.6s",home?'H':'A',home?g->awayName:g->homeName);lc=old?Hud::MUTED:LIVE;sc=old?Hud::MUTED:LIVE;snprintf(third,sizeof(third),"%s",g->phase);}
   else{char day[12];dayText(g->start,day,sizeof(day));snprintf(left,sizeof(left),"%s %c %.6s",day,home?'H':'A',home?g->awayName:g->homeName);if(old)sc=Hud::MUTED;}
  }else snprintf(left,sizeof(left),"%s",e.updated?"KEIN ERGEBNIS":"...");
  if(!third[0]){const auto&n=e.next;if(n.start){bool home=n.home==team.id;char when[24];dateText(n.start,when,sizeof(when));snprintf(third,sizeof(third),"N %s %c %.6s",when,home?'H':'A',home?n.awayName:n.homeName);}else snprintf(third,sizeof(third),"KEIN NAECHSTES SPIEL");}
  int size=strlen(score)<=5?3:2;int sw=textWidth(score,size);
  Hud::fitText(d,x+10,y+66,tw-sw-30,left,lc);
  for(int dx=10;dx<tw-10;dx+=6)d.drawFastHLine(x+dx,y+th-34,3,Hud::LINE);
  Hud::fitText(d,x+10,y+th-30,tw-20,third,Hud::MUTED);
  if(score[0])Hud::text(d,x+tw-10-sw,y+48-(SmoothText::font(size).height-41)/2,score,sc,size);
 }
 Hud::fitText(d,24,d.height()-43,d.width()-48,"H=HEIM A=AUSWAERTS / LETZTES, LIVE, NAECHSTES SPIEL",Hud::MUTED);
}

// ------------------------------------------------------------------ News
inline void newsRect(int width,int row,int&x,int&y,int&w,int&h){const int gap=10;w=(width-48-gap)/2;h=(390-gap)/2;x=24+(row%2)*(w+gap);y=126+(row/2)*(h+gap);}
template<class S>void newsBegin(S&d){header(d,"ESPER // NEWS","INCOMING TRANSMISSIONS");}
// Bricht text in bis zu maxLines Zeilen zu je maxChars Zeichen um; kuerzt mit ".." am Ende
inline int wrap(const char*text,int maxChars,int maxLines,char lines[][48]){
 int n=0,len=0;lines[0][0]=0;const char*p=text;bool cut=false;
 while(*p){
  while(*p==' ')++p;if(!*p)break;
  const char*e=p;while(*e&&*e!=' ')++e;int wl=int(e-p);
  if(wl>maxChars)wl=maxChars;
  if(len&&len+1+wl>maxChars){if(n+1>=maxLines){cut=true;break;}lines[n][len]=0;++n;len=0;lines[n][0]=0;}
  if(len)lines[n][len++]=' ';
  memcpy(lines[n]+len,p,wl);len+=wl;lines[n][len]=0;
  p=(e-p>wl)?p+wl:e;
 }
 if(cut||*p){if(len>maxChars-2)len=maxChars-2;lines[n][len]='.';lines[n][len+1]='.';lines[n][len+2]=0;}
 return n+1;
}
template<class S>void newsTile(S&d,int row,const char*source,const char*title,const char*channel){
 int x,y,w,h;newsRect(d.width(),row,x,y,w,h);tile(d,x,y,w,h,false);
 char label[16];snprintf(label,sizeof(label),"FEED %02d",row+1);Hud::text(d,x+14,y+6,label,Hud::ORANGE);
 rightText(d,x+w-14,y+6,100,channel,Hud::MUTED);
 Hud::fitText(d,x+14,y+34,w-28,source,Hud::SECONDARY);
 bool big=strlen(title)<=66;int size=big?2:1,chars=(w-28)/SmoothText::font(size).advance,lineStep=big?36:27,maxLines=big?3:4;
 char lines[4][48];int n=wrap(title,std::min(chars,47),maxLines,lines);
 for(int i=0;i<n;++i)Hud::fitText(d,x+14,y+(big?62:66)+i*lineStep,w-28,lines[i],Hud::ORANGE,size);
}
// value: 0..(Kachelbreite-2)
template<class S>void newsProgress(S&d,int row,int value){
 int x,y,w,h;newsRect(d.width(),row,x,y,w,h);int bar=w-4;value=std::max(0,std::min(value,bar));
 d.fillRect(x+2,y+h-6,bar,3,Hud::LINE);if(value)d.fillRect(x+2,y+h-6,value,3,Hud::ORANGE);
}
inline int newsBarWidth(int width){return (width-48-10)/2-4;}
}
