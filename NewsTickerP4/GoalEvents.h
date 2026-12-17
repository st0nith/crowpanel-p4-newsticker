#pragma once
#include "FavoritesModel.h"
namespace GoalEvents {
struct Seen{uint32_t id=0;int64_t start=0;uint8_t sport=0;int home=-1,away=-1;};
struct Tracker{
 Seen seen[16]{};uint8_t cursor=0;
 int observe(int index,const Favorites::Entry&old,const Favorites::Entry&fresh,uint32_t now){
  int sport=index==0||index==1||index==6||index==7?1:index==2||index==3?2:0;if(!sport)return 0;
  const Leagues::Game*g=fresh.live.start?&fresh.live:nullptr;
  if(!g&&old.live.start)for(const auto&last:fresh.last)if(last.id==old.live.id&&last.start==old.live.start)g=&last;
  if(!g||g->homeScore<0||g->awayScore<0)return 0;
  Seen*record=nullptr;for(auto&s:seen)if(s.id==g->id&&s.start==g->start&&s.sport==sport){record=&s;break;}
  if(!record){record=&seen[cursor++%16];*record={g->id,g->start,uint8_t(sport),g->homeScore,g->awayScore};return 0;}
  bool valid=old.live.id==g->id&&old.live.start==g->start&&!Favorites::stale(old,now,false)&&old.live.homeScore>=0&&old.live.awayScore>=0;
  bool increased=g->homeScore>record->home||g->awayScore>record->away;
  if(g->homeScore>record->home)record->home=g->homeScore;if(g->awayScore>record->away)record->away=g->awayScore;
  return valid&&increased?sport:0;
 }
};
}
