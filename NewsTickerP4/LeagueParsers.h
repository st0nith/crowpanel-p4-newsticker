#pragma once
#include "LeagueModel.h"
#include "SportsAdapters.h"
namespace Leagues {
inline void setTeam(uint8_t league,Row&r){auto*t=LeagueAssets::find(league,r.team);if(t){r.group=t->group;copy(r.name,t->abbr);}}
inline bool espnGame(const char*raw,State&out,time_t now,int pastDays,int futureDays){
 JsonDocument d,f;f["id"]=true;f["date"]=true;f["status"]=true;auto c=f["competitions"][0].to<JsonObject>();c["status"]=true;c["timeValid"]=true;auto t=c["competitors"][0].to<JsonObject>();t["homeAway"]=true;t["score"]=true;t["team"]["id"]=true;t["team"]["abbreviation"]=true;
 if(deserializeJson(d,raw,DeserializationOption::Filter(f),DeserializationOption::NestingLimit(24)))return false;
 Game g;g.id=d["id"].as<uint32_t>();g.start=Sports::date(Sports::stringValue(d["date"]));if(g.start<now-int64_t(pastDays)*86400||g.start>now+int64_t(futureDays)*86400)return true;
 JsonObjectConst comp=d["competitions"][0],status=comp["status"];if(status.isNull())status=d["status"];
 auto state=Sports::stringValue(status["type"]["state"]),name=Sports::stringValue(status["type"]["name"]);
 if(name.find("POSTPON")!=std::string::npos||name.find("CANCEL")!=std::string::npos)return true;
 g.state=state=="in"?2:state=="post"?1:0;copy(g.phase,status["type"]["shortDetail"]|"GEPLANT");
 for(JsonObjectConst v:comp["competitors"].as<JsonArrayConst>()){
  bool home=Sports::stringValue(v["homeAway"])=="home";uint32_t id=v["team"]["id"].as<uint32_t>();int score=g.state&&!v["score"].isNull()?Sports::scoreValue(v["score"]):-1;
  if(home){g.home=id;g.homeScore=score;copy(g.homeName,v["team"]["abbreviation"]|"?");}else{g.away=id;g.awayScore=score;copy(g.awayName,v["team"]["abbreviation"]|"?");}
 }
 out.addGame(g);return true;
}
inline bool espnRow(const char*raw,uint8_t league,State&out){
 JsonDocument d,f;f["team"]["id"]=true;f["team"]["abbreviation"]=true;auto stat=f["stats"][0].to<JsonObject>();stat["name"]=true;stat["value"]=true;stat["displayValue"]=true;
 if(deserializeJson(d,raw,DeserializationOption::Filter(f),DeserializationOption::NestingLimit(24)))return false;
 Row r;r.team=d["team"]["id"].as<uint32_t>();copy(r.name,d["team"]["abbreviation"]|"?");
 for(JsonObjectConst s:d["stats"].as<JsonArrayConst>()){
  const char*n=s["name"]|"";int v=s["value"].as<int>();
  if(!strcmp(n,"gamesPlayed"))r.played=v;else if(!strcmp(n,"wins"))r.wins=v;else if(!strcmp(n,"losses"))r.losses=v;else if(!strcmp(n,"ties"))r.ties=v;else if(!strcmp(n,"otLosses"))r.ot=v;else if(!strcmp(n,"points"))r.points=v;else if(!strcmp(n,"winPercent"))copy(r.pct,s["displayValue"]|"--");else if(!strcmp(n,league==Bundesliga?"rank":"playoffSeed"))r.rank=v;
 }
 if(!r.played)r.played=r.wins+r.losses+r.ties;setTeam(league,r);out.addRow(r);return true;
}
inline bool delGame(const char*raw,State&out,time_t now,int pastDays=7,int futureDays=3){
 JsonDocument d;if(deserializeJson(d,raw))return false;
 Game g;g.id=d["id"].as<uint32_t>();g.start=Sports::date(Sports::stringValue(d["start_date"]),true);if(g.start<now-int64_t(pastDays)*86400||g.start>now+int64_t(futureDays)*86400)return true;
 auto s=Sports::stringValue(d["status"]);if(s!="LIVE"&&s!="AFTER_MATCH"&&s!="BEFORE_MATCH")return true;
 g.state=s=="LIVE"?2:s=="AFTER_MATCH"?1:0;g.home=d["home"]["id"].as<uint32_t>();g.away=d["guest"]["id"].as<uint32_t>();copy(g.homeName,d["home"]["shortcut"]|"?");copy(g.awayName,d["guest"]["shortcut"]|"?");
 if(g.state){g.homeScore=d["results"]["score"]["final"]["score_home"].isNull()?-1:Sports::scoreValue(d["results"]["score"]["final"]["score_home"]);g.awayScore=d["results"]["score"]["final"]["score_guest"].isNull()?-1:Sports::scoreValue(d["results"]["score"]["final"]["score_guest"]);}
 copy(g.phase,g.state==2?"LIVE":g.state==1?"ENDE":"GEPLANT");out.addGame(g);return true;
}
inline bool delRow(const char*raw,State&out){JsonDocument d;if(deserializeJson(d,raw))return false;Row r;r.team=d["id"].as<uint32_t>();r.rank=d["position"].as<uint8_t>();r.played=d["games"].as<int>();r.points=d["points"].as<int>();r.wins=d["wins"].as<int>()+d["winsOt"].as<int>();r.losses=d["losses"].as<int>();r.ot=d["lossesOt"].as<int>();copy(r.name,d["shortcut"]|"?");out.addRow(r);return true;}
inline bool del2Row(const std::string&raw,State&out){
 if(raw.find("standings-team")==std::string::npos)return true;
 std::string cells[18];int count=0;size_t p=0;
 while(count<18&&(p=raw.find("<td",p))!=std::string::npos){size_t b=raw.find('>',p),e=raw.find("</td>",b);if(e==std::string::npos)return false;cells[count++]=Sports::stripHtml(raw.substr(b+1,e-b-1));p=e+5;}
 if(count<14)return false;Row r;auto tag=Sports::classTag(raw,"standings-team");auto a=raw.find("/clubs/"),b=raw.find('"',a);auto link=raw.substr(a,b-a);auto underscore=link.rfind('_');if(underscore==std::string::npos)return false;r.team=atoi(link.c_str()+underscore+1);
 r.rank=atoi(cells[0].c_str());r.played=atoi(cells[3].c_str());r.points=atoi(cells[6].c_str());r.wins=atoi(cells[8].c_str())+atoi(cells[9].c_str())+atoi(cells[10].c_str());r.losses=atoi(cells[13].c_str());r.ot=atoi(cells[11].c_str())+atoi(cells[12].c_str());setTeam(DEL2,r);out.addRow(r);return true;
}
inline void del2Game(const std::string&raw,const std::string&day,State&out,time_t now,int pastDays=7,int futureDays=3){
 auto tag=raw.substr(0,raw.find('>')+1);Game g;g.start=Sports::date(day+" "+Sports::classText(raw,"games-meta-time"),true);if(g.start<now-int64_t(pastDays)*86400||g.start>now+int64_t(futureDays)*86400)return;
 g.home=atoi(Sports::attr(tag,"data-home").c_str());g.away=atoi(Sports::attr(tag,"data-away").c_str());g.id=(uint32_t(g.home)<<16)|g.away;
 auto status=Sports::attr(tag,"data-status");if(status!="played"&&status!="live"&&status!="upcoming")return;g.state=status=="live"?2:status=="played"?1:0;
 if(g.state) {int h,a;if(Sports::parseScore(Sports::classText(raw,"games-score-value"),h,a)){g.homeScore=h;g.awayScore=a;}}
 auto*h=LeagueAssets::find(DEL2,g.home),*a=LeagueAssets::find(DEL2,g.away);copy(g.homeName,h?h->abbr:"?");copy(g.awayName,a?a->abbr:"?");copy(g.phase,g.state==2?"LIVE":g.state==1?"ENDE":"GEPLANT");out.addGame(g);
}
// Only one bounded table row is retained, independent of document size.
class TableRows {
 std::string tag,row;bool inTag=false,collect=false;std::function<void(const std::string&)>emit;
public:bool overflow=false;unsigned records=0;
 explicit TableRows(std::function<void(const std::string&)>f):emit(f){}
 void put(char c){
  if(inTag){if(tag.size()<4096)tag+=c;else overflow=true;if(c=='>'){inTag=false;if(tag.compare(0,3,"<tr")==0&&(tag.size()==3||tag[3]=='>'||tag[3]==' ')){collect=true;row=tag;}else if(collect){if(row.size()+tag.size()<16384)row+=tag;else overflow=true;if(tag=="</tr>"){emit(row);++records;collect=false;row.clear();}}}}
  else if(c=='<'){inTag=true;tag="<";}else if(collect){if(row.size()<16384)row+=c;else overflow=true;}
 }
};
}
