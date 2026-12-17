#pragma once
#include <stdint.h>
#include <cstring>
#include <cstdio>
#include <algorithm>
#include "LeagueAssets.h"
namespace Leagues {
enum : uint8_t { NHL,DEL,DEL2,Bundesliga,NFL,NBA,Count };
static const char* const names[]={"NHL","DEL","DEL2","BUNDESLIGA","NFL","NBA"};
static const char* const slugs[]={"nhl","del","del2","bundesliga","nfl","nba"};
constexpr int MaxGames=128,MaxTeams=40;
template<size_t N>inline void copy(char(&dest)[N],const char* s){snprintf(dest,N,"%s",s?s:"");}
struct Game {uint32_t id=0,sourceDay=0;int64_t start=0;uint32_t home=0,away=0;int16_t homeScore=-1,awayScore=-1;uint8_t state=0;char homeName[12]={},awayName[12]={},phase[26]={};};
struct Row {uint32_t team=0;uint8_t rank=0,group=0;int16_t played=0,wins=0,losses=0,ties=0,ot=0,points=0;char pct[8]={},name[16]={};};
struct State {
 Game games[MaxGames];Row rows[MaxTeams];uint16_t gameCount=0;uint8_t rowCount=0;uint32_t gamesUpdated=0,tableUpdated=0;bool gamesError=false,tableError=false,truncated=false;
 void addGame(const Game& g){
  if(!g.start||!g.home||!g.away)return;
  for(int i=0;i<gameCount;++i)if(games[i].id==g.id&&games[i].start==g.start){for(int j=i+1;j<gameCount;++j)games[j-1]=games[j];--gameCount;break;}
  auto before=[](const Game&a,const Game&b){if(a.state!=b.state)return a.state>b.state;return a.state==1?a.start>b.start:a.start<b.start;};
  int pos=0;while(pos<gameCount&&!before(g,games[pos]))++pos;
  if(pos>=MaxGames){truncated=true;return;}if(gameCount<MaxGames)++gameCount;else truncated=true;
  for(int i=gameCount-1;i>pos;--i)games[i]=games[i-1];games[pos]=g;
 }
 void replaceDay(uint32_t sourceDay,const State&fresh){
  int keep=0;for(int i=0;i<gameCount;++i)if(games[i].sourceDay!=sourceDay)games[keep++]=games[i];gameCount=keep;
  for(int i=0;i<fresh.gameCount;++i){Game g=fresh.games[i];g.sourceDay=sourceDay;addGame(g);}truncated|=fresh.truncated;
 }
 void addRow(const Row&r){if(!r.team)return;for(int i=0;i<rowCount;++i)if(rows[i].team==r.team){rows[i]=r;return;}if(rowCount<MaxTeams)rows[rowCount++]=r;else truncated=true;}
 void sortRows(){std::sort(rows,rows+rowCount,[](const Row&a,const Row&b){if(a.group!=b.group)return a.group<b.group;if(a.rank!=b.rank)return a.rank<b.rank;return a.team<b.team;});}
};
inline const char* groupName(uint8_t league,uint8_t group){return league==NFL?(group?"NFC":"AFC"):(league==NHL||league==NBA)?(group?"WEST":"OST"):"GESAMT";}
inline int pages(int total,int per){return total?((total+per-1)/per):1;}
}
