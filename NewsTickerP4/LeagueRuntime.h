#pragma once
// Included after the bounded HTTP transport. All network work stays in feedWorker.
void initLeagues(){
 auto*memory=static_cast<uint8_t*>(heap_caps_malloc(sizeof(Leagues::State)*9,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
 if(!memory){Serial.println("Ligaseiten: PSRAM nicht verfuegbar");return;}
 leagueStates=reinterpret_cast<Leagues::State*>(memory);
 for(int i=0;i<9;++i)new(memory+sizeof(Leagues::State)*i)Leagues::State();
 leagueScratch=leagueStates+6;leagueSnapshot=leagueStates+7;leagueDay=leagueStates+8;
}
String leagueEspnPath(uint8_t l){return l==Leagues::NHL?"hockey/nhl":l==Leagues::NBA?"basketball/nba":l==Leagues::NFL?"football/nfl":"soccer/ger.1";}
void refreshLeague(uint8_t l,bool tableDue){
 if(!leagueStates)return;workerStage=8+l;time_t now=time(nullptr);auto&next=*leagueScratch;
 next.gameCount=0;next.rowCount=0;next.truncated=false;bool parseOK=true,gamesOK=false,tableOK=false,gamesPartial=false;
 if(l==Leagues::DEL||l==Leagues::DEL2){
  struct tm local;localtime_r(&now,&local);int season=local.tm_year+1900-(local.tm_mon<7?1:0);
  if(l==Leagues::DEL){
   Sports::JsonObjects parser("matches",[&](const char*raw){if(!Leagues::delGame(raw,next,now))parseOK=false;},4096);
   gamesOK=sportsHttp("https://s3.eu-west-1.amazonaws.com/de.hokejovyzapis.cz/league-matches/"+String(season)+"/1.json",[&](char c){parser.put(c);})&&!parser.overflow&&parser.complete&&parseOK;
   if(local.tm_mon>=2&&local.tm_mon<=5){Sports::JsonObjects playoffs("matches",[&](const char*raw){Leagues::delGame(raw,next,now);},4096);sportsHttp("https://s3.eu-west-1.amazonaws.com/de.hokejovyzapis.cz/league-matches/"+String(season)+"/3.json",[&](char c){playoffs.put(c);});}
  }else{
   unsigned records=0;Sports::HtmlRecords parser([&](const std::string&raw,const std::string&day){++records;Leagues::del2Game(raw,day,next,now);});
   gamesOK=sportsHttp("https://www.del-2.org/spielplan/",[&](char c){parser.put(c);})&&!parser.overflow&&records>0;
  }
  if(tableDue){parseOK=true;
   if(l==Leagues::DEL){Sports::JsonObjects parser("table",[&](const char*raw){if(!Leagues::delRow(raw,next))parseOK=false;},4096);tableOK=sportsHttp("https://s3.eu-west-1.amazonaws.com/de.hokejovyzapis.cz/tables/"+String(season)+"/1.json",[&](char c){parser.put(c);})&&!parser.overflow&&parser.complete&&parseOK;}
   else{Leagues::TableRows parser([&](const std::string&raw){if(!Leagues::del2Row(raw,next))parseOK=false;});tableOK=sportsHttp("https://www.del-2.org/tabelle/",[&](char c){parser.put(c);})&&!parser.overflow&&parseOK;}
  }
 }else{
  // ESPN accepts individual dates consistently. Cache the history in PSRAM:
  // first load/15-min rebuild: seven days; normal live refresh: today+yesterday.
  static uint32_t historyAt[6]={};bool history=!historyAt[l]||millis()-historyAt[l]>=900000;
  xSemaphoreTake(guard,portMAX_DELAY);auto&old=leagueStates[l];
  for(int i=0;i<old.gameCount;++i)if(old.games[i].start>=now-7*86400LL&&old.games[i].start<=now+3*86400LL)next.addGame(old.games[i]);
  xSemaphoreGive(guard);
  bool any=false,all=true;
  for(int day=0;day<(history?8:2);++day){
   time_t stamp=now-day*86400LL;struct tm calendar;gmtime_r(&stamp,&calendar);char date[12];strftime(date,sizeof(date),"%Y%m%d",&calendar);uint32_t sourceDay=strtoul(date,nullptr,10);leagueDay->gameCount=0;leagueDay->truncated=false;parseOK=true;
   Sports::JsonObjects parser("events",[&](const char*raw){if(!Leagues::espnGame(raw,*leagueDay,now,7,3))parseOK=false;},65536);
   bool ok=sportsHttp("https://site.api.espn.com/apis/site/v2/sports/"+leagueEspnPath(l)+"/scoreboard?limit=1000&dates="+date,[&](char c){parser.put(c);})&&!parser.overflow&&parser.complete&&parseOK;
   if(ok){next.replaceDay(sourceDay,*leagueDay);any=true;}else all=false;
   vTaskDelay(pdMS_TO_TICKS(20));
  }
  gamesOK=any;gamesPartial=!all;if(history&&all)historyAt[l]=millis();
  if(tableDue){parseOK=true;Sports::JsonObjects parser("entries",[&](const char*raw){if(!Leagues::espnRow(raw,l,next))parseOK=false;},16384);
   tableOK=sportsHttp("https://site.api.espn.com/apis/v2/sports/"+leagueEspnPath(l)+"/standings",[&](char c){parser.put(c);})&&!parser.overflow&&parser.complete&&parseOK;
  }
 }
 next.sortRows();xSemaphoreTake(guard,portMAX_DELAY);auto&dest=leagueStates[l];
 if(gamesOK){memcpy(dest.games,next.games,sizeof(next.games));dest.gameCount=next.gameCount;dest.gamesUpdated=millis();dest.truncated=next.truncated;}dest.gamesError=!gamesOK||gamesPartial;
 if(tableDue){tableOK=tableOK&&next.rowCount>0;if(tableOK){memcpy(dest.rows,next.rows,sizeof(next.rows));dest.rowCount=next.rowCount;dest.tableUpdated=millis();}dest.tableError=!tableOK;}
 ++leagueGeneration[l];xSemaphoreGive(guard);workerStage=0;
}
void pollLeagueWorker(){
 if(NetworkGate::audioUrgent.load()||!leagueStates||WiFi.status()!=WL_CONNECTED||time(nullptr)<1700000000)return;
 static uint32_t attempted[6]={},tableAttempt[6]={};static uint8_t cursor=0;static uint32_t refreshSeen=0;
 if(refreshSeen!=leagueRefresh.load()){refreshSeen=leagueRefresh.load();memset(attempted,0,sizeof(attempted));memset(tableAttempt,0,sizeof(tableAttempt));}
 uint32_t now=millis();uint8_t focus=leagueFocus.load(),selected=255;
 if(focus<6&&(!attempted[focus]||now-attempted[focus]>=60000))selected=focus;
 else for(int i=0;i<6;++i){uint8_t l=(cursor+i)%6;if(!attempted[l]||now-attempted[l]>=(focus==254?60000UL:180000UL)){selected=l;cursor=(l+1)%6;break;}}
 if(selected>=6)return;
 bool tableDue=!tableAttempt[selected]||now-tableAttempt[selected]>=300000;
 attempted[selected]=now;if(tableDue)tableAttempt[selected]=now;refreshLeague(selected,tableDue);attempted[selected]=millis();if(tableDue)tableAttempt[selected]=millis();
}
void drawLeaguePage(){
 uint8_t l=activePage-DisplayPages::NHL;if(l>=6)return;
 static uint8_t previous=255;static uint32_t turn=0,turnedAt=0,rendered=0,lastDraw=0;
 uint32_t now=millis(),revision=leagueGeneration[l].load();bool dirty=pageDirty||previous!=l;
 if(dirty){turn=0;turnedAt=now;}
 if(now-turnedAt>=8000){++turn;turnedAt=now;dirty=true;}
 if(!dirty&&revision==rendered&&now-lastDraw<5000)return;
 previous=l;rendered=revision;lastDraw=now;
 if(!leagueStates){Hud::base(tft);smallText(32,180,"LIGASEITEN: PSRAM NICHT VERFUEGBAR");smallText(32,230,"Arduino: PSRAM Enabled pruefen");pageDirty=false;return;}
 xSemaphoreTake(guard,portMAX_DELAY);memcpy(leagueSnapshot,&leagueStates[l],sizeof(Leagues::State));xSemaphoreGive(guard);
 LeagueView::draw(tft,l,*leagueSnapshot,turn,now,WiFi.status()!=WL_CONNECTED);
 time_t epoch=time(nullptr);struct tm local;char clock[10]="--:--";if(localtime_r(&epoch,&local))strftime(clock,sizeof(clock),"%H:%M",&local);Hud::clock(tft,clock);pageDirty=false;
}
