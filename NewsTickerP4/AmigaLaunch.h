#pragma once
#include <esp_ota_ops.h>
#include <esp_app_desc.h>
#include <esp_image_format.h>
void stopPodcastForAmiga();
namespace AmigaInstall {
inline esp_ota_handle_t handle=0;inline bool allowed=false,failed=false,found=false;inline size_t bytes=0,match=0;inline int readyCache=-1;inline String error;
// Obfuscated locally so the ticker binary cannot pass the Amiga image marker check.
static const uint8_t tag[]={27,23,19,111,106,106,119,25,8,21,13,10,27,20,31,22,119,10,110,119,104,106,104,108,107,104,107,111,119,12,107};
inline void inspect(const uint8_t*data,size_t size){for(size_t n=0;n<size;++n){if(data[n]==uint8_t(tag[match]^0x5a)){if(++match==sizeof(tag)){found=true;match=0;}}else match=data[n]==uint8_t(tag[0]^0x5a)?1:0;}}
inline const esp_partition_t*partition(){return esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_1,nullptr);}
inline bool ready(){if(readyCache>=0)return readyCache;auto*p=partition();esp_app_desc_t desc{};if(!p||esp_ota_get_partition_description(p,&desc)!=ESP_OK){readyCache=0;return false;}esp_image_metadata_t meta{};esp_partition_pos_t position{p->address,p->size};if(esp_image_verify(ESP_IMAGE_VERIFY_SILENT,&position,&meta)!=ESP_OK){readyCache=0;return false;}uint8_t data[2048];found=false;match=0;for(size_t at=0;at<meta.image_len&&!found;at+=sizeof(data)){size_t count=std::min<size_t>(sizeof(data),meta.image_len-at);if(esp_partition_read(p,at,data,count)!=ESP_OK)break;inspect(data,count);delay(1);}readyCache=found;return readyCache;}
inline void cancel(){amigaInstalling=false;if(handle){esp_ota_abort(handle);handle=0;}readyCache=-1;}
inline void upload(){auto&u=server.upload();
 if(u.status==UPLOAD_FILE_START){cancel();allowed=false;failed=false;found=false;match=bytes=0;error="";if(!validPost())return;allowed=true;auto*p=partition();if(!p||p->address==esp_ota_get_running_partition()->address){failed=true;error="Zweiter Programmspeicher nicht verfuegbar";return;}amigaInstalling=true;stopPodcastForAmiga();if(esp_ota_begin(p,OTA_SIZE_UNKNOWN,&handle)!=ESP_OK){failed=true;error="Amiga-Speicher konnte nicht vorbereitet werden";handle=0;amigaInstalling=false;}}
 else if(u.status==UPLOAD_FILE_WRITE&&allowed&&!failed){auto*p=partition();if(!handle||!p||u.currentSize>p->size-bytes){failed=true;error="Datei ist zu gross";cancel();return;}inspect(u.buf,u.currentSize);if(esp_ota_write(handle,u.buf,u.currentSize)!=ESP_OK){failed=true;error="Schreiben fehlgeschlagen";cancel();return;}bytes+=u.currentSize;}
 else if(u.status==UPLOAD_FILE_END&&allowed&&!failed){if(!handle||!found||!bytes){failed=true;error="Keine passende Amiga500P4-Firmware";cancel();return;}auto h=handle;handle=0;if(esp_ota_end(h)!=ESP_OK){failed=true;error="Firmwarepruefung fehlgeschlagen";}readyCache=failed?0:1;}
 else if(u.status==UPLOAD_FILE_ABORTED){failed=true;error="Upload abgebrochen";cancel();}
}
inline void finish(){amigaInstalling=false;if(!allowed)return;if(handle){failed=true;error="Upload unvollstaendig";cancel();}if(failed){server.send(400,"text/plain",error);return;}server.sendHeader("Location","/");server.send(303,"text/plain","Amiga installiert. Start ueber Hauptseite > Amiga 500.");}
}
bool launchAmiga(){if(!AmigaInstall::ready())return false;auto*p=AmigaInstall::partition();stopPodcastForAmiga();if(!p||esp_ota_set_boot_partition(p)!=ESP_OK)return false;delay(150);ESP.restart();return true;}
void drawAmigaPage(){if(!pageDirty)return;Hud::base(tft);tft.fillRect(88,12,tft.width()-276,80,Hud::BACKGROUND);Hud::fitText(tft,92,16,tft.width()-292,"AMIGA 500",Hud::TEXT,2);Hud::text(tft,32,150,"EIGENER BETRIEBSMODUS",Hud::ORANGE);Hud::fitText(tft,32,200,tft.width()-64,"ROM UND ADF VON MICROSD / BLUETOOTH-MAUS",Hud::TEXT);Hud::fitText(tft,32,240,tft.width()-64,"RUECKKEHR UEBER HOME IM AMIGA-MODUS",Hud::MUTED);
 if(Hud::dashboard())DashboardUI::button(tft,32,310,tft.width()-64,74,true);else Hud::frame(tft,32,310,tft.width()-64,74);if(Hud::dashboard())DashboardText::inBox(tft,48,310,tft.width()-96,74,AmigaInstall::ready()?"AMIGA STARTEN":"ZUERST IM WEBINTERFACE INSTALLIEREN",Hud::ON_ACCENT,1,true);else Hud::fitText(tft,48,330,tft.width()-96,AmigaInstall::ready()?"AMIGA STARTEN":"ZUERST IM WEBINTERFACE INSTALLIEREN",Hud::ORANGE,1);Hud::fitText(tft,32,420,tft.width()-64,"PODCASTS UND ABRUFE PAUSIEREN IM AMIGA",Hud::MUTED);pageDirty=false;}
