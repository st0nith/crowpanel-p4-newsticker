#pragma once
#include <ArduinoJson.h>
#include "SportsModel.h"
#include "SportsParsers.h"
namespace Sports {
inline std::string stringValue(JsonVariantConst v) {const char* s=v.as<const char*>();return s?s:"";}
inline int scoreValue(JsonVariantConst v) {
  if(v.is<JsonObjectConst>()) {if(!v["value"].isNull())return v["value"].as<int>();return atoi(stringValue(v["displayValue"]).c_str());}
  if(v.is<const char*>())return atoi(v.as<const char*>());return v.as<int>();
}
template<class Input> inline bool espn(const Input& object,Matches& out,time_t now,const char* league) {
  JsonDocument filter,doc;
  filter["date"]=true;filter["timeValid"]=true;
  JsonObject c=filter["competitions"][0].to<JsonObject>();c["date"]=true;c["status"]=true;c["timeValid"]=true;
  JsonObject t=c["competitors"][0].to<JsonObject>();t["homeAway"]=true;t["score"]=true;t["team"]["abbreviation"]=true;t["team"]["displayName"]=true;
  filter["status"]=true;
  if(deserializeJson(doc,object,DeserializationOption::Filter(filter),DeserializationOption::NestingLimit(24)))return false;
  JsonObjectConst event=doc.as<JsonObjectConst>(),competition=event["competitions"][0];
  JsonObjectConst status=competition["status"];if(status.isNull())status=event["status"];
  Game g;g.start=date(stringValue(event["date"]));g.league=league;
  g.timeKnown=(event["timeValid"].isNull()||event["timeValid"].as<bool>())&&(competition["timeValid"].isNull()||competition["timeValid"].as<bool>());
  std::string state=stringValue(status["type"]["state"]),name=stringValue(status["type"]["name"]);
  if(name.find("CANCEL")!=std::string::npos || name.find("POSTPON")!=std::string::npos)return true;
  if(state=="in")g.state=Live;else if(state=="post" || status["type"]["completed"].as<bool>())g.state=Final;else g.state=Scheduled;
  std::string detail=stringValue(status["type"]["shortDetail"]);
  g.phase=g.state==Live?"LIVE // "+detail:g.state==Final?"ENDE // "+detail:g.timeKnown?"GEPLANT":"GEPLANT // ZEIT OFFEN";
  bool homeScore=false,awayScore=false;
  for(JsonObjectConst team:competition["competitors"].as<JsonArrayConst>()) {
    std::string label=stringValue(team["team"]["abbreviation"]);if(label.empty())label=stringValue(team["team"]["displayName"]);
    if(stringValue(team["homeAway"])=="home"){g.home=label;g.homeScore=scoreValue(team["score"]);homeScore=!team["score"].isNull();}
    else if(stringValue(team["homeAway"])=="away"){g.away=label;g.awayScore=scoreValue(team["score"]);awayScore=!team["score"].isNull();}
  }
  g.scored=g.state!=Scheduled && homeScore&&awayScore;g.valid=true;out.add(g,now);return true;
}
template<class Input> inline bool nhl(const Input& object,Matches& out,time_t now) {
  JsonDocument f,d;f["startTimeUTC"]=true;f["gameState"]=true;f["gameScheduleState"]=true;f["homeTeam"]["abbrev"]=true;f["homeTeam"]["score"]=true;
  f["awayTeam"]["abbrev"]=true;f["awayTeam"]["score"]=true;f["periodDescriptor"]=true;
  if(deserializeJson(d,object,DeserializationOption::Filter(f)))return false;
  if(stringValue(d["gameScheduleState"])=="PPD"||stringValue(d["gameScheduleState"])=="CNCL")return true;
  Game g;g.start=date(stringValue(d["startTimeUTC"]));g.league="NHL";std::string state=stringValue(d["gameState"]);
  if(state=="LIVE"||state=="CRIT")g.state=Live;
  else if(state=="OFF"||state=="FINAL")g.state=Final;
  else if(state=="FUT"||state=="PRE")g.state=Scheduled;else return true;
  g.home=stringValue(d["homeTeam"]["abbrev"]);g.away=stringValue(d["awayTeam"]["abbrev"]);
  g.homeScore=scoreValue(d["homeTeam"]["score"]);g.awayScore=scoreValue(d["awayTeam"]["score"]);
  g.scored=g.state!=Scheduled&&!d["homeTeam"]["score"].isNull()&&!d["awayTeam"]["score"].isNull();
  g.phase=g.state==Live?"LIVE":g.state==Final?"ENDE":"GEPLANT";
  int periodNumber=d["periodDescriptor"]["number"].as<int>();
  if(g.state==Live&&periodNumber>0)g.phase+=" // P"+std::to_string(periodNumber);
  std::string period=stringValue(d["periodDescriptor"]["periodType"]);if(period=="OT"||period=="SO")g.phase+=" // "+period;
  g.valid=true;out.add(g,now);return true;
}
template<class Input> inline bool del(const Input& object,Matches& out,time_t now) {
  JsonDocument d,f;
  for(const char* k:{"start_date","status","home","guest","results","actual_time_name"})f[k]=true;
  if(deserializeJson(d,object,DeserializationOption::Filter(f)))return false;
  if(d["home"]["id"].as<int>()!=11 && d["guest"]["id"].as<int>()!=11)return true;
  Game g;g.start=date(stringValue(d["start_date"]),true);g.league="DEL";
  auto state=stringValue(d["status"]);g.state=state=="LIVE"?Live:state=="AFTER_MATCH"?Final:Scheduled;
  if(state!="LIVE"&&state!="AFTER_MATCH"&&state!="BEFORE_MATCH")return true;
  g.home=stringValue(d["home"]["shortcut"]);g.away=stringValue(d["guest"]["shortcut"]);
  JsonObjectConst score=d["results"]["score"]["final"];
  g.homeScore=scoreValue(score["score_home"]);g.awayScore=scoreValue(score["score_guest"]);
  g.scored=g.state!=Scheduled&&!score["score_home"].isNull()&&!score["score_guest"].isNull();
  g.phase=g.state==Live?"LIVE // "+stringValue(d["actual_time_name"]):g.state==Final?"ENDE":"GEPLANT";
  if(d["results"]["shooting"].as<bool>())g.phase+=" // SO";else if(d["results"]["extra_time"].as<bool>())g.phase+=" // OT";
  g.valid=true;out.add(g,now);return true;
}
inline bool parseScore(const std::string& text,int& home,int& away) {
  std::string compact;for(char c:text)if(c!=' '&&c!='\r'&&c!='\n'&&c!='\t')compact+=c;
  return sscanf(compact.c_str(),"%d:%d",&home,&away)==2;
}
inline void del2(const std::string& html,const std::string& day,Matches& out,time_t now) {
  auto first=html.substr(0,html.find('>')+1);
  if(attr(first,"data-home")!="7"&&attr(first,"data-away")!="7")return;
  Game g;g.start=date(day+" "+classText(html,"games-meta-time"),true);g.league="DEL2";
  auto home=classTag(html,"games-team-home"),away=classTag(html,"games-team-away");
  g.home=attr(home,"title");g.away=attr(away,"title");
  // The short team names are stable, legible on a small display.
  auto hpos=html.find(home),apos=html.find(away);
  std::string hshort=classText(html,"d-md-none",hpos),ashort=classText(html,"d-md-none",apos);
  if(!hshort.empty())g.home=hshort;if(!ashort.empty())g.away=ashort;
  auto state=attr(first,"data-status");
  if(state=="played")g.state=Final;else if(state=="live")g.state=Live;else if(state=="upcoming")g.state=Scheduled;else return;
  g.scored=g.state!=Scheduled&&parseScore(classText(html,"games-score-value"),g.homeScore,g.awayScore);
  g.phase=g.state==Live?"LIVE // DEL2":g.state==Final?"ENDE":"GEPLANT";
  g.valid=true;out.add(g,now);
}
inline void haie(const std::string& html,Matches& out,time_t now) {
  Game g;auto tag=classTag(html,"match-list-item__date");g.start=date(attr(tag,"datetime"),true);
  auto home=html.find("match-list-item__home-team"),away=html.find("match-list-item__guest-team");
  if(home==std::string::npos||away==std::string::npos)return;
  g.home=classText(html,"match-list-item__team-name",home);g.away=classText(html,"match-list-item__team-name",away);
  std::string pairing=classText(html,"match-list-item__mobile-title");auto p=pairing.find(" vs. ");
  if(p!=std::string::npos){g.home=pairing.substr(0,p);g.away=pairing.substr(p+5);}
  g.league=html.find("Champions Hockey League")!=std::string::npos?"CHL":"DEL";
  g.scored=parseScore(classText(html,"match-list-item__score-result"),g.homeScore,g.awayScore);
  // A score in the calendar alone does not prove that a match has finished.
  g.state=g.scored?Result:Scheduled;g.phase=g.scored?"ERGEBNIS":"GEPLANT";g.valid=true;out.add(g,now);
}
}
