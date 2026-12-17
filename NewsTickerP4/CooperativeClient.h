#pragma once
#include <cstddef>
#include <cstdint>

// HTTPClient receives this object as NetworkClient&, so every overridden read
// path must cooperate, including inherited Stream::readStringUntil/timedRead.
// Scheduler::pause must block for a real tick, not just yield at equal priority.
template<class Base,class Scheduler>
class CooperativeClient:public Base {
  uint32_t started=Scheduler::now(),budget,lastPause=started;
  bool expired() {
    if(uint32_t(Scheduler::now()-started)<budget)return false;
    Base::stop();cooperate(true);return true;
  }
  void cooperate(bool waiting=false) {
    if(waiting || uint32_t(Scheduler::now()-lastPause)>=4) {
      Scheduler::pause();lastPause=Scheduler::now();
    }
  }
public:
  explicit CooperativeClient(uint32_t totalTimeout=65000):budget(totalTimeout){}
  int available()override {
    if(expired())return 0;
    int n=Base::available();cooperate(n<=0);return n;
  }
  int read(uint8_t* data,size_t length)override {
    if(expired())return -1;
    int n=Base::read(data,length);cooperate(n<=0);return n;
  }
  int read()override {
    uint8_t value=0;return read(&value,1)>0?int(value):-1;
  }
  int peek()override {
    if(expired())return -1;
    int n=Base::peek();cooperate(n<0);return n;
  }
  uint8_t connected()override {return expired()?0:Base::connected();}
  size_t readBytes(char* buffer,size_t length)override {
    size_t received=0;uint32_t progressedAt=Scheduler::now();
    while(received<length && !expired()) {
      int n=read(reinterpret_cast<uint8_t*>(buffer)+received,length-received);
      if(n>0) {received+=size_t(n);progressedAt=Scheduler::now();}
      else if(uint32_t(Scheduler::now()-progressedAt)>=this->getTimeout() || !connected()) {
        // HTTPClient otherwise retries a zero-byte read without reducing its
        // remaining Content-Length. Close so it exits with a partial-read error.
        Base::stop();break;
      }
    }
    return received;
  }
  size_t readBytes(uint8_t* buffer,size_t length)override {
    return readBytes(reinterpret_cast<char*>(buffer),length);
  }
};
