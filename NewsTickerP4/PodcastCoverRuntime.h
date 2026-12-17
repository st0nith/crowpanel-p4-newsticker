#pragma once
#include "PodcastArt.h"
#include "PodcastModel.h"
#include "NetworkGate.h"
namespace PodcastCoverRuntime {
inline SemaphoreHandle_t mutex=nullptr;inline char wanted[Podcasts::UrlSize]{},fallback[Podcasts::UrlSize]{},message[128]="Titelbild wird geladen";
inline uint32_t requested=0,finished=0;inline PodcastArt::Image cover;
struct Scheduler{static uint32_t now(){return millis();}static void pause(){vTaskDelay(1);}};
inline void refresh(){if(!mutex)return;xSemaphoreTake(mutex,portMAX_DELAY);++requested;xSemaphoreGive(mutex);}
inline bool begin(){mutex=xSemaphoreCreateMutex();return mutex!=nullptr;}
inline void request(const char* primary,const char* secondary){if(!mutex)return;xSemaphoreTake(mutex,portMAX_DELAY);if(strcmp(primary,wanted)||strcmp(secondary,fallback)){snprintf(wanted,sizeof(wanted),"%s",primary);snprintf(fallback,sizeof(fallback),"%s",secondary);++requested;snprintf(message,sizeof(message),"%s",primary[0]?"Titelbild wird geladen":"Kein Titelbild im RSS-Feed");cover.clear();}xSemaphoreGive(mutex);}
class Sink:public Stream {
 uint8_t* bytes;size_t capacity;uint32_t started=millis();
public:size_t size=0;bool limited=false;
 Sink(uint8_t* b,size_t n):bytes(b),capacity(n){}
 size_t write(uint8_t b)override{if(size>=capacity||uint32_t(millis()-started)>20000){limited=true;return 0;}bytes[size++]=b;if((size&4095)==0)vTaskDelay(1);return 1;}
 size_t write(const uint8_t* b,size_t n)override{size_t i=0;for(;i<n;++i)if(write(b[i])!=1)break;return i;}
 int available()override{return 0;}int read()override{return -1;}int peek()override{return -1;}void flush()override{}
};
inline bool load(const char* url,PodcastArt::Image& result,char* error,size_t n){
 NetworkGate::Lease network;if(!network.held){snprintf(error,n,"Netzwerk beschaeftigt");return false;}
 constexpr size_t limit=2*1024*1024;auto* bytes=static_cast<uint8_t*>(heap_caps_malloc(limit,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));if(!bytes){snprintf(error,n,"Nicht genug Bildspeicher");return false;}
 CooperativeClient<WiFiClient,Scheduler> plain(25000);CooperativeClient<WiFiClientSecure,Scheduler> secure(25000);secure.setInsecure();secure.setHandshakeTimeout(5);
 HTTPClient http;http.setConnectTimeout(4000);http.setTimeout(4000);http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);http.setRedirectLimit(4);http.setUserAgent("CrowPanelP4-PodcastArt/1.0");
 bool ready=!strncmp(url,"https://",8)?http.begin(secure,url):http.begin(plain,url);bool ok=false;
 if(ready){http.addHeader("Accept-Encoding","identity");int code=http.GET();if(code==200&&http.getSize()<=int(limit)){Sink sink(bytes,limit);int count=http.writeToStream(&sink);http.end();if(count>=0&&!sink.limited)ok=PodcastArt::decode(bytes,sink.size,result,error,n);else snprintf(error,n,"Titelbild unvollstaendig oder zu gross");}else{snprintf(error,n,"Titelbild-Abruf: %d / max. 2 MiB",code);http.end();}}else snprintf(error,n,"Bildadresse nicht erreichbar");
 free(bytes);return ok;
}
inline void poll(){
 if(!mutex||WiFi.status()!=WL_CONNECTED||NetworkGate::audioUrgent.load())return;uint32_t rev;char primary[Podcasts::UrlSize],secondary[Podcasts::UrlSize];
 xSemaphoreTake(mutex,portMAX_DELAY);rev=requested;if(rev==finished){xSemaphoreGive(mutex);return;}snprintf(primary,sizeof(primary),"%s",wanted);snprintf(secondary,sizeof(secondary),"%s",fallback);xSemaphoreGive(mutex);
 PodcastArt::Image next;char error[128]="Kein Titelbild im RSS-Feed";bool ok=Podcasts::httpUrl(primary)&&load(primary,next,error,sizeof(error));
 if(!ok&&strcmp(primary,secondary)&&Podcasts::httpUrl(secondary))ok=load(secondary,next,error,sizeof(error));
 xSemaphoreTake(mutex,portMAX_DELAY);if(rev==requested){cover.clear();cover=next;next.pixels=nullptr;finished=rev;snprintf(message,sizeof(message),"%s",ok?"Titelbild geladen":error);}xSemaphoreGive(mutex);next.clear();
}
// Only the render task holds this separate image mutex; the audio state mutex stays free.
template<class Surface>void draw(Surface& d,int x,int y,int size){
 if(!mutex)return;xSemaphoreTake(mutex,portMAX_DELAY);d.fillRect(x,y,size,size,Hud::PANEL);
 if(cover.pixels){auto target=PodcastArt::fit(cover.width,cover.height,size);int px=x+(size-target.w)/2,py=y+(size-target.h)/2;
  for(int j=0;j<target.h;++j)for(int i=0;i<target.w;++i)d.drawPixel(px+i,py+j,cover.pixels[(j*cover.height/target.h)*cover.width+i*cover.width/target.w]);
 }else{Hud::text(d,x+16,y+size/2-24,"PODCAST",Hud::MUTED);Hud::fitText(d,x+10,y+size/2+8,size-20,finished==requested?"KEIN BILD":"LAEDT ...",Hud::ORANGE);}
 xSemaphoreGive(mutex);
}
}
