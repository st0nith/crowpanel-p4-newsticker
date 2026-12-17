#pragma once
#include <stdint.h>
#include <stddef.h>
// Fade transitions to/from silence instead of discontinuities on starvation.
namespace AmigaAudio {
struct Output {
 int32_t left=0,right=0,gain=0;
 void reset(){left=right=gain=0;}
 void process(int16_t*pcm,size_t frames,size_t available,int volume){
  if(volume<0)volume=0;if(volume>100)volume=100;
  for(size_t n=0;n<frames;++n){
   if(n<available){if(gain<128)++gain;left=int32_t(pcm[n*2])*volume*gain/(100*128);right=int32_t(pcm[n*2+1])*volume*gain/(100*128);}
   else{gain=0;left=left*31/32;right=right*31/32;}
   pcm[n*2]=int16_t(left);pcm[n*2+1]=int16_t(right);
  }
 }
};
}
