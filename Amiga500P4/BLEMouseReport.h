#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace BLEMouseReport {
struct Field{uint16_t bit;uint8_t size,id,kind;bool sign;};
struct Map{
 Field fields[32]{};uint8_t count=0;
 bool parse(const uint8_t*p,size_t n){
  count=0;uint16_t offsets[256]{};struct G{uint32_t page=0,size=0,num=0,id=0;int32_t min=0;}g,stack[8];int depth=0;uint32_t usages[32]{},low=0,high=0;int used=0;
  for(size_t i=0;i<n;){uint8_t b=p[i++];if(b==254){if(i+2>n)return false;size_t len=p[i];i+=2;if(len>n-i)return false;i+=len;continue;}int bytes=b&3;if(bytes==3)bytes=4;if(size_t(bytes)>n-i)return false;uint32_t v=0;for(int k=0;k<bytes;++k)v|=uint32_t(p[i++])<<(8*k);int type=(b>>2)&3,tag=b>>4;
   if(type==1){switch(tag){case 0:g.page=v;break;case 1:g.min=bytes==1?int8_t(v):bytes==2?int16_t(v):int32_t(v);break;case 7:g.size=v;break;case 8:if(!v||v>255)return false;g.id=v;break;case 9:g.num=v;break;case 10:if(depth>=8)return false;stack[depth++]=g;break;case 11:if(!depth)return false;g=stack[--depth];break;}}
   if(type==2){if(tag==0&&used<32)usages[used++]=v;else if(tag==1)low=v;else if(tag==2)high=v;}
   if(type==0){if(tag==8){if(g.size>32||g.num>512||g.size*g.num+offsets[g.id]>4096)return false;for(uint32_t k=0;k<g.num;++k){uint32_t u=k<uint32_t(used)?usages[k]:(low+k<=high?low+k:0);uint32_t page=u>65535?u>>16:g.page;u&=65535;int kind=0;if(!(v&1)&&(v&2)){if(page==9&&u>=1&&u<=3&&g.size==1)kind=u;else if(page==1&&(v&4)&&g.size>=2&&g.size<=16&&(u==0x30||u==0x31))kind=u==0x30?4:5;}if(kind){if(count>=32)return false;fields[count++]={uint16_t(offsets[g.id]+k*g.size),uint8_t(g.size),uint8_t(g.id),uint8_t(kind),g.min<0};}}offsets[g.id]+=g.size*g.num;}used=0;low=high=0;}
  }for(int i=0;i<count;++i)for(int j=0;j<count;++j)if(fields[i].kind==4&&fields[j].kind==5&&fields[i].id==fields[j].id)return true;count=0;return false;
 }
 bool supports(uint8_t id)const{bool x=false,y=false;for(int i=0;i<count;++i)if(fields[i].id==id){x|=fields[i].kind==4;y|=fields[i].kind==5;}return x&&y;}
 bool decode(uint8_t id,const uint8_t*p,size_t n,int&x,int&y,uint8_t&buttons)const{if(!supports(id))return false;x=y=0;buttons=0;for(int i=0;i<count;++i){auto f=fields[i];if(f.id!=id)continue;if(size_t(f.bit)+f.size>n*8)return false;uint32_t v=0;for(int k=0;k<f.size;++k)v|=uint32_t((p[(f.bit+k)/8]>>((f.bit+k)%8))&1)<<k;int32_t s=v;if(f.sign&&(v&(1u<<(f.size-1))))s=int32_t(v)-(1<<f.size);if(f.kind<=3){if(v)buttons|=1<<(f.kind-1);}else if(f.kind==4)x=s;else if(f.kind==5)y=s;}return true;}
};
}
