#pragma once
#include <stdint.h>
namespace AmigaScale {
class Mapping {
 int sw=0,sh=0,w=0,h=0;uint16_t xs[1024]{},ys[1024]{};
public:
 bool configure(int sourceW,int sourceH,int width,int height){
  if(sourceW<=0||sourceW>1440||sourceH<=0||sourceH>2048||width<=0||width>1024||height<=0||height>1024)return false;
  if(sw==sourceW&&sh==sourceH&&w==width&&h==height)return true;
  sw=sourceW;sh=sourceH;w=width;h=height;
  for(int x=0;x<w;++x)xs[x]=x*sw/w;for(int y=0;y<h;++y)ys[y]=y*sh/h;return true;
 }
 int sourceY(int y)const{return ys[y];}
 void row(const uint16_t*src,uint16_t*dst)const{for(int x=0;x<w;++x)dst[x]=src[xs[x]];}
};
struct FrameKey {
 bool valid=false;uint32_t signature=0;int width=0,height=0,sourceWidth=0,sourceHeight=0;bool overlay=false;
 bool update(uint32_t sig,int w,int h,int sw,int sh,bool over,bool force){bool changed=force||!valid||sig!=signature||w!=width||h!=height||sw!=sourceWidth||sh!=sourceHeight||over!=overlay;valid=true;signature=sig;width=w;height=h;sourceWidth=sw;sourceHeight=sh;overlay=over;return changed;}
};
}
