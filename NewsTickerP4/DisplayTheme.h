#pragma once
#include <cstdint>
namespace DisplayTheme {
enum : uint8_t { Division=0,BladeRunner=1,Cyberpunk=2,Dashboard=3,Esper=4,Count=5 };
struct Palette{uint16_t background,panel,line,primary,text,muted,secondary,onAccent;};
constexpr uint16_t rgb(int r,int g,int b){return uint16_t(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
constexpr Palette division{0x18c2,0x2944,0x5acb,0xfc40,0xef5b,0xad34,0xfc40,0xef5b};
constexpr Palette blade{rgb(4,8,19),rgb(12,21,38),rgb(37,76,94),rgb(49,231,236),rgb(232,246,255),rgb(143,174,197),rgb(241,69,178),rgb(4,8,19)};
constexpr Palette cyber{rgb(7,8,14),rgb(20,19,30),rgb(37,89,96),rgb(40,224,210),rgb(246,242,219),rgb(164,166,183),rgb(255,57,99),rgb(7,8,14)};
constexpr Palette esper{rgb(4,8,11),rgb(7,20,26),rgb(26,109,108),rgb(63,232,224),rgb(216,246,245),rgb(111,169,173),rgb(255,154,31),rgb(4,8,11)};
constexpr Palette dashboard=blade;
inline bool valid(uint8_t id){return id<Count;}
inline uint8_t normalized(uint8_t id){return valid(id)?id:uint8_t(Division);}
inline const Palette& palette(uint8_t id){return id==Esper?esper:id==Dashboard?dashboard:id==Cyberpunk?cyber:id==BladeRunner?blade:division;}
inline const char* name(uint8_t id){return id==Esper?"Esper (Tuerkis)":id==Dashboard?"Dashboard":id==Cyberpunk?"Cyberpunk":id==BladeRunner?"Blade Runner":"Division";}
}
