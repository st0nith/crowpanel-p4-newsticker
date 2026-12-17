#pragma once
#include <Preferences.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
namespace AmigaStartup {
inline String fault;inline bool recovering=false;
inline bool crashed(int reason){return reason==ESP_RST_PANIC||reason==ESP_RST_TASK_WDT||reason==ESP_RST_INT_WDT||reason==ESP_RST_WDT||reason==ESP_RST_BROWNOUT;}
inline void mark(const char*stage){Preferences log;if(log.begin("amistart",false)){log.putString("stage",stage);log.end();}Serial.printf("AMIGA START: %s internal=%u largest=%u psram=%u\n",stage,unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));}
inline void begin(){Preferences log;int reason=esp_reset_reason();recovering=crashed(reason);if(log.begin("amistart",false)){if(crashed(reason)){String stage=log.getString("stage","vor setup / unbekannt");log.putString("fault",stage);log.putInt("reason",reason);}String saved=log.getString("fault","");if(saved.length())fault="Letzter Fehler: "+saved+" / Reset "+String(log.getInt("reason",0));log.end();}Serial.printf("AMIGA RESET: %d %s\n",reason,fault.c_str());mark("App gestartet");}
}
