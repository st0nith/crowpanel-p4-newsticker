#pragma once
#include "FavoritesModel.h"
#include "SportsAdapters.h"
namespace Favorites {
inline bool espn(const char*raw,Entry&out,uint32_t team,time_t now){
 JsonDocument d,f;f["id"]=true;f["date"]=true;f["timeValid"]=true;f["status"]=true;
 auto c=f["competitions"][0].to<JsonObject>();c["status"]["type"]=true;c["timeValid"]=true;
 auto t=c["competitors"][0].to<JsonObject>();t["homeAway"]=true;t["score"]=true;t["team"]["id"]=true;t["team"]["abbreviation"]=true;
 if(deserializeJson(d,raw,DeserializationOption::Filter(f),DeserializationOption::NestingLimit(24)))return false;
 Leagues::Game g;g.id=d["id"].as<uint32_t>();g.start=Sports::date(Sports::stringValue(d["date"]));
 JsonObjectConst comp=d["competitions"][0],status=comp["status"];if(status.isNull())status=d["status"];
 auto name=Sports::stringValue(status["type"]["name"]),state=Sports::stringValue(status["type"]["state"]);
 if(name.find("POSTPON")!=std::string::npos||name.find("CANCEL")!=std::string::npos||name.find("SUSPEND")!=std::string::npos)return true;
 if(state!="pre"&&state!="post"&&state!="in")return true;g.state=state=="in"?2:state=="post"?1:0;
 Leagues::copy(g.phase,status["type"]["shortDetail"]|"ZEIT OFFEN");
 if((!d["timeValid"].isNull()&&!d["timeValid"].as<bool>())||(!comp["timeValid"].isNull()&&!comp["timeValid"].as<bool>()))Leagues::copy(g.phase,"ZEIT OFFEN");
 for(JsonObjectConst v:comp["competitors"].as<JsonArrayConst>()){
  bool home=Sports::stringValue(v["homeAway"])=="home";auto id=v["team"]["id"].as<uint32_t>();int score=g.state&&!v["score"].isNull()?Sports::scoreValue(v["score"]):-1;
  if(home){g.home=id;g.homeScore=score;Leagues::copy(g.homeName,v["team"]["abbreviation"]|"?");}else{g.away=id;g.awayScore=score;Leagues::copy(g.awayName,v["team"]["abbreviation"]|"?");}
 }
 out.add(g,team,now);return true;
}
}
