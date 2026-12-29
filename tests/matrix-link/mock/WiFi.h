#pragma once
#include "Arduino.h"
enum{WL_CONNECTED=3,WIFI_AP=2,WIFI_STA=1};
struct FakeWiFi{
 void macAddress(uint8_t*p){memset(p,0,6);p[5]=endpoint+1;}
 int status(){return WL_CONNECTED;}
 IPAddress localIP(){return IPAddress(192,168,1,endpoint+10);}
 IPAddress subnetMask(){return IPAddress(255,255,255,0);}
 IPAddress softAPIP(){return IPAddress();}
 int getMode(){return WIFI_STA;}
 void persistent(bool){}
 void begin(const char*,const char*){}
 void begin(){}
};
extern FakeWiFi WiFi;
