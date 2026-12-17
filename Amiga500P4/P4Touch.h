#pragma once
#include <Wire.h>
#include "TouchGeometry.h"
// Native GT911 coordinates are mapped to the same four orientations as the framebuffer.
class P4Touch {
  uint8_t address=0;
  bool pressed=false;
  uint32_t lastPoll=0;
  int x=0,y=0;
  bool readStatus(uint8_t& value){
    Wire.beginTransmission(address);Wire.write(0x81);Wire.write(0x4e);
    if(Wire.endTransmission(false)!=0)return false;
    if(Wire.requestFrom(address,uint8_t(1))!=1)return false;
    value=Wire.read();return true;
  }
public:
  TouchGeometry::Point logical(uint8_t rotation)const{return TouchGeometry::logical(x,y,rotation);}
  bool begin(){
    Wire.begin(45,46,400000);Wire.setTimeOut(30);
    pinMode(40,OUTPUT);pinMode(42,OUTPUT);digitalWrite(40,LOW);digitalWrite(42,LOW);delay(10);
    digitalWrite(40,HIGH);delay(50);pinMode(42,INPUT);delay(50);
    for(uint8_t candidate:{uint8_t(0x5d),uint8_t(0x14)}){
      Wire.beginTransmission(candidate);if(Wire.endTransmission()==0){address=candidate;return true;}
    }
    Serial.println("GT911 nicht erreichbar; Seitenwechsel weiter per BOOT oder Webinterface.");return false;
  }
  bool touched(){
    if(!address)return false;
    if(uint32_t(millis()-lastPoll)<20)return pressed;
    lastPoll=millis();uint8_t status=0;
    if(!readStatus(status)){pressed=false;return false;}
    if(status&0x80){
      pressed=(status&15)>0&&(status&15)<=5;
      if(pressed){Wire.beginTransmission(address);Wire.write(0x81);Wire.write(0x50);
        if(Wire.endTransmission(false)==0&&Wire.requestFrom(address,uint8_t(4))==4){uint8_t b[4];for(int i=0;i<4;++i)b[i]=Wire.read();x=b[0]|(b[1]<<8);y=b[2]|(b[3]<<8);if(x>=1024||y>=600)pressed=false;}else pressed=false;}
      Wire.beginTransmission(address);Wire.write(0x81);Wire.write(0x4e);Wire.write(uint8_t(0));Wire.endTransmission();
    }
    return pressed;
  }
};
