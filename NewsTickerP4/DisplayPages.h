#pragma once
#include <stdint.h>
namespace DisplayPages {
enum : uint8_t { News=0, Dashboard=1, NHL=2, DEL=3, DEL2=4, Bundesliga=5, NFL=6, NBA=7, Podcast=8, Home=9, Favorites=10, Amiga=11, Count=12 };
inline uint8_t valid(uint8_t page) { return page<Count?page:uint8_t(News); }
inline uint8_t migrate(uint8_t page,uint8_t version){if(version>=6)return valid(page);if(page==1||page==2)return Dashboard;if(page>=3&&page<=8)return page-1;return News;}
inline uint8_t startup(uint8_t page,uint8_t version,bool existing){return existing?migrate(page,version):uint8_t(Home);}
inline uint8_t next(uint8_t page) { return (valid(page)+1)%Count; }
}
