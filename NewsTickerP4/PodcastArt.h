#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
namespace PodcastArt {
constexpr int Box=288;
struct Image {uint16_t* pixels=nullptr;int width=0,height=0;void clear(){free(pixels);pixels=nullptr;width=height=0;}};
struct Size{int w,h;};
inline Size fit(int w,int h,int box){if(w<=0||h<=0||box<=0)return {0,0};if(w>=h)return {box,int(int64_t(h)*box/w)>0?int(int64_t(h)*box/w):1};return {int(int64_t(w)*box/h)>0?int(int64_t(w)*box/h):1,box};}
bool decode(const uint8_t* bytes,size_t length,Image& image,char* error,size_t errorSize);
}
