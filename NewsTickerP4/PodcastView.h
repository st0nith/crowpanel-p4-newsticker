#pragma once
#include "HudTheme.h"
#include "PodcastModel.h"
namespace PodcastView {
struct Rect{int x,y,w,h;bool contains(int px,int py)const{return px>=x&&py>=y&&px<x+w&&py<y+h;}};
enum Button {None=-1,Previous=0,Toggle,Stop,Next,Quieter,Louder,Back30,Forward30,Home,Refresh,Subscription};
inline Rect button(int width,int height,int id){
 if(id<8){int col=id%4,w=(width-64-30)/4;return {32+col*(w+10),height-(id<4?196:126),w,54};}
 if(id==Home)return {32,height-56,140,38};
 if(id==Refresh)return {192,height-56,width-224,38};
 return {width-220,124,188,42};
}
inline Rect artwork(int width,int height){return height<800?Rect{Hud::cyber()?width-232:40,136,192,192}:Rect{(width-288)/2,228,288,288};}
inline int hit(int w,int h,int x,int y){for(int i=0;i<=Subscription;++i)if(button(w,h,i).contains(x,y))return i;return None;}
template<class Surface>void draw(Surface& d,const char* feed,const Podcasts::Catalog& catalog,int selected,const Podcasts::Playback& playback){
 Hud::base(d);d.fillRect(88,12,d.width()-276,80,Hud::BACKGROUND);
 Hud::text(d,92,16,"PODCAST // AUDIO",Hud::TEXT,2);Hud::text(d,92,62,"ABONNEMENTS / 09",Hud::MUTED);
 bool portrait=d.height()>800;int textX=portrait?40:Hud::cyber()?40:256;int contentWidth=(!portrait&&Hud::cyber())?d.width()-312:d.width()-textX-48;
 Hud::fitText(d,portrait?32:textX,128,d.width()-(portrait?280:textX+252),feed,Hud::ORANGE,2);
 const auto* ep=selected>=0&&selected<catalog.count?&catalog.episodes[selected]:nullptr;
 char meta[96];snprintf(meta,sizeof(meta),"FOLGE %02d / %02d  //  %s",ep?selected+1:0,catalog.count,ep?ep->date:"");
 Hud::fitText(d,portrait?32:textX,178,Hud::cyber()?contentWidth:d.width()-(portrait?64:textX+32),meta,Hud::MUTED);
 Hud::frame(d,24,216,d.width()-48,d.height()-466);
 const char* title=ep?ep->title:"Keine Folgen geladen. RSS-Abos im Webinterface pruefen.";
 // Wrap at complete words when possible, keeping all visible lines bounded.
 int max=contentWidth/SmoothFont::fonts[1].advance;size_t offset=0,len=strlen(title);
 for(int row=0;row<(d.height()<800?2:3)&&offset<len;++row){size_t n=len-offset;if(n>size_t(max)){n=max;size_t word=n;while(word>0&&title[offset+word]!=' ')--word;if(word>size_t(max/2))n=word;}char line[128];if(n>=sizeof(line))n=sizeof(line)-1;memcpy(line,title+offset,n);line[n]=0;Hud::text(d,textX,(portrait?536:228)+row*44,line,Hud::TEXT,2);offset+=n;while(title[offset]==' ')++offset;}
 Hud::fitText(d,textX,portrait?690:318,Hud::cyber()?contentWidth:d.width()-textX-40,catalog.status,Hud::MUTED);
 char state[160];snprintf(state,sizeof(state),"%s // %s",Podcasts::stateName(playback.state),(playback.state==Podcasts::State::Playing||playback.state==Podcasts::State::Paused)?playback.title:playback.message);
 Hud::fitText(d,32,d.height()-252,d.width()-64,state,playback.state==Podcasts::State::Error?Hud::TEXT:Hud::ORANGE);
 char position[40],duration[40],time[100];Podcasts::timeText(playback.elapsed,position,sizeof(position));Podcasts::timeText(playback.duration,duration,sizeof(duration));snprintf(time,sizeof(time),"%s / %s // VOL %u%%",position,duration,playback.volume);
 Hud::fitText(d,32,d.height()-226,d.width()-64,time,Hud::MUTED);
 if(portrait){int filled=playback.duration?int(uint64_t(playback.elapsed)*24/playback.duration):0;if(filled>24)filled=24;Hud::segments(d,40,736,d.width()-96,24,filled,Hud::ORANGE);}
 auto art=artwork(d.width(),d.height());Hud::frame(d,art.x-4,art.y-4,art.w+8,art.h+8);
 if(Hud::dashboard())DashboardText::inBox(d,art.x,art.y,art.w,art.h,"PODCAST",Hud::MUTED,1,true);else Hud::text(d,art.x+16,art.y+art.h/2-12,"PODCAST",Hud::MUTED);
 const char* labels[]={"< FOLGE",playback.state==Podcasts::State::Connecting?"VERBINDE":playback.state==Podcasts::State::Playing?"PAUSE":playback.state==Podcasts::State::Paused?"WEITER":"PLAY","STOP","FOLGE >","VOL -","VOL +","-30 SEK","+30 SEK","HAUPTSEITE","FEEDS LADEN","ABO WECHSELN"};
 for(int i=0;i<=Subscription;++i){auto r=button(d.width(),d.height(),i);if(Hud::dashboard())DashboardUI::button(d,r.x,r.y,r.w,r.h,i==Toggle);else{Hud::frame(d,r.x,r.y,r.w,r.h);if(i==Toggle)d.fillRect(r.x,r.y,r.w,r.h,Hud::ORANGE);}if(Hud::dashboard())DashboardText::inBox(d,r.x+10,r.y,r.w-20,r.h,labels[i],i==Toggle?Hud::ON_ACCENT:Hud::TEXT,1,true);else Hud::fitText(d,r.x+10,r.y+(r.h-26)/2,r.w-20,labels[i],i==Toggle?Hud::ON_ACCENT:Hud::TEXT);}
}
}
