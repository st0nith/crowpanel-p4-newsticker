#pragma once
#include <cstddef>
#include <cstdint>
namespace NewsSelection {
template<size_t N>
int chooseMask(const uint8_t (&counts)[N],const bool (&enabled)[N],int next,uint32_t excluded){
 for(size_t offset=0;offset<N;++offset){int i=int((size_t(next)+offset)%N);if(!(excluded&(1UL<<i))&&enabled[i]&&counts[i])return i;}return -1;
}
template<size_t N>
int choose(const uint8_t (&counts)[N],const bool (&enabled)[N],int next,int exclude){
 for(size_t offset=0;offset<N;++offset){int i=int((size_t(next)+offset)%N);if(i!=exclude&&enabled[i]&&counts[i])return i;}
 return -1;
}
}
