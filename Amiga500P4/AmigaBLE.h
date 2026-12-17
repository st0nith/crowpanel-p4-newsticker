#pragma once
#include <BLE.h>
#include <esp32-hal-hosted.h>
#include <Preferences.h>
#include <atomic>
#include <mutex>
#include "BLEMouseReport.h"
#include "AmigaStartup.h"
namespace AmigaBLE {
enum State{Off,Starting,Scanning,Connecting,Connected,Missing,Error};
inline std::atomic<int> state{Off},command{0};inline std::atomic<bool> found{false};
inline std::mutex layoutMutex;
inline bool autoArmed=false;inline uint32_t autoAt=0;
inline BTAddress address;inline BLEClient client;inline BLEMouseReport::Map reportMap;
struct Report{uint16_t handle=0;uint8_t id=0;};inline Report reports[8];inline int reportCount=0;
inline void(*mouse)(int,int,uint8_t)=nullptr;
inline const char*status(){switch(state.load()){case Off:return "AUS";case Starting:return "C6 STARTET";case Scanning:return "SUCHE PEBBLE";case Connecting:return "KOPPELT";case Connected:return "VERBUNDEN";case Missing:return "NICHT GEFUNDEN";default:return "FEHLER: SERIELL";}}
inline bool launch(int action);
inline void request(){autoArmed=false;if(state!=Connected)launch(1);}
inline void forget(){autoArmed=false;launch(2);}
inline void notify(BLERemoteCharacteristic chr,const uint8_t*p,size_t n,BLESubscription){std::lock_guard<std::mutex> guard(layoutMutex);if(state!=Connected)return;for(int i=0;i<reportCount;++i)if(reports[i].handle==chr.getHandle()){int x,y;uint8_t buttons;if(reportMap.decode(reports[i].id,p,n,x,y,buttons)&&mouse)mouse(x,y,buttons);return;}}
inline void discovered(BLEAdvertisedDevice d){String name=d.getName();name.toLowerCase();if(name.indexOf("pebble")<0&&name.indexOf("m350")<0)return;if(found.load())return;address=d.getAddress();found.store(true,std::memory_order_release);Serial.printf("AMIGA BLE: Pebble %s %s\n",d.getName().c_str(),address.toString().c_str());}
inline bool connect(){state=Connecting;AmigaStartup::mark("BLE Maus verbinden");if(!client)client=BLE.createClient();if(!client)return false;
 auto rc=client.connect(address,3000);if(!rc){Serial.printf("AMIGA BLE connect: %s\n",rc.toString());return false;}
 AmigaStartup::mark("BLE Maus koppeln");rc=client.secureConnection();if(!rc){Serial.printf("AMIGA BLE pairing: %s\n",rc.toString());return false;}
 AmigaStartup::mark("BLE HID erkennen");if(!client.discoverServices())return false;auto svc=client.getService(BLEUUID(uint16_t(0x1812)));if(!svc){Serial.println("AMIGA BLE: HID service missing");return false;}
 auto map=svc.getCharacteristic(BLEUUID(uint16_t(0x2a4b)));String descriptor=map?map.readValue():String();BLEMouseReport::Map parsed;if(!parsed.parse(reinterpret_cast<const uint8_t*>(descriptor.c_str()),descriptor.length())){Serial.println("AMIGA BLE: unsupported HID report map");return false;}
 auto protocol=svc.getCharacteristic(BLEUUID(uint16_t(0x2a4e)));if(protocol&&!protocol.writeValue(uint8_t(1),false)){Serial.println("AMIGA BLE: report protocol failed");return false;}
 {std::lock_guard<std::mutex> guard(layoutMutex);reportMap=parsed;reportCount=0;}for(auto chr:svc.getCharacteristics()){if(chr.getUUID()!=BLEUUID(uint16_t(0x2a4d))||!chr.canNotify())continue;auto ref=chr.getDescriptor(BLEUUID(uint16_t(0x2908)));String v=ref?ref.readValue():String();if(v.length()!=2||uint8_t(v[1])!=1||!reportMap.supports(uint8_t(v[0])))continue;if(reportCount>=8)break;reports[reportCount++]={chr.getHandle(),uint8_t(v[0])};}
 if(!reportCount){Serial.println("AMIGA BLE: no mouse input report");return false;}
 // Publish immutable layout before notifications are enabled.
 state=Connected;int subscribed=0;for(auto chr:svc.getCharacteristics())for(int i=0;i<reportCount;++i)if(chr.getHandle()==reports[i].handle){if(chr.subscribe(BLESubscription::Notify,notify))++subscribed;}
 if(!subscribed){state=Error;return false;}AmigaStartup::mark("BLE Maus bereit");Serial.printf("AMIGA BLE: connected; %d reports\n",subscribed);return true;
}
inline void worker(void*){bool initialized=false,enabled=false;Preferences store;store.begin("amigable",false);// No automatic radio initialization during application startup.
uint32_t retry=0;
 auto saved=store.getString("peer","");BTAddress raw(saved);BTAddress remembered(raw.data(),BTAddress::Type(store.getUChar("type",0)));bool havePeer=bool(raw);
 auto remember=[&](){auto peer=client.getConnInfo().getIdAddress();if(!peer)peer=client.getPeerAddress();remembered=peer;havePeer=bool(peer);store.putString("peer",peer.toString());store.putUChar("type",uint8_t(peer.type()));store.putBool("enabled",true);};
 for(;;){int action=command.exchange(0);if(action==2){enabled=false;havePeer=false;store.remove("peer");store.remove("type");store.putBool("enabled",false);if(initialized){BLE.getScan().stop();if(client&&client.isConnected())client.disconnect();BLE.getSecurity().deleteAllBonds();store.putBool("forget",false);}else store.putBool("forget",true);state=Off;if(mouse)mouse(0,0,0);}
  if(action==1||action==3){enabled=true;retry=0;if(client&&client.isConnected())client.disconnect();}
  if(enabled&&!initialized){state=Starting;AmigaStartup::mark("Bluetooth initialisieren");auto pins=BLE.setPins(18,19,17,16,15,14,32);auto rc=pins?BLE.begin("CrowPanel Amiga Mouse"):pins;if(!rc){Serial.printf("AMIGA BLE init: %s\n",rc.toString());state=Error;enabled=false;}else{initialized=true;uint32_t major=0,minor=0,patch=0;hostedGetSlaveVersion(&major,&minor,&patch);Serial.printf("AMIGA BLE: C6 firmware %lu.%lu.%lu\n",(unsigned long)major,(unsigned long)minor,(unsigned long)patch);if(store.getBool("forget",false)){BLE.getSecurity().deleteAllBonds();store.putBool("forget",false);}AmigaStartup::mark("Bluetooth bereit");auto security=BLE.getSecurity();security.setIOCapability(BLEIOCapability::NoInputNoOutput);security.setAuthenticationMode(true,false,true);if(!havePeer){auto peers=BLE.getSecurity().getBondedDevices();if(!peers.empty()){remembered=peers.front();havePeer=true;}}auto scan=BLE.getScan();scan.setActiveScan(true);scan.setInterval(160);scan.setWindow(80);scan.onResult(discovered);}}
  if(state==Connected&&client&&!client.isConnected()){state=Missing;if(mouse)mouse(0,0,0);}
  if(enabled&&initialized&&(!client||!client.isConnected())&&int32_t(millis()-retry)>=0){if(mouse)mouse(0,0,0);
   if(havePeer){address=remembered;if(connect()){remember();retry=millis()+10000;continue;}if(client&&client.isConnected())client.disconnect();}
   state=Scanning;found=false;auto scan=BLE.getScan();scan.clearResults();auto rc=scan.start(15000);if(!rc){Serial.printf("AMIGA BLE scan: %s\n",rc.toString());state=Error;retry=millis()+10000;}else{uint32_t start=millis();while(!found.load(std::memory_order_acquire)&&millis()-start<15000&&!command.load())vTaskDelay(pdMS_TO_TICKS(50));scan.stop();if(command.load())continue;if(found){if(connect())remember();else{if(client&&client.isConnected())client.disconnect();state=Error;}}else state=Missing;retry=millis()+10000;}}
  vTaskDelay(pdMS_TO_TICKS(100));
 }
}
inline TaskHandle_t task=nullptr;
inline bool launch(int action){command=action;if(task)return true;state=Starting;if(xTaskCreatePinnedToCore(worker,"amiga-ble",12288,nullptr,2,&task,1)!=pdPASS){task=nullptr;command=0;state=Error;Serial.println("AMIGA BLE: task allocation failed");return false;}return true;}
inline void begin(void(*m)(int,int,uint8_t)){mouse=m;state=Off;Preferences store;store.begin("amigable",true);autoArmed=store.getBool("enabled",false)&&!AmigaStartup::recovering;store.end();autoAt=millis()+1500;}
inline void tick(bool menuReady){if(autoArmed&&menuReady&&int32_t(millis()-autoAt)>=0){autoArmed=false;launch(3);}}
}
