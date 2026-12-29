#pragma once
#include "Arduino.h"
#include <deque>
#include <vector>
struct Datagram{IPAddress from,to;std::vector<uint8_t>bytes;};
extern std::deque<Datagram> wire[2];
extern std::vector<Datagram> history;
extern bool linkUp,dropNextFrameChunk,dropNextControl,dropNextAck;
class WiFiUDP{
 Datagram tx,rx;size_t pos=0;
public:
 bool begin(uint16_t){return true;}
 int beginPacket(IPAddress ip,uint16_t){tx={IPAddress(192,168,1,endpoint+10),ip,{}};return 1;}
 size_t write(const uint8_t*p,size_t n){tx.bytes.insert(tx.bytes.end(),p,p+n);return n;}
 int endPacket(){history.push_back(tx);if(linkUp&&(tx.to[3]==255||tx.to[3]==uint8_t(11-endpoint))){
   if(dropNextControl&&tx.bytes.size()>50&&tx.bytes[5]==5){dropNextControl=false;return 1;}
   if(dropNextAck&&tx.bytes.size()>50&&tx.bytes[5]==7){dropNextAck=false;return 1;}
   if(dropNextFrameChunk&&tx.bytes.size()>50&&tx.bytes[5]==6){dropNextFrameChunk=false;return 1;}
   wire[1-endpoint].push_back(tx);
 }return 1;}
 int parsePacket(){if(wire[endpoint].empty())return 0;rx=wire[endpoint].front();wire[endpoint].pop_front();pos=0;return rx.bytes.size();}
 IPAddress remoteIP(){return rx.from;}
 int read(uint8_t*p,size_t n){n=std::min(n,rx.bytes.size()-pos);memcpy(p,rx.bytes.data()+pos,n);pos+=n;return n;}
 void flush(){pos=rx.bytes.size();}
 int available(){return rx.bytes.size()-pos;}
 int read(){return available()?rx.bytes[pos++]:-1;}
};
