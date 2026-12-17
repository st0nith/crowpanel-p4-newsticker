#pragma once
#include <stdint.h>
namespace FrameFence {
struct Swap {
 int front=0,pending=-1;uint32_t after=0;
 bool ready(uint32_t sequence){if(pending>=0){if(int32_t(sequence-after)<0)return false;front=pending;pending=-1;}return true;}
 int back()const{return 1-front;}
 void submitted(uint32_t sequence){pending=back();after=sequence+2;}
};
}
