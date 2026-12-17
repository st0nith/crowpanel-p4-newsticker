#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace Podcasts {
constexpr int Slots=4,Limit=24,UrlSize=2048;
constexpr const char* DefaultFeed="https://anchor.fm/s/f22de04/podcast/rss";
struct Episode {char title[256]{},url[UrlSize]{},image[UrlSize]{},date[64]{};uint32_t duration=0;};
struct Catalog {Episode episodes[Limit];uint8_t count=0;uint32_t generation=0;char status[128]{},image[UrlSize]{};};
inline const char* imageFor(const Catalog& c,int selected){return selected>=0&&selected<c.count&&c.episodes[selected].image[0]?c.episodes[selected].image:c.image;}
enum class State:uint8_t {Idle,Connecting,Playing,Paused,Finished,Error};
enum class Action:uint8_t {Play,Toggle,Stop,Volume,Seek,Goal};
struct Command {Action action;int value;uint32_t generation;};
struct Playback {State state=State::Idle;char title[256]{},message[128]{};uint32_t elapsed=0,duration=0;uint8_t volume=20;};
inline bool httpUrl(const char* url){if(!url||strlen(url)>=UrlSize)return false;if(strncmp(url,"https://",8)&&strncmp(url,"http://",7))return false;for(const unsigned char*p=(const unsigned char*)url;*p;++p)if(*p<=32||*p==127)return false;return true;}
inline uint32_t seconds(const char* value){uint64_t total=0,part=0;bool digits=false;for(const char*p=value;*p;++p){if(*p>='0'&&*p<='9'){part=part*10+(*p-'0');if(part>864000)return 0;digits=true;}else if(*p==':'&&digits){total=(total+part)*60;if(total>864000)return 0;part=0;digits=false;}else return 0;}return digits&&total+part<=864000?uint32_t(total+part):0;}
inline const char* stateName(State s){switch(s){case State::Connecting:return "VERBINDE";case State::Playing:return "WIEDERGABE";case State::Paused:return "PAUSE";case State::Finished:return "BEENDET";case State::Error:return "FEHLER";default:return "BEREIT";}}
inline void timeText(uint32_t s,char* out,size_t n){snprintf(out,n,"%02lu:%02lu:%02lu",(unsigned long)(s/3600),(unsigned long)(s/60%60),(unsigned long)(s%60));}
}
