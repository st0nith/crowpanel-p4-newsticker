#pragma once
#include "PodcastRuntime.h"
#include "PodcastView.h"
String podcastNames[Podcasts::Slots],podcastUrls[Podcasts::Slots];
uint8_t podcastActive=0,podcastVolume=20;int podcastSelection=0;
Podcasts::Catalog* podcastSnapshot=nullptr;Podcasts::Playback podcastPlayback;char podcastFeedName[49]{};
uint32_t podcastGeneration=0;bool podcastDirty=true;
void applyPodcastSubscriptions(){const char* n[Podcasts::Slots];const char* u[Podcasts::Slots];for(int i=0;i<Podcasts::Slots;++i){n[i]=podcastNames[i].c_str();u[i]=podcastUrls[i].c_str();}PodcastRuntime::configure(n,u,podcastActive);podcastSelection=0;podcastDirty=true;}
void initPodcasts(){
 for(int i=0;i<Podcasts::Slots;++i){podcastNames[i]=prefs.getString(("pn"+String(i)).c_str(),i==0?"Sharkbite":"");podcastUrls[i]=prefs.getString(("pu"+String(i)).c_str(),i==0?Podcasts::DefaultFeed:"");}
 podcastActive=prefs.getUChar("podactive",0);if(podcastActive>=Podcasts::Slots)podcastActive=0;podcastVolume=prefs.getUChar("podvol",20);if(podcastVolume>100)podcastVolume=20;
 void* memory=heap_caps_malloc(sizeof(Podcasts::Catalog),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(memory)podcastSnapshot=new(memory) Podcasts::Catalog();
 if(!PodcastRuntime::begin(podcastVolume)||!podcastSnapshot){Serial.println("Podcastmodul konnte nicht gestartet werden");return;}applyPodcastSubscriptions();
}
void podcastSnapshotNow(){if(!podcastSnapshot)return;PodcastRuntime::snapshot(*podcastSnapshot,podcastPlayback,podcastFeedName,sizeof(podcastFeedName));if(podcastGeneration!=podcastSnapshot->generation){podcastGeneration=podcastSnapshot->generation;podcastSelection=0;}PodcastCoverRuntime::request(Podcasts::imageFor(*podcastSnapshot,podcastSelection),podcastSnapshot->image);}
void podcastAction(int button){
 podcastSnapshotNow();if(!podcastSnapshot)return;
 using namespace PodcastView;
 if(button==Previous&&podcastSnapshot->count)podcastSelection=(podcastSelection+podcastSnapshot->count-1)%podcastSnapshot->count;
 if(button==Next&&podcastSnapshot->count)podcastSelection=(podcastSelection+1)%podcastSnapshot->count;
 if(button==Toggle){if(podcastPlayback.state==Podcasts::State::Connecting)return;if(podcastPlayback.state==Podcasts::State::Playing||podcastPlayback.state==Podcasts::State::Paused)PodcastRuntime::enqueue(Podcasts::Action::Toggle);else if(podcastSnapshot->count)PodcastRuntime::enqueue(Podcasts::Action::Play,podcastSelection,podcastSnapshot->generation);}
 if(button==Stop)PodcastRuntime::enqueue(Podcasts::Action::Stop);
 if(button==Quieter||button==Louder){int value=int(podcastVolume)+(button==Louder?5:-5);podcastVolume=value<0?0:value>100?100:value;PodcastRuntime::enqueue(Podcasts::Action::Volume,podcastVolume);prefs.putUChar("podvol",podcastVolume);}
 if(button==Back30||button==Forward30)PodcastRuntime::enqueue(Podcasts::Action::Seek,button==Back30?-30:30);
 if(button==Home){activePage=DisplayPages::Home;pageDirty=true;}
 if(button==Refresh){PodcastRuntime::refresh();PodcastCoverRuntime::refresh();}
 if(button==Subscription){for(int j=1;j<=Podcasts::Slots;++j){int i=(podcastActive+j)%Podcasts::Slots;if(!podcastUrls[i].isEmpty()){podcastActive=i;prefs.putUChar("podactive",i);applyPodcastSubscriptions();break;}}}
 podcastDirty=true;
}
String podcastWebSection(){
 podcastSnapshotNow();String h="<fieldset><legend>Podcasts · Lautsprecher</legend><p>Sharkbite ist als Startabo voreingestellt. Bis zu vier RSS-Abos; die neuesten 24 Audiofolgen des gewählten Abos. Kein automatischer Wiedergabestart. Audio läuft beim Seitenwechsel weiter.</p>";
 h+="<form method='post' action='/page'><input type='hidden' name='csrf' value='"+csrf+"'><button name='view' value='podcasts'>Display: Podcasts</button></form>";
 if(!podcastSnapshot||!PodcastRuntime::available)return h+"<p>Podcastmodul nicht verfügbar. Diagnose prüfen.</p></fieldset>";
 const char* artwork=Podcasts::imageFor(*podcastSnapshot,podcastSelection);
 if(Podcasts::httpUrl(artwork))h+="<img src='"+escaped(artwork)+"' alt='Podcast-Titelbild' loading='lazy' referrerpolicy='no-referrer' style='width:220px;max-width:100%;aspect-ratio:1;object-fit:contain;display:block;margin:12px 0;border:1px solid var(--line)'>";
 h+="<p>"+escaped(Podcasts::stateName(podcastPlayback.state))+" · "+escaped(podcastPlayback.title)+"</p><small>"+escaped(podcastPlayback.message)+"</small>";
 h+="<form method='post' action='/podcast-control'><input type='hidden' name='csrf' value='"+csrf+"'><button name='cmd' value='toggle'>Play / Pause</button> <button name='cmd' value='stop'>Stopp</button> <button name='cmd' value='back'>−30 s</button> <button name='cmd' value='forward'>+30 s</button><label>Lautstärke (0–100 %)</label><input type='number' name='volume' min='0' max='100' value='"+String(podcastVolume)+"'><button name='cmd' value='volume'>Lautstärke setzen</button><button name='cmd' value='refresh'>Folgen aktualisieren</button></form>";
 h+="<form method='post' action='/podcast-subscriptions'><input type='hidden' name='csrf' value='"+csrf+"'><label>Aktives Abo</label><select name='active'>";
 for(int i=0;i<Podcasts::Slots;++i)h+="<option value='"+String(i)+"'"+(podcastActive==i?" selected":"")+">"+String(i+1)+" · "+escaped(podcastNames[i])+"</option>";
 h+="</select>";for(int i=0;i<Podcasts::Slots;++i){h+="<label>Abo "+String(i+1)+" · Name</label><input name='pn"+String(i)+"' maxlength='48' value='"+escaped(podcastNames[i])+"'><label>RSS-Feedadresse</label><input name='pu"+String(i)+"' maxlength='400' value='"+escaped(podcastUrls[i])+"'>";}
 h+="<button>Abos speichern</button><small>Name und URL leeren entfernt ein Abo. RSS-Feed mit Audio-Enclosures verwenden, keine Spotify-Webseite. Aktualisierung alle 15 Minuten; neue Folgen starten nicht automatisch.</small></form><p>"+escaped(podcastSnapshot->status)+"</p>";
 h+="<form method='post' action='/podcast-play'><input type='hidden' name='csrf' value='"+csrf+"'><input type='hidden' name='generation' value='"+String(podcastSnapshot->generation)+"'><label>Folge wählen</label><select name='episode'>";
 for(int i=0;i<podcastSnapshot->count;++i)h+="<option value='"+String(i)+"'>"+escaped(podcastSnapshot->episodes[i].title)+"</option>";
 h+="</select><button>Ausgewählte Folge abspielen</button></form><small>Play/Pause setzt die laufende Folge fort. Für eine andere Folge: oben auswählen und ausdrücklich abspielen. Die Webansicht lädt den Status beim Öffnen neu.</small></fieldset>";return h;
}
bool podcastUInt(const String& value,uint32_t& result){if(value.isEmpty()||value.length()>10)return false;uint64_t n=0;for(size_t i=0;i<value.length();++i){if(value[i]<'0'||value[i]>'9')return false;n=n*10+value[i]-'0';if(n>UINT32_MAX)return false;}result=n;return true;}
void registerPodcastRoutes(){
 server.on("/podcast-subscriptions",HTTP_POST,[]{if(!validPost())return;String names[Podcasts::Slots],urls[Podcasts::Slots];uint32_t a;
  if(!podcastUInt(server.arg("active"),a)||a>=Podcasts::Slots){server.send(400,"text/plain","Abo ungueltig");return;}
  for(int i=0;i<Podcasts::Slots;++i){names[i]=server.arg("pn"+String(i));urls[i]=server.arg("pu"+String(i));names[i].trim();urls[i].trim();if(names[i].length()>48||urls[i].length()>400||names[i].isEmpty()!=urls[i].isEmpty()||(!urls[i].isEmpty()&&!Podcasts::httpUrl(urls[i].c_str()))){server.send(400,"text/plain","Je Abo Name und HTTP(S)-RSS-Adresse eintragen oder beide leeren.");return;}}
  for(int i=0;i<Podcasts::Slots;++i){podcastNames[i]=names[i];podcastUrls[i]=urls[i];prefs.putString(("pn"+String(i)).c_str(),names[i]);prefs.putString(("pu"+String(i)).c_str(),urls[i]);}podcastActive=a;prefs.putUChar("podactive",a);applyPodcastSubscriptions();redirectHome();
 });
 server.on("/podcast-play",HTTP_POST,[]{if(!validPost())return;uint32_t index,rev;if(!podcastUInt(server.arg("episode"),index)||!podcastUInt(server.arg("generation"),rev)){server.send(400,"text/plain","Folge ungueltig");return;}podcastSnapshotNow();if(!podcastSnapshot||rev!=podcastSnapshot->generation||index>=podcastSnapshot->count){server.send(409,"text/plain","Folgenliste geaendert. Seite neu laden.");return;}if(!PodcastRuntime::enqueue(Podcasts::Action::Play,index,rev)){server.send(503,"text/plain","Audiosteuerung beschaeftigt");return;}podcastSelection=index;podcastDirty=true;redirectHome();});
 server.on("/podcast-control",HTTP_POST,[]{if(!validPost())return;String cmd=server.arg("cmd");bool ok=true;
  if(cmd=="toggle"){podcastAction(PodcastView::Toggle);}
  else if(cmd=="stop")ok=PodcastRuntime::enqueue(Podcasts::Action::Stop);
  else if(cmd=="back"||cmd=="forward")ok=PodcastRuntime::enqueue(Podcasts::Action::Seek,cmd=="back"?-30:30);
  else if(cmd=="refresh"){PodcastRuntime::refresh();PodcastCoverRuntime::refresh();}
  else if(cmd=="volume"){uint32_t v;if(!podcastUInt(server.arg("volume"),v)||v>100){server.send(400,"text/plain","Lautstaerke 0-100");return;}ok=PodcastRuntime::enqueue(Podcasts::Action::Volume,v);if(ok){podcastVolume=v;prefs.putUChar("podvol",v);}}
  else{server.send(400,"text/plain","Unbekannter Befehl");return;}if(!ok){server.send(503,"text/plain","Audiosteuerung beschaeftigt");return;}podcastDirty=true;redirectHome();
 });
}
void drawPodcastPage(uint32_t now){static uint32_t last=0;if(!pageDirty&&!podcastDirty&&uint32_t(now-last)<1000)return;last=now;pageDirty=false;podcastDirty=false;podcastSnapshotNow();if(!podcastSnapshot){Hud::base(tft);Hud::text(tft,32,150,"Podcast-RAM nicht verfuegbar");return;}
 Podcasts::Catalog& c=*podcastSnapshot; // Render a bounded snapshot; no network or audio calls on the display task.
 Podcasts::Catalog* raw=&c;
 for(int i=0;i<raw->count;++i){String title=asciiText(raw->episodes[i].title);snprintf(raw->episodes[i].title,sizeof(raw->episodes[i].title),"%s",title.c_str());}
 String name=asciiText(podcastFeedName);PodcastView::draw(tft,name.c_str(),c,podcastSelection,podcastPlayback);auto art=PodcastView::artwork(tft.width(),tft.height());PodcastCoverRuntime::draw(tft,art.x,art.y,art.w);
 struct tm local;char clock[10]="--:--";time_t epoch=time(nullptr);if(epoch>1700000000&&localtime_r(&epoch,&local))strftime(clock,sizeof(clock),"%H:%M",&local);Hud::clock(tft,clock);
}

String podcastDiagnosticText(){
 String text="Podcastmodul: "+String(PodcastRuntime::available?"bereit":"nicht verfuegbar")+"\n";
 text+="Podcast Audio-Stack minimale Reserve: "+String(PodcastRuntime::audioTask?uxTaskGetStackHighWaterMark(PodcastRuntime::audioTask):0)+" Byte\n";
 text+="Podcast RSS-Stack minimale Reserve: "+String(PodcastRuntime::feedTask?uxTaskGetStackHighWaterMark(PodcastRuntime::feedTask):0)+" Byte\n";
 if(PodcastRuntime::available){Podcasts::Playback p;xSemaphoreTake(PodcastRuntime::mutex,portMAX_DELAY);p=PodcastRuntime::playback;xSemaphoreGive(PodcastRuntime::mutex);text+="Podcast Wiedergabe: "+String(Podcasts::stateName(p.state))+" / "+String(p.message)+"\n";}
 if(PodcastCoverRuntime::mutex){char artState[128];xSemaphoreTake(PodcastCoverRuntime::mutex,portMAX_DELAY);snprintf(artState,sizeof(artState),"%s",PodcastCoverRuntime::message);xSemaphoreGive(PodcastCoverRuntime::mutex);text+="Podcast Titelbild: "+String(artState)+"\n";}
 text+="Podcast explizite Starts: "+String(PodcastRuntime::playStarts.load())+"\n";
 text+="Podcast Fortsetzungsversuche: "+String(PodcastRuntime::recoveries.load())+"\nPodcast Netzwerkposition: "+String(PodcastRuntime::audioPosition.load())+" / "+String(PodcastRuntime::audioFileSize.load())+" Byte\nPodcast Puffer: "+String(PodcastRuntime::audioBufferBytes.load())+" Byte\nPodcast groesste Loop-Pause: "+String(PodcastRuntime::maxAudioLoopGap.load())+" ms\n";
 if(PodcastRuntime::available){char info[160];xSemaphoreTake(PodcastRuntime::mutex,portMAX_DELAY);snprintf(info,sizeof(info),"%s",PodcastRuntime::lastAudioInfo);xSemaphoreGive(PodcastRuntime::mutex);text+="Podcast letzte Audiomeldung: "+String(info)+"\n";}
 return text;
}
