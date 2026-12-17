#pragma once
#include <string>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
namespace Sports {
enum State { Scheduled, Live, Final, Result };
struct Game {
  bool valid=false, scored=false, timeKnown=true;
  State state=Scheduled;
  time_t start=0;
  int homeScore=0,awayScore=0;
  std::string home,away,phase,league;
};
struct Matches {
  Game last,live,next;
  unsigned count=0;
  void add(const Game& g,time_t now) {
    if(!g.valid || !g.start || g.home.empty() || g.away.empty()) return;
    ++count;
    if(g.state==Live) { if(!live.valid || g.start>=live.start) live=g; }
    else if(g.state==Final || g.state==Result) { if(g.scored && (!last.valid || g.start>=last.start)) last=g; }
    else if(g.start>=now-6*3600 && (!next.valid || g.start<next.start)) next=g;
  }
};
inline time_t date(const std::string& s,bool local=false) {
  int y=0,m=0,d=0,h=0,min=0; char separator=0;
  if(sscanf(s.c_str(),"%d-%d-%d%c%d:%d",&y,&m,&d,&separator,&h,&min)<6 || y<2000 || m<1 || m>12 || d<1 || d>31 || h>23 || min>59) return 0;
  if(local) { std::tm t={};t.tm_year=y-1900;t.tm_mon=m-1;t.tm_mday=d;t.tm_hour=h;t.tm_min=min;t.tm_isdst=-1;return mktime(&t); }
  // UTC civil date -> Unix seconds, independent of the device's local timezone.
  y-=m<=2; int era=(y>=0?y:y-399)/400; unsigned yo=y-era*400;
  unsigned doy=(153*(m+(m>2?-3:9))+2)/5+d-1;
  long days=era*146097L+yo*365+yo/4-yo/100+doy-719468;
  return time_t(days)*86400+h*3600+min*60;
}
inline std::string shorten(std::string s,size_t limit) { if(s.size()>limit)s.resize(limit);return s; }
}
