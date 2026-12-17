#pragma once
#include <freertos/FreeRTOS.h>
#include <atomic>
#include <freertos/semphr.h>
namespace NetworkGate {
inline SemaphoreHandle_t mutex=nullptr;
inline std::atomic<bool> audioUrgent{false};
inline bool begin(){mutex=xSemaphoreCreateMutex();return mutex!=nullptr;}
// Feed/league catalogue requests share one TLS budget. Audio streams remain independent.
struct Lease {bool held=false;Lease(){if(audioUrgent.load())return;held=mutex&&xSemaphoreTake(mutex,pdMS_TO_TICKS(70000))==pdTRUE;if(held&&audioUrgent.load()){xSemaphoreGive(mutex);held=false;}}~Lease(){if(held)xSemaphoreGive(mutex);}};
}
