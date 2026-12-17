#pragma once
#include <cstdint>
namespace PodcastRecovery {
struct Retry {
 bool pending=false;uint8_t attempts=0;uint32_t startedAt=0,nextAt=0;
 void request(uint32_t now){if(!pending){pending=true;attempts=0;startedAt=nextAt=now;}}
 bool expired(uint32_t now)const{return pending&&(uint32_t(now-startedAt)>=90000||attempts>=6);}
 bool due(uint32_t now,bool wifi)const{return pending&&wifi&&!expired(now)&&int32_t(now-nextAt)>=0;}
 void attempted(uint32_t now){++attempts;nextAt=now+uint32_t(attempts<4?(1u<<attempts):8u)*1000;}
 void clear(){pending=false;attempts=0;}
};
inline bool nearEnd(uint32_t elapsed,uint32_t duration){return !duration||elapsed>=duration||duration-elapsed<=30;}
}
