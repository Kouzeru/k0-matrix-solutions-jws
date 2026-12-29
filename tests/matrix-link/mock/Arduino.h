#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <algorithm>
#include <string>
using std::max; using std::min;
using String=std::string;
#define PROGMEM
extern uint32_t simTime;
extern int endpoint;
inline uint32_t millis(){return simTime;}
struct IPAddress {
 uint8_t a[4]={0,0,0,0};
 IPAddress()=default;IPAddress(uint8_t x,uint8_t y,uint8_t z,uint8_t w):a{x,y,z,w}{}
 uint8_t& operator[](int i){return a[i];} uint8_t operator[](int i)const{return a[i];}
 bool operator==(const IPAddress&o)const{return memcmp(a,o.a,4)==0;}
 bool operator!=(const IPAddress&o)const{return !(*this==o);}
};

struct FakeESP{size_t getFreeHeap(){return 128*1024;}size_t getMaxAllocHeap(){return 128*1024;}};
static FakeESP ESP;
