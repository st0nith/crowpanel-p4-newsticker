#pragma once
#include "HaieChl.h"
#include "GoalEvents.h"
void enqueueGoalSound(uint8_t kind);
GoalEvents::Tracker goalTracker;
Favorites::Entry*favoriteEntries=nullptr;
Favorites::Entry favoriteSnapshot[Favorites::Count];
std::atomic<uint32_t>favoriteGeneration{0};std::atomic<bool>favoriteFocus{false};
void initFavorites(){auto*p=heap_caps_malloc(sizeof(Favorites::Entry)*Favorites::Count,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(p){favoriteEntries=static_cast<Favorites::Entry*>(p);for(int i=0;i<Favorites::Count;++i)new(favoriteEntries+i)Favorites::Entry();}}
bool refreshFavorite(uint8_t index){
 static uint32_t historyAt[Favorites::Count]{},refreshSeen=0;
 if(refreshSeen!=leagueRefresh.load()){refreshSeen=leagueRefresh.load();memset(historyAt,0,sizeof(historyAt));}
 const auto&t=Favorites::teams[index];Favorites::Entry fresh,previous;time_t now=time(nullptr);bool all=true;
 xSemaphoreTake(guard,portMAX_DELAY);previous=favoriteEntries[index];xSemaphoreGive(guard);
 workerStage=14+index;
 if(index<2){
  if(!leagueScratch){workerStage=0;return false;}auto&scratch=*leagueScratch;unsigned records=0;bool parseOK=true;
  struct tm local{};localtime_r(&now,&local);int season=local.tm_year+1900-(local.tm_mon<7?1:0);
  if(index==0){
   for(int type=1;type<=3;type+=2){if(type==3&&(local.tm_mon<2||local.tm_mon>5))continue;
    Sports::JsonObjects parser("matches",[&](const char*raw){++records;scratch.gameCount=0;if(!Leagues::delGame(raw,scratch,now,550,550))parseOK=false;for(int j=0;j<scratch.gameCount;++j)fresh.add(scratch.games[j],t.id,now);},4096);
    bool ok=sportsHttp("https://s3.eu-west-1.amazonaws.com/de.hokejovyzapis.cz/league-matches/"+String(season)+"/"+String(type)+".json",[&](char c){parser.put(c);})&&!parser.overflow&&parser.complete&&parseOK;all&=ok;
   }
   HaieChl::Candidate candidate;bool gotHero=false;
   HaieChl::Blocks calendar("article","match-list-item",[&](const std::string&raw){HaieChl::calendar(raw,fresh,candidate,now);});
   bool chlOK=sportsHttp("https://www.haie.de/saison/spielplan/",[&](char c){calendar.put(c);})&&!calendar.overflow&&calendar.records>0;
   if(chlOK&&candidate.game.start){HaieChl::Blocks hero("div","liveticker-hero__content",[&](const std::string&raw){if(HaieChl::hero(raw,candidate.game))gotHero=true;});chlOK=sportsHttp(candidate.url,[&](char c){hero.put(c);})&&!hero.overflow&&gotHero;if(chlOK)fresh.add(candidate.game,11,now);}
   all&=chlOK;
  }else{
   Sports::HtmlRecords parser([&](const std::string&raw,const std::string&day){++records;scratch.gameCount=0;Leagues::del2Game(raw,day,scratch,now,550,550);for(int j=0;j<scratch.gameCount;++j)fresh.add(scratch.games[j],t.id,now);});all=sportsHttp("https://www.del-2.org/spielplan/",[&](char c){parser.put(c);})&&!parser.overflow;
  }all&=records>0;
 }else{
  bool full=index==2||index==3||!historyAt[index]||millis()-historyAt[index]>=3600000UL||!previous.next.start||previous.next.start<=now;
  if(!full){
   fresh=previous;fresh.live={};fresh.error=false;
   for(int day=1;day>=0;--day){time_t stamp=now-day*86400LL;struct tm utc{};gmtime_r(&stamp,&utc);char date[12];strftime(date,sizeof(date),"%Y%m%d",&utc);bool parseOK=true;
    Sports::JsonObjects parser("events",[&](const char*raw){if(!Favorites::espn(raw,fresh,t.id,now))parseOK=false;},65536);
    bool ok=sportsHttp("https://site.api.espn.com/apis/site/v2/sports/"+String(t.path)+"/scoreboard?limit=1000&dates="+date,[&](char c){parser.put(c);})&&!parser.overflow&&parser.complete&&parseOK;all&=ok;
   }
  }else{
  auto fetch=[&](const String&extra){bool parseOK=true;Sports::JsonObjects parser("events",[&](const char*raw){if(!Favorites::espn(raw,fresh,t.id,now))parseOK=false;},65536);return sportsHttp("https://site.api.espn.com/apis/site/v2/sports/"+String(t.path)+"/teams/"+String(t.id)+"/schedule"+extra,[&](char c){parser.put(c);})&&!parser.overflow&&parser.complete&&parseOK;};
  all=fetch("");
  if(index==2||index==3)all=fetch("?fixture=true")&&all;
  // Baseball's default endpoint changes to the next season during winter.
  if(index==5){struct tm utc{};gmtime_r(&now,&utc);int year=utc.tm_year+1900;all=fetch("?season="+String(year))&&all;if(!fresh.last[1].start)all=fetch("?season="+String(year-1))&&all;}
  // Preserve previous-season finals around the NHL/NBA/NFL season boundary.
  else if(!fresh.last[1].start){struct tm utc{};gmtime_r(&now,&utc);int year=utc.tm_year+1900;all=fetch("?season="+String(year))&&all;if(!fresh.last[1].start)all=fetch("?season="+String(year-1))&&all;}
  if(all)historyAt[index]=millis();
  }
 }
 int sound=all?goalTracker.observe(index,previous,fresh,millis()):0;
 xSemaphoreTake(guard,portMAX_DELAY);if(all){fresh.updated=millis();favoriteEntries[index]=fresh;}else favoriteEntries[index].error=true;++favoriteGeneration;xSemaphoreGive(guard);workerStage=0;if(sound)enqueueGoalSound(sound);return all;
}
bool pollFavoritesWorker(){
 if(!favoriteEntries||NetworkGate::audioUrgent.load()||WiFi.status()!=WL_CONNECTED||time(nullptr)<1700000000)return false;
 static uint32_t attempted[Favorites::Count]{},seen=0;static uint8_t cursor=0;
 if(seen!=leagueRefresh.load()){seen=leagueRefresh.load();memset(attempted,0,sizeof(attempted));}
 // Only fetch once the new page has been opened; then retain a low-rate background refresh.
 static bool started=false;if(favoriteFocus.load())started=true;if(!started)return false;
 uint32_t now=millis(),period=favoriteFocus.load()?60000UL:300000UL;
 for(int n=0;n<Favorites::Count;++n){int i=(cursor+n)%Favorites::Count;if(!attempted[i]||now-attempted[i]>=(favoriteFocus.load()&&favoriteEntries[i].live.start?15000UL:period)){cursor=(i+1)%Favorites::Count;attempted[i]=now;refreshFavorite(i);attempted[i]=millis();return true;}}return false;
}
void drawFavoritesPage(uint32_t now){
 static uint32_t rendered=UINT32_MAX,last=0;if(!pageDirty&&rendered==favoriteGeneration.load()&&now-last<5000)return;
 if(!favoriteEntries){Hud::base(tft);smallText(32,180,"FAVORITEN: PSRAM NICHT VERFUEGBAR");pageDirty=false;return;}
 xSemaphoreTake(guard,portMAX_DELAY);memcpy(favoriteSnapshot,favoriteEntries,sizeof(favoriteSnapshot));rendered=favoriteGeneration.load();xSemaphoreGive(guard);
 FavoritesView::draw(tft,favoriteSnapshot,now,WiFi.status()!=WL_CONNECTED);time_t epoch=time(nullptr);struct tm local{};char clock[10]="--:--";if(localtime_r(&epoch,&local))strftime(clock,sizeof(clock),"%H:%M",&local);Hud::clock(tft,clock);last=now;pageDirty=false;
}
