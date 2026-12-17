#pragma once
#include "LeagueModel.h"
namespace Favorites {
constexpr int Count=9;
struct Team{const char*name;uint8_t league;uint32_t id;const char*path;};
static const Team teams[]={
 {"KOELNER HAIE",Leagues::DEL,11,nullptr},{"DUESSELDORFER EG",Leagues::DEL2,7,nullptr},
 {"1. FC NUERNBERG",255,269,"soccer/all"},{"SCHALKE 04",255,133,"soccer/all"},
 {"CHICAGO BULLS",Leagues::NBA,4,"basketball/nba"},{"NEW YORK METS",255,21,"baseball/mlb"},
 {"PITTSBURGH PENGUINS",Leagues::NHL,16,"hockey/nhl"},{"SEATTLE KRAKEN",Leagues::NHL,124292,"hockey/nhl"},{"PITTSBURGH STEELERS",Leagues::NFL,23,"football/nfl"}};
struct Entry{
 Leagues::Game last[2]{},live{},next{};uint32_t updated=0;bool error=false;
 void add(const Leagues::Game&g,uint32_t team,int64_t now){
  if(!g.start||!g.home||!g.away||(g.home!=team&&g.away!=team))return;
  if(g.state==2){if(!live.start||g.start>live.start||g.id==live.id)live=g;}
  else if(g.state==1&&g.start<=now&&g.homeScore>=0&&g.awayScore>=0){
   if(g.id==last[0].id&&g.start==last[0].start){last[0]=g;return;}if(g.id==last[1].id&&g.start==last[1].start){last[1]=g;return;}
   if(!last[0].start||g.start>last[0].start){last[1]=last[0];last[0]=g;}else if(!last[1].start||g.start>last[1].start)last[1]=g;
  }else if(g.state==0&&g.start>=now&&(!next.start||g.start<next.start))next=g;
 }
};
// Older data is retained on failed requests, but is always explicitly stale.
inline bool stale(const Entry&e,uint32_t now,bool offline){return offline||e.error||!e.updated||uint32_t(now-e.updated)>180000;}
}
