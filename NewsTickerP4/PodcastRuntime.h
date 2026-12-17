#pragma once
#include <Audio.h>
#include "GoalSounds.h"
#ifndef CROWPANEL_GOAL_ALERTS
#error "Bitte ESP32-audioI2S-CrowPanel-HD19.zip installieren: Torsound-Erweiterung erforderlich."
#endif
#ifndef CROWPANEL_PODCAST_RECOVERY
#error "Bitte die mitgelieferte ESP32-audioI2S-CrowPanel-HD19.zip installieren und die alte Audiobibliothek ersetzen."
#endif
#include "PodcastRecovery.h"
#include <atomic>
#include <new>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include "PodcastParser.h"
#include "CooperativeClient.h"
#include "NetworkGate.h"
#include "PodcastCoverRuntime.h"
namespace PodcastRuntime {
using namespace Podcasts;
inline SemaphoreHandle_t mutex=nullptr;inline QueueHandle_t commands=nullptr;
inline TaskHandle_t audioTask=nullptr,feedTask=nullptr;
inline Catalog *catalog=nullptr,*scratch=nullptr;inline Playback playback;
inline char urls[Slots][401]{},names[Slots][49]{};
inline uint8_t active=0;inline uint32_t revision=1,request=1;
inline std::atomic<uint32_t> recoveries{0},playStarts{0},audioPosition{0},audioFileSize{0},audioBufferBytes{0},maxAudioLoopGap{0};
inline char lastAudioInfo[160]{};
inline bool available=false;inline std::atomic<bool> eof{false};
struct Scheduler{static uint32_t now(){return millis();}static void pause(){vTaskDelay(1);}};
inline void snapshot(Catalog& c,Playback& p,char* name,size_t n){if(!available){c.count=0;snprintf(c.status,sizeof(c.status),"Podcastmodul nicht verfuegbar");p.state=State::Error;return;}xSemaphoreTake(mutex,portMAX_DELAY);c=*catalog;p=playback;snprintf(name,n,"%s",names[active]);xSemaphoreGive(mutex);}
inline void state(State s,const char* message){xSemaphoreTake(mutex,portMAX_DELAY);playback.state=s;snprintf(playback.message,sizeof(playback.message),"%s",message);xSemaphoreGive(mutex);}
inline bool enqueue(Action a,int value=0,uint32_t generation=0){if(!available)return false;Command c{a,value,generation};return xQueueSend(commands,&c,0)==pdTRUE;}
inline void configure(const char* const* newNames,const char* const* newUrls,uint8_t selection){
 if(!available)return;xSemaphoreTake(mutex,portMAX_DELAY);
 for(int i=0;i<Slots;++i){snprintf(names[i],sizeof(names[i]),"%s",newNames[i]);snprintf(urls[i],sizeof(urls[i]),"%s",newUrls[i]);}
 active=selection<Slots?selection:0;++revision;++request;catalog->count=0;catalog->image[0]=0;++catalog->generation;snprintf(catalog->status,sizeof(catalog->status),"Feed wird geladen");xSemaphoreGive(mutex);
}
inline void refresh(){if(!available)return;xSemaphoreTake(mutex,portMAX_DELAY);++request;xSemaphoreGive(mutex);}
class Sink:public Stream {
 PodcastParser parser;size_t bytes=0;uint32_t started=millis();
public:bool limited=false;
 explicit Sink(Catalog& c):parser(c){}
 size_t write(uint8_t b)override{if(parser.full()||bytes>=1048576||uint32_t(millis()-started)>25000){limited=true;return 0;}parser.put(char(b));if((++bytes&1023)==0)vTaskDelay(1);return 1;}
 size_t write(const uint8_t* b,size_t n)override{size_t i=0;for(;i<n;++i)if(write(b[i])!=1)break;return i;}
 int available()override{return 0;}int read()override{return -1;}int peek()override{return -1;}void flush()override{}
};
inline bool fetch(const char* url,Catalog& c){
 c.count=0;c.image[0]=0;NetworkGate::Lease network;if(!network.held){snprintf(c.status,sizeof(c.status),"Netzwerk beschaeftigt - spaeter aktualisieren");return false;}
 CooperativeClient<WiFiClient,Scheduler> plain(35000);CooperativeClient<WiFiClientSecure,Scheduler> secure(35000);
 secure.setInsecure();secure.setHandshakeTimeout(8);HTTPClient http;http.setConnectTimeout(5000);http.setTimeout(5000);http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);http.setRedirectLimit(5);http.setUserAgent("CrowPanelP4-Podcast/1.0");
 bool ok=strncmp(url,"https://",8)==0?http.begin(secure,url):http.begin(plain,url);
 if(!ok){snprintf(c.status,sizeof(c.status),"Feedadresse nicht erreichbar");return false;}
 http.addHeader("Accept-Encoding","identity");int code=http.GET();
 if(code!=200){snprintf(c.status,sizeof(c.status),"RSS-Abruf fehlgeschlagen: %d",code);http.end();return false;}
 Sink sink(c);int received=http.writeToStream(&sink);http.end();
 if((received<0&&!sink.limited)||!c.count){snprintf(c.status,sizeof(c.status),"Kein vollstaendiger RSS-Feed mit Audio-Enclosures");c.count=0;return false;}
 snprintf(c.status,sizeof(c.status),"%u Folgen // RSS aktuell",c.count);return true;
}
inline void feedWorker(void*){
 uint32_t done=0,last=0;char url[401];
 for(;;){uint32_t req,rev;xSemaphoreTake(mutex,portMAX_DELAY);req=request;rev=revision;snprintf(url,sizeof(url),"%s",urls[active]);xSemaphoreGive(mutex);
  if(!NetworkGate::audioUrgent.load()&&WiFi.status()==WL_CONNECTED&&(req!=done||uint32_t(millis()-last)>=900000)){
   done=req;last=millis();bool ok=false;
   if(url[0])ok=fetch(url,*scratch);else{scratch->count=0;snprintf(scratch->status,sizeof(scratch->status),"Kein RSS-Abo eingetragen");}
   xSemaphoreTake(mutex,portMAX_DELAY);if(rev==revision){if(ok){uint32_t generation=catalog->generation+1;*catalog=*scratch;catalog->generation=generation;}else snprintf(catalog->status,sizeof(catalog->status),"%s",scratch->status);}xSemaphoreGive(mutex);
  }PodcastCoverRuntime::poll();vTaskDelay(pdMS_TO_TICKS(100));
 }
}
inline void audioWorker(void*){
 Audio* audio=nullptr;char url[UrlSize]{};Command c{};bool paused=false,started=false,audioReady=false,goalActive=false;
 uint32_t connectingAt=0,lastSample=0,stoppedAt=0,lastLoop=millis();uint8_t volume=20;PodcastRecovery::Retry retry;
 auto stop=[&](State status,const char* message){if(audio){audio->cancelCrowPanelAlert();audio->stopSong();}goalActive=false;digitalWrite(30,HIGH);started=paused=false;retry.clear();NetworkGate::audioUrgent=false;state(status,message);};
 for(;;){uint32_t now=millis();uint32_t gap=now-lastLoop;lastLoop=now;
  if(gap>maxAudioLoopGap.load())maxAudioLoopGap=gap;
  if(xQueueReceive(commands,&c,0)==pdTRUE){
   if(c.action==Action::Volume){volume=uint8_t(c.value<0?0:c.value>100?100:c.value);if(audio)audio->setVolume(volume);xSemaphoreTake(mutex,portMAX_DELAY);playback.volume=volume;xSemaphoreGive(mutex);}
   if(c.action==Action::Goal){
    xSemaphoreTake(mutex,portMAX_DELAY);volume=playback.volume;xSemaphoreGive(mutex);
    if(!audio){audio=new(std::nothrow) Audio(1);if(audio){audio->setPodcastMode(true);audio->setAudioTaskCore(0);audio->setConnectionTimeout(4000,6000);audio->setVolumeSteps(100);audio->forceMono(true);}}
    if(audio&&!audioReady)audioReady=audio->setPinout(22,21,23);
    if(goalActive&&audio&&!audio->crowPanelAlertActive()){goalActive=false;if(!started||paused)digitalWrite(30,HIGH);}
  if(audio&&audioReady){const uint8_t*data=c.value==1?GoalSounds::goalhorn:GoalSounds::goal;uint32_t samples=c.value==1?GoalSounds::goalhornSamples:GoalSounds::goalSamples;
     if(audio->playCrowPanelAlert(data,samples,volume)){goalActive=true;digitalWrite(30,LOW);}}
   }
   if(c.action==Action::Stop)stop(State::Idle,"Gestoppt");
   if(c.action==Action::Play){
    bool duplicate=false;
    if(started){xSemaphoreTake(mutex,portMAX_DELAY);duplicate=c.generation==catalog->generation&&c.value>=0&&c.value<catalog->count&&strcmp(url,catalog->episodes[c.value].url)==0;xSemaphoreGive(mutex);}
    if(duplicate){if(paused&&audio->pauseResume()){paused=false;digitalWrite(30,LOW);state(State::Playing,"Vorhandene Wiedergabe fortgesetzt");}vTaskDelay(1);continue;}
    url[0]=0;retry.clear();eof=false;maxAudioLoopGap=0;recoveries=0;
    xSemaphoreTake(mutex,portMAX_DELAY);
    if(c.generation==catalog->generation&&c.value>=0&&c.value<catalog->count){const auto& ep=catalog->episodes[c.value];snprintf(url,sizeof(url),"%s",ep.url);snprintf(playback.title,sizeof(playback.title),"%s",ep.title);playback.duration=ep.duration;playback.elapsed=0;volume=playback.volume;}
    xSemaphoreGive(mutex);
    if(!url[0])stop(State::Error,"Folgenliste geaendert. Neu waehlen.");
    else if(WiFi.status()!=WL_CONNECTED)stop(State::Error,"Keine WLAN-Verbindung");
    else{
     if(!audio){audio=new(std::nothrow) Audio(1);if(audio){audio->setPodcastMode(true);audio->setAudioTaskCore(0);audio->setConnectionTimeout(4000,6000);audio->setVolumeSteps(100);audio->forceMono(true);}}
     if(!audio)stop(State::Error,"Audiomodul: zu wenig Speicher");
     else{
      if(!audioReady){audioReady=audio->setPinout(22,21,23);if(!audioReady){state(State::Error,"I2S-Initialisierung fehlgeschlagen");vTaskDelay(1);continue;}}
      audio->stopSong();paused=false;eof=false;started=false;digitalWrite(30,HIGH);NetworkGate::audioUrgent=true;state(State::Connecting,"Audiostream wird geladen");audio->setVolume(volume);
      ++playStarts;if(audio->connecttohost(url)){started=true;stoppedAt=0;connectingAt=millis();digitalWrite(30,LOW);}else stop(State::Error,"Audiostream nicht erreichbar");
     }
    }
   }
   if(c.action==Action::Toggle&&audio&&started){if(audio->pauseResume()){paused=!paused;state(paused?State::Paused:State::Playing,paused?"Wiedergabe angehalten":"Audio aktiv");digitalWrite(30,goalActive?LOW:paused?HIGH:LOW);}}
   if(c.action==Action::Seek&&audio&&started&&!retry.pending){if(!audio->setTimeOffset(c.value)){xSemaphoreTake(mutex,portMAX_DELAY);snprintf(playback.message,sizeof(playback.message),"Sprung vom Stream nicht unterstuetzt");xSemaphoreGive(mutex);}}
  }
  if(goalActive&&audio&&!audio->crowPanelAlertActive()){goalActive=false;if(!started||paused)digitalWrite(30,HIGH);}
  if(audio&&audioReady){
   if(!retry.pending||paused)audio->loop();
   now=millis();
   if(audio->podcastRangeRejected()&&started)stop(State::Error,"Server lehnt Fortsetzung ab - kein Neustart");
   if(eof.exchange(false)&&started&&!audio->isRunning()){
    uint32_t elapsed,duration;xSemaphoreTake(mutex,portMAX_DELAY);elapsed=playback.elapsed;duration=playback.duration;xSemaphoreGive(mutex);
    if(PodcastRecovery::nearEnd(elapsed,duration))stop(State::Finished,"Folge beendet");else stop(State::Error,"Vorzeitiges Folgenende - Diagnose pruefen");
   }
   if(started&&!paused){
    if(audio->takePodcastRecovery()||WiFi.status()!=WL_CONNECTED){retry.request(now);NetworkGate::audioUrgent=true;state(State::Connecting,"Verbindung unterbrochen - setze fort");}
    if(retry.pending){
     if(retry.expired(now))stop(State::Error,"Fortsetzung fehlgeschlagen - kein Neustart");
     else if(retry.due(now,WiFi.status()==WL_CONNECTED)){
      retry.attempted(now);++recoveries;int outcome=audio->recoverPodcastStream();now=millis();
      if(outcome>0){retry.clear();stoppedAt=0;state(State::Playing,"An bisheriger Position fortgesetzt");}
      else if(outcome<0)stop(State::Error,"Fortsetzung nicht sicher moeglich - kein Neustart");
     }
    }else{
     if(audio->getSampleRate()>0&&audio->isRunning()){xSemaphoreTake(mutex,portMAX_DELAY);if(playback.state==State::Connecting){playback.state=State::Playing;snprintf(playback.message,sizeof(playback.message),"Audio aktiv");}xSemaphoreGive(mutex);}
     if(!audio->isRunning()){if(!stoppedAt)stoppedAt=now;if(uint32_t(now-stoppedAt)>12000)stop(State::Error,"Stream gestoppt - Diagnose pruefen");}else stoppedAt=0;
     xSemaphoreTake(mutex,portMAX_DELAY);bool waiting=playback.state==State::Connecting;xSemaphoreGive(mutex);
     if(waiting&&uint32_t(now-connectingAt)>25000)stop(State::Error,"Audio-Ladezeit ueberschritten");
    }
   }
   uint32_t buffered=audio->inBufferFilled();audioBufferBytes=buffered;
   NetworkGate::audioUrgent=started&&!paused&&(retry.pending||buffered<256*1024);
   if(started&&uint32_t(now-lastSample)>500){lastSample=now;uint32_t elapsed=audio->getAudioCurrentTime(),duration=audio->getAudioFileDuration();audioPosition=audio->getAudioFilePosition();audioFileSize=audio->getFileSize();xSemaphoreTake(mutex,portMAX_DELAY);playback.elapsed=elapsed;if(duration)playback.duration=duration;xSemaphoreGive(mutex);}
  }vTaskDelay(1);
 }
}

inline bool begin(uint8_t volume){
 PodcastCoverRuntime::begin();
 pinMode(30,OUTPUT);digitalWrite(30,HIGH);mutex=xSemaphoreCreateMutex();commands=xQueueCreate(8,sizeof(Command));
 void* a=heap_caps_malloc(sizeof(Catalog),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);void* b=heap_caps_malloc(sizeof(Catalog),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(!a||!b){if(a)free(a);if(b)free(b);return false;}catalog=new(a) Catalog();scratch=new(b) Catalog();
 if(!mutex||!commands||!catalog||!scratch)return false;
 playback.volume=volume>100?20:volume;Audio::audio_info_callback=[](Audio::msg_t msg){if(msg.e==Audio::evt_eof)eof=true;
 if(msg.msg&&(msg.e==Audio::evt_info||msg.e==Audio::evt_log)&&xSemaphoreTake(mutex,0)==pdTRUE){snprintf(lastAudioInfo,sizeof(lastAudioInfo),"%s",msg.msg);xSemaphoreGive(mutex);}
 };
 available=true;
 if(xTaskCreatePinnedToCore(audioWorker,"pod-audio",24576,nullptr,2,&audioTask,0)!=pdPASS||xTaskCreate(feedWorker,"pod-feed",24576,nullptr,1,&feedTask)!=pdPASS){available=false;return false;}
 return true;
}
}
