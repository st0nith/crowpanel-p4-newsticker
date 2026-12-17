#pragma once
#include "FavoritesModel.h"
#include "SportsAdapters.h"
namespace HaieChl {
// Only the selected HTML block is retained; advertisements and scripts stay out.
class Blocks{
 std::string root,cls,tag,block;std::function<void(const std::string&)>emit;bool inTag=false,collect=false;char quote=0;int depth=0;
public:bool overflow=false;unsigned records=0;
 Blocks(const char*r,const char*c,std::function<void(const std::string&)>fn):root(r),cls(c),emit(fn){}
 void put(char c){
  if(inTag){if(tag.size()<4096)tag+=c;else if(collect)overflow=true;if(quote){if(c==quote)quote=0;}else if(c=='\''||c=='"')quote=c;else if(c=='>'){
   inTag=false;auto name=Sports::tagName(tag);bool closing=tag.size()>1&&tag[1]=='/';
   if(collect){if(block.size()+tag.size()<=16384)block+=tag;else overflow=true;if(name==root){depth+=closing?-1:1;if(!depth){if(!overflow){emit(block);++records;}collect=false;block.clear();}}}
   else if(!closing&&name==root&&(Sports::attr(tag,"class")+" ").find(cls+" ")!=std::string::npos){collect=true;depth=1;block=tag;}
  }}else if(c=='<'){inTag=true;tag="<";quote=0;}else if(collect){if(block.size()<16384)block+=c;else overflow=true;}
 }
};
inline uint32_t hash(const std::string&s){uint32_t h=2166136261u;for(unsigned char c:s)h=(h^c)*16777619u;return h|0x80000000u;}
struct Candidate{Leagues::Game game{};char url[256]{};};
inline bool calendar(const std::string&raw,Favorites::Entry&out,Candidate&candidate,time_t now){
 if(raw.find("Champions Hockey League")==std::string::npos)return false;
 auto date=Sports::classTag(raw,"match-list-item__date");Leagues::Game g;g.start=Sports::date(Sports::attr(date,"datetime"),true);if(!g.start)return false;
 auto pairing=Sports::classText(raw,"match-list-item__mobile-title");auto split=pairing.find(" vs. ");if(split==std::string::npos)return false;
 auto home=pairing.substr(0,split),away=pairing.substr(split+5);if(home!="KEC"&&away!="KEC")return false;
 g.home=home=="KEC"?11:hash(home);g.away=away=="KEC"?11:hash(away);Leagues::copy(g.homeName,home.c_str());Leagues::copy(g.awayName,away.c_str());
 size_t pos=raw.find("https://www.haie.de/gamecenter/");if(pos==std::string::npos)return false;size_t end=raw.find('"',pos);if(end==std::string::npos||end-pos>=256)return false;auto url=raw.substr(pos,end-pos);g.id=hash(url);
 int h=-1,a=-1;bool scored=Sports::parseScore(Sports::classText(raw,"match-list-item__score-result"),h,a);g.homeScore=scored?h:-1;g.awayScore=scored?a:-1;
 // A calendar score is an archived result, not proof of a currently live match.
 if(g.start<=now-12*3600&&scored){g.state=1;Leagues::copy(g.phase,"CHL / ERGEBNIS");out.add(g,11,now);}
 else if(g.start>now){g.state=0;Leagues::copy(g.phase,"CHL");out.add(g,11,now);}
 if(g.start<=now&&g.start>now-12*3600&&(!candidate.game.start||g.start>candidate.game.start)){candidate.game=g;snprintf(candidate.url,sizeof(candidate.url),"%s",url.c_str());}
 return true;
}
inline bool hero(const std::string&raw,Leagues::Game&g){
 auto note=Sports::classText(raw,"js-liveticker-score-note");int h,a;if(!Sports::parseScore(Sports::classText(raw,"js-liveticker-score"),h,a))return false;
 if(note.find("beendet")!=std::string::npos||note.find("Final")!=std::string::npos){g.state=1;Leagues::copy(g.phase,"CHL / ENDE");}
 else if(note.find("Drittel")!=std::string::npos||note.find("Pause")!=std::string::npos||note.find("Verl")!=std::string::npos||note.find("Penalty")!=std::string::npos||note.find("LIVE")!=std::string::npos){g.state=2;Leagues::copy(g.phase,("CHL / "+note).c_str());}
 else return false;g.homeScore=h;g.awayScore=a;return true;
}
}
