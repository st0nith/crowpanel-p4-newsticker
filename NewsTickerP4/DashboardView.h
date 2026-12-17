#pragma once
#include "LeagueView.h"
#include "DashboardAssets.h"
namespace DashboardView {
struct Rect{int x,y,w,h;};
inline int newsY(int height,int row){return height-140+44*row;}
inline int tickerWidth(int width){return width-240;}
inline Rect card(int width,int height,int index){
 int columns=width>height?2:1,rows=6/columns,gap=8;
 int w=(width-48-gap*(columns-1))/columns,h=(height-140-12-124-gap*(rows-1))/rows;
 return {24+(index%columns)*(w+gap),124+(index/columns)*(h+gap),w,h};
}
constexpr int ResultsPerCard=4,RowHeight=18,RowsTop=25;
struct Card {Leagues::Game games[ResultsPerCard];uint32_t updated=0;uint16_t count=0,start=0;uint8_t shown=0;bool error=false;};
inline Card snapshot(const Leagues::State&s,uint32_t turn){
 Card out;out.updated=s.gamesUpdated;out.error=s.gamesError;
 for(int i=0;i<s.gameCount;++i)if(s.games[i].state>0)++out.count;
 bool results=out.count>0;if(!results)out.count=s.gameCount;
 int page=turn%Leagues::pages(out.count,ResultsPerCard);
 out.start=std::max(0,std::min(page*ResultsPerCard,int(out.count)-ResultsPerCard));
 int seen=0;for(int i=0;i<s.gameCount&&out.shown<ResultsPerCard;++i){if(results&&s.games[i].state==0)continue;if(seen++<out.start)continue;out.games[out.shown++]=s.games[i];}
 return out;
}
template<class Surface>void small(Surface&d,int x,int y,const char*text,uint16_t color=Hud::TEXT,int maxWidth=1000){
 if(Hud::dashboard()){DashboardText::inBox(d,x,y,maxWidth,18,text,color,0);return;}
 const auto&f=DashboardAssets::font;int right=std::min(int(d.width()),x+maxWidth);
 for(const unsigned char*p=(const unsigned char*)text;*p;++p,x+=f.advance){
  if(x+f.advance>right)break;if(x+f.advance<=0)continue;unsigned c=*p<32||*p>126?'?':*p;const uint8_t*bits=f.data+(c-32)*f.stride;
  for(int row=0;row<f.height;++row){int py=y+row;if(py<0||py>=d.height())continue;for(int col=0;col<f.advance;++col){int px=x+col;if(px<0||px>=right)continue;unsigned n=row*f.advance+col;int a=(bits[n/2]>>((n&1)?0:4))&15;if(a)d.drawPixel(px,py,a==15?color:SmoothText::blend(d.getPixel(px,py),color,a));}}
 }
}
template<class Surface>void miniLogo(Surface&d,int x,int y,int league,uint32_t id){
 const auto*t=LeagueAssets::find(league,id);if(t)Hud::logoBitmap(d,x,y,DashboardAssets::logos[t-LeagueAssets::teams],ThemeLogoAlpha::small[t-LeagueAssets::teams],14);else small(d,x+3,y,"?",Hud::MUTED,8);
}
template<class Surface>void watermark(Surface&d,int league,const Rect&r){
 if(Hud::dashboard())return;
 int size=std::min(r.h-4,r.w-16),left=r.x+(r.w-size)/2,top=r.y+(r.h-size)/2;
 for(int y=0;y<size;++y)for(int x=0;x<size;++x)d.drawPixel(left+x,top+y,LeagueBackground::pixel(league,x*LeagueBackgroundAssets::Size/size,y*LeagueBackgroundAssets::Size/size,true));
}
// Borrow the existing news canvas memory using a smaller contiguous stride.
struct TickerSurface {
 uint16_t* data;int w,h;
 int width()const{return w;}int height()const{return h;}
 uint16_t getPixel(int x,int y)const{return data[y*w+x];}
 void drawPixel(int x,int y,uint16_t c){if(x>=0&&y>=0&&x<w&&y<h)data[y*w+x]=c;}
 void clear(){std::fill(data,data+w*h,Hud::PANEL);}
};
template<class Surface>void begin(Surface&d){
 Hud::base(d);d.fillRect(88,12,d.width()-276,80,Hud::BACKGROUND);
 Hud::fitText(d,92,16,d.width()-292,"NEWS + SPORT",Hud::TEXT,2);Hud::fitText(d,92,62,d.width()-292,"SECHS LIGEN // ZWEI FEEDS",Hud::ORANGE);
 for(int row=0;row<2;++row){int y=newsY(d.height(),row);Hud::frame(d,24,y,d.width()-48,36);if(!Hud::dashboard())d.fillRect(24,y,3,36,Hud::ORANGE);d.drawFastVLine(200,y+5,26,Hud::LINE);}
 d.drawFastHLine(24,d.height()-42,d.width()-48,Hud::LINE);Hud::text(d,24,d.height()-32,"HAUPTSEITE OBEN / NEWS + SPORT",Hud::TEXT);
}
template<class Surface>void newsSource(Surface&d,int row,const char*source){int y=newsY(d.height(),row);d.fillRect(32,y+4,164,28,Hud::PANEL);if(Hud::dashboard())DashboardText::inBox(d,32,y+4,160,28,source,Hud::ORANGE);else Hud::fitText(d,32,y+4,160,source,Hud::ORANGE);}
template<class Surface>void result(Surface&d,int league,const Card&c,uint32_t now,bool offline){
 Rect r=card(d.width(),d.height(),league);Hud::frame(d,r.x,r.y,r.w,r.h);watermark(d,league,r);if(!Hud::dashboard())d.fillRect(r.x,r.y,3,r.h,Hud::ORANGE);if(Hud::dashboard())DashboardText::inBox(d,r.x+10,r.y,200,25,Leagues::names[league],Hud::ORANGE);else Hud::text(d,r.x+10,r.y+1,Leagues::names[league],Hud::ORANGE);
 char value[64];if(c.count)snprintf(value,sizeof(value),"%d-%d/%d",c.start+1,c.start+c.shown,c.count);else snprintf(value,sizeof(value),"--");if(Hud::dashboard())DashboardText::inBox(d,r.x+r.w-110,r.y,102,25,value,Hud::MUTED,0);else small(d,r.x+r.w-110,r.y+6,value,Hud::MUTED,102);
 if(!c.shown){small(d,r.x+12,r.y+38,c.error?"ABRUF FEHLER":offline?"OFFLINE":c.updated?"KEINE SPIELE IM ZEITFENSTER":"ERGEBNISSE LADEN ...",Hud::MUTED,r.w-24);return;}
 bool stale=offline||c.error||!c.updated||now-c.updated>240000;
 for(int row=0;row<ResultsPerCard;++row){int y=r.y+RowsTop+row*RowHeight;
  if(row>=c.shown){small(d,r.x+100,y,"--",Hud::MUTED);continue;}
  const auto&g=c.games[row];miniLogo(d,r.x+8,y+1,league,g.home);miniLogo(d,r.x+244,y+1,league,g.away);
  small(d,r.x+28,y,g.homeName,Hud::TEXT,56);small(d,r.x+180,y,g.awayName,Hud::TEXT,56);
  if(g.homeScore<0||g.awayScore<0)snprintf(value,sizeof(value),"-:-");else snprintf(value,sizeof(value),"%d:%d",g.homeScore,g.awayScore);
  small(d,r.x+100,y,value,g.state==2&&!stale?Hud::ORANGE:Hud::TEXT,64);
  char date[24];LeagueView::dateText(g.start,date,sizeof(date));snprintf(value,sizeof(value),"%s / %s",date,g.state==2?(stale?"LIVE ALT":"LIVE"):g.state==1?(stale?"ENDE ALT":"ENDE"):"START");small(d,r.x+272,y,value,stale?Hud::MUTED:Hud::TEXT,r.w-280);
 }
}
}
