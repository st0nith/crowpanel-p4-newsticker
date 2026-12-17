#include "PodcastArt.h"
#include <cstdio>
#include <algorithm>
#ifdef ARDUINO
#include <esp_heap_caps.h>
#include <esp_jpeg_dec.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
static void artYield(){vTaskDelay(1);}
static void* artAlloc(size_t n){if(n>8*1024*1024)return nullptr;return heap_caps_aligned_alloc(16,(n+15)&~size_t(15),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
static void* artRealloc(void* p,size_t n){if(n>8*1024*1024)return nullptr;return heap_caps_realloc(p,n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
#else
static void artYield(){}
static void* artAlloc(size_t n){return malloc(n);}
static void* artRealloc(void* p,size_t n){return realloc(p,n);}
#endif
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 4096
#define STBI_MALLOC(n) artAlloc(n)
#define STBI_REALLOC(p,n) artRealloc(p,n)
#define STBI_FREE(p) free(p)
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
namespace PodcastArt {
bool decode(const uint8_t* bytes,size_t length,Image& image,char* error,size_t errorSize){
 auto fail=[&](const char* reason){snprintf(error,errorSize,"%s",reason);return false;};
 if(!bytes||length<8||length>2*1024*1024)return fail("Bild unvollstaendig oder groesser als 2 MiB");
 bool jpeg=bytes[0]==255&&bytes[1]==216;bool png=bytes[0]==137&&bytes[1]=='P'&&bytes[2]=='N'&&bytes[3]=='G';
 if(!jpeg&&!png)return fail("Titelbild: JPEG oder PNG erforderlich");
 if(jpeg&&(bytes[length-2]!=255||bytes[length-1]!=217))return fail("JPEG unvollstaendig");
 int w=0,h=0,channels=0;if(!stbi_info_from_memory(bytes,int(length),&w,&h,&channels)||w<=0||h<=0||w>4096||h>4096)return fail("Bildabmessungen ungueltig / max. 4096 Pixel");
 int originalW=w,originalH=h;unsigned char* rgb=nullptr;
#ifdef ARDUINO
 if(jpeg){
  // Decode directly at reduced resolution. A 3000px cover never allocates a 27MB RGB frame.
  jpeg_dec_config_t cfg=DEFAULT_JPEG_DEC_CONFIG();cfg.output_type=JPEG_PIXEL_FORMAT_RGB888;
  if(w>Box||h>Box){auto target=fit(w,h,Box);cfg.scale.width=uint16_t((std::max(target.w,(w+7)/8)+7)/8*8);cfg.scale.height=uint16_t((std::max(target.h,(h+7)/8)+7)/8*8);}
  jpeg_dec_handle_t handle=nullptr;jpeg_dec_io_t io{};jpeg_dec_header_info_t header{};io.inbuf=const_cast<uint8_t*>(bytes);io.inbuf_len=int(length);
  if(jpeg_dec_open(&cfg,&handle)==JPEG_ERR_OK){
   int outSize=0;bool ok=jpeg_dec_parse_header(handle,&io,&header)==JPEG_ERR_OK&&jpeg_dec_get_outbuf_len(handle,&outSize)==JPEG_ERR_OK&&outSize>0&&outSize<=2*1024*1024;
   if(ok){rgb=static_cast<unsigned char*>(artAlloc(outSize));io.outbuf=rgb;if(!rgb||jpeg_dec_process(handle,&io)!=JPEG_ERR_OK){free(rgb);rgb=nullptr;}else{w=cfg.scale.width?cfg.scale.width:header.width;h=cfg.scale.height?cfg.scale.height:header.height;if(size_t(w)*h*3>size_t(outSize)){free(rgb);rgb=nullptr;}}}
   jpeg_dec_close(handle);
  }
 }
 // Progressive JPEGs and PNGs have a bounded software fallback.
 if(!rgb&&(originalW>1024||originalH>1024))return fail("Grosses Bildformat nicht unterstuetzt");
#endif
 if(!rgb){if(png&&(w>1024||h>1024))return fail("PNG groesser als 1024 Pixel");rgb=stbi_load_from_memory(bytes,int(length),&w,&h,&channels,3);}
 if(!rgb)return fail("Titelbild nicht lesbar oder PSRAM nicht ausreichend");
 auto size=fit(originalW,originalH,Box);uint16_t* pixels=static_cast<uint16_t*>(artAlloc(size_t(size.w)*size.h*2));
 if(!pixels){free(rgb);return fail("Nicht genug Titelbildspeicher");}
 for(int y=0;y<size.h;++y){uint32_t sy=size.h>1?uint32_t((uint64_t(y)*(h-1)<<16)/(size.h-1)):0;int y0=sy>>16,y1=std::min(y0+1,h-1),fy=(sy&65535)>>8;
  for(int x=0;x<size.w;++x){uint32_t sx=size.w>1?uint32_t((uint64_t(x)*(w-1)<<16)/(size.w-1)):0;int x0=sx>>16,x1=std::min(x0+1,w-1),fx=(sx&65535)>>8,c[3];
   for(int k=0;k<3;++k){unsigned top=rgb[(y0*w+x0)*3+k]*(256-fx)+rgb[(y0*w+x1)*3+k]*fx;unsigned bottom=rgb[(y1*w+x0)*3+k]*(256-fx)+rgb[(y1*w+x1)*3+k]*fx;c[k]=(top*(256-fy)+bottom*fy+32768)>>16;}
   pixels[y*size.w+x]=uint16_t(((c[0]>>3)<<11)|((c[1]>>2)<<5)|(c[2]>>3));
  }if((y&15)==0)artYield();
 }
 free(rgb);image.clear();image.pixels=pixels;image.width=size.w;image.height=size.h;return true;
}
}
