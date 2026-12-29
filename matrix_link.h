#pragma once
#include <Arduino.h>
#include <WiFiUdp.h>
#include <stdlib.h>
#include "matrix_link_wire.h"
#include "matrix_device_defaults.h"
#ifndef MATRIX_LINK_KEY
#define MATRIX_LINK_KEY ""
#endif
#ifndef MATRIX_LINK_DIRECT_SSID
#define MATRIX_LINK_DIRECT_SSID ""
#endif
#ifndef MATRIX_LINK_DIRECT_PASSWORD
#define MATRIX_LINK_DIRECT_PASSWORD ""
#endif
#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <bearssl/bearssl.h>
extern "C" {
#include <user_interface.h>
}
#elif defined(ESP32)
#include <WiFi.h>
#include <mbedtls/md.h>
#include <esp_system.h>
#else
#error Matrix Link supports ESP8266 and ESP32
#endif

namespace ml {
inline uint64_t random64(){
#if defined(ESP8266)
  uint64_t x=(uint64_t(os_random())<<32)|os_random();
#else
  uint64_t x=(uint64_t(esp_random())<<32)|esp_random();
#endif
  return x?x:1;
}
inline uint64_t deviceId(){
  uint8_t mac[6];WiFi.macAddress(mac);uint64_t x=0;
  for(int i=0;i<6;i++)x=(x<<8)|mac[i];return x?x:1;
}
inline bool hasKey(){return sizeof(MATRIX_LINK_KEY)-1>=16;}
inline bool sign(const uint8_t*msg,size_t n,uint8_t*tag){
  memset(tag,0,TAG);
  if(!hasKey())return true;
  uint8_t digest[32];
#if defined(ESP8266)
  br_hmac_key_context kc; br_hmac_context ctx;
  br_hmac_key_init(&kc,&br_sha256_vtable,MATRIX_LINK_KEY,sizeof(MATRIX_LINK_KEY)-1);
  br_hmac_init(&ctx,&kc,32);br_hmac_update(&ctx,msg,n);br_hmac_out(&ctx,digest);
#else
  const mbedtls_md_info_t* md=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if(!md||mbedtls_md_hmac(md,(const unsigned char*)MATRIX_LINK_KEY,sizeof(MATRIX_LINK_KEY)-1,msg,n,digest)!=0)return false;
#endif
  memcpy(tag,digest,TAG);return true;
}
struct Hooks {
  // All callbacks run in the sketch loop; no flash writes or OTA commands.
  void (*state)(State&);
  void (*onState)(const State&,uint8_t);
  void (*control)(uint8_t action,uint8_t value);
  void (*snapshot)(uint8_t* destination); // native gray8 or explicit LE RGB565
  void (*present)(const uint8_t* pixels); // complete, aspect-fit receiver-native image
};
class Link {
  WiFiUDP udp; Hooks hooks; uint8_t role,fmt; uint16_t w,h;
  uint64_t id=0,boot=0;uint32_t seq=0;
  uint8_t pkt[PACKET],raw[PAYLOAD];
  uint64_t peerId=0,peerBoot=0,candidateId=0,candidateBoot=0,challenge=0;
  IPAddress peerIp,candidateIp;
  uint32_t peerSeq=0,lastPeer=0,lastHello=0,lastState=0,lastChallenge=0,lastStart=0;
  uint32_t lastFrame=0,lastChunk=0,lastRxFrame=0,nextFrame=0,rxFrame=0;
  uint32_t rxStarted=0,controlId=0,rxControlId=0,controlStarted=0,controlSent=0;
  uint8_t controlAction=0,controlValue=0,controlResult=0; uint8_t rxNext=0,rxFmt=0;uint16_t rxW=0,rxH=0;
  uint8_t txRow=0,*tx=nullptr,*rx=nullptr;
  bool started=false,active=false,seen=false,remoteMirror=false,localMirror=false,haveFrame=false,sending=false;
  uint8_t remoteRole=0;
  uint32_t lastDirect=0,firstLoop=0,lastSeen=0;
  size_t nativeSize()const{return size_t(w)*h*fmt;}
  uint8_t* allocFrame()const{
    const size_t n=nativeSize();
    // Reserve room for Wi-Fi, RTC and the existing web server even under pressure.
#if defined(ESP8266)
    if(ESP.getFreeHeap()<n+4096 || ESP.getMaxFreeBlockSize()<n) return nullptr;
#else
    if(ESP.getFreeHeap()<n+8192 || ESP.getMaxAllocHeap()<n) return nullptr;
#endif
    return static_cast<uint8_t*>(malloc(n));
  }
  bool send(IPAddress ip,uint8_t type,uint64_t to,const uint8_t*data,size_t n){
    if(n>PAYLOAD||(!hasKey()&&type!=HELLO))return false;
    uint32_t s=++seq;if(!s)s=++seq;
    Header head={type,role,id,boot,to,s,uint16_t(n)};
    if(!writeHeader(pkt,head))return false;
    if(n&&data!=pkt+HEADER)memcpy(pkt+HEADER,data,n);
    if(!sign(pkt,HEADER+n,pkt+HEADER+n))return false;
    if(!udp.beginPacket(ip,PORT))return false;
    if(udp.write(pkt,HEADER+n+TAG)!=HEADER+n+TAG){udp.endPacket();return false;}
    return udp.endPacket()==1;
  }
  void broadcastHello(){
    uint8_t b[5];put16(b,w);put16(b+2,h);b[4]=fmt;
    if(WiFi.status()==WL_CONNECTED){
      IPAddress ip=WiFi.localIP(),mask=WiFi.subnetMask(),bc;
      for(int i=0;i<4;i++)bc[i]=ip[i]|uint8_t(~mask[i]);
      send(bc,HELLO,0,b,sizeof b);
    }
    if((WiFi.getMode()&WIFI_AP)&&WiFi.softAPIP()!=IPAddress(0,0,0,0)){
      IPAddress bc=WiFi.softAPIP();bc[3]=255;send(bc,HELLO,0,b,sizeof b);
    }
  }
  void resetPeer(){
    active=false;remoteMirror=false;haveFrame=false;rxNext=0;sending=false;
    if(controlResult==1)controlResult=3;rxControlId=0;
    free(tx);tx=nullptr;free(rx);rx=nullptr;peerId=peerBoot=0;
  }
  void statePacket(){
    State s={};hooks.state(s);s.mirror=localMirror;
    if(!validState(s))return;
    uint8_t data[STATE_BYTES];encodeState(data,s);send(peerIp,STATE,peerBoot,data,sizeof data);
  }
  void incomingFrame(const uint8_t*data,size_t n,uint32_t now){
    if(!localMirror||(role==JWS&&remoteMirror))return;
    Chunk c;if(!readChunk(data,n,c))return;
    if((remoteRole==JWS&&c.h!=16)||(remoteRole==HUB&&c.h!=64))return;
    size_t bytes=size_t(c.w)*c.rows*c.fmt;
    if(c.codec==0){if(n-FRAME_HEAD!=bytes)return;memcpy(raw,data+FRAME_HEAD,bytes);}
    else if(!rleDecode(data+FRAME_HEAD,n-FRAME_HEAD,raw,bytes))return;
    if(c.row==0){
      if(rxFrame&&!newer(c.frame,rxFrame))return;
      if(!rx)rx=allocFrame();if(!rx)return;
      memset(rx,0,nativeSize());rxFrame=c.frame;rxW=c.w;rxH=c.h;rxFmt=c.fmt;rxNext=0;rxStarted=now;
    }
    if(!rx||c.frame!=rxFrame||c.w!=rxW||c.h!=rxH||c.fmt!=rxFmt||c.row!=rxNext||expires(now,rxStarted,1200))return;
    for(unsigned y=0;y<h;y++){
      unsigned sx,sy;if(!mapPixel(w/2,y,w,h,c.w,c.h,sx,sy)||sy<c.row||sy>=unsigned(c.row+c.rows))continue;
      for(unsigned x=0;x<w;x++){
        if(!mapPixel(x,y,w,h,c.w,c.h,sx,sy))continue;
        size_t src=(size_t(sy-c.row)*c.w+sx)*c.fmt,dst=(size_t(y)*w+x)*fmt;
        uint16_t color=c.fmt==GRAY8?gray565(raw[src]):u16(raw+src);
        if(fmt==GRAY8)rx[dst]=c.fmt==GRAY8?raw[src]:gray(color);else put16(rx+dst,color);
      }
    }
    rxNext+=c.rows;
    if(rxNext==rxH){hooks.present(rx);haveFrame=true;lastRxFrame=now;rxNext=0;}
  }
  void receive(uint32_t now){
    for(int work=0;work<6;work++){
      int n=udp.parsePacket();if(n<=0)break;
      IPAddress ip=udp.remoteIP();if(n>int(PACKET)){
#if defined(ESP32)
        udp.flush(); // NetworkUDP must release its current receive buffer.
#endif
        // ESP8266 UdpContext::next() discards the previous pbuf chain.
        continue;
      }
      if(udp.read(pkt,n)!=n)continue;
      Header hd;if(!readHeader(pkt,n,hd)||hd.role==role||hd.id==id)continue;
      const uint8_t*data=pkt+HEADER;uint8_t tag[TAG];
      if(!sign(pkt,HEADER+hd.len,tag)||!equalTag(tag,pkt+HEADER+hd.len))continue;
      if(hd.type==HELLO){
        if(hd.len!=5||!geometry(u16(data),u16(data+2),data[4]))continue;
        if((hd.role==JWS&&u16(data+2)!=16)||(hd.role==HUB&&u16(data+2)!=64))continue;
        seen=true;lastSeen=now;
        if(!hasKey())continue;
        if(active&&peerId==hd.id&&peerBoot==hd.boot)continue;
        if(active&&peerId!=hd.id)continue; // one matched opposite model
        if(candidateId!=hd.id||candidateBoot!=hd.boot||expires(now,lastChallenge,1000)){
          candidateId=hd.id;candidateBoot=hd.boot;candidateIp=ip;challenge=random64();lastChallenge=now;
          uint8_t v[8];put64(v,challenge);send(ip,CHALLENGE,hd.boot,v,8);
        }continue;
      }
      if(!hasKey()||hd.to!=boot)continue;
      if(hd.type==CHALLENGE){
        if(hd.len==8){uint8_t v[8];memcpy(v,data,8);send(ip,RESPONSE,hd.boot,v,8);}continue;
      }
      if(hd.type==RESPONSE){
        if(hd.len!=8||!challenge||hd.id!=candidateId||hd.boot!=candidateBoot||ip!=candidateIp||u64(data)!=challenge||expires(now,lastChallenge,4000))continue;
        resetPeer();peerId=hd.id;peerBoot=hd.boot;peerIp=ip;peerSeq=hd.seq;remoteRole=hd.role;lastPeer=now;active=true;
        challenge=0;rxFrame=0;statePacket();continue;
      }
      if(!active||hd.id!=peerId||hd.boot!=peerBoot||ip!=peerIp||!newer(hd.seq,peerSeq))continue;
      peerSeq=hd.seq;lastPeer=now;
      if(hd.type==STATE){State s;if(decodeState(data,hd.len,s)){
        // Do not start a feedback loop: a receiver does not publish its mirrored frame.
        remoteMirror=s.mirror;hooks.onState(s,remoteRole);
      }}else if(hd.type==CONTROL&&hd.len==6){
        uint32_t cid=u32(data);uint8_t action=data[4],value=data[5];
        if(!cid||action<BRIGHTNESS||action>MIRROR||(action==MIRROR&&value>1)||(action==BUTTON&&(value<1||value>3)))continue;
        if(!rxControlId||newer(cid,rxControlId)){
          rxControlId=cid;if(action==MIRROR)setMirror(value);else hooks.control(action,value);
        }
        if(cid==rxControlId){uint8_t v[4];put32(v,cid);send(peerIp,CONTROL_ACK,peerBoot,v,4);}
      }else if(hd.type==CONTROL_ACK&&hd.len==4){
        if(controlResult==1&&u32(data)==controlId)controlResult=2;
      }else if(hd.type==FRAME)incomingFrame(data,hd.len,now);
    }
  }
  void retryControl(uint32_t now){
    if(controlResult!=1)return;
    if(!active||expires(now,controlStarted,2000)){controlResult=3;return;}
    if(!expires(now,controlSent,200))return;controlSent=now;
    uint8_t data[6];put32(data,controlId);data[4]=controlAction;data[5]=controlValue;
    send(peerIp,CONTROL,peerBoot,data,sizeof data);
  }
  void stream(uint32_t now){
    if(!active||!remoteMirror||(localMirror&&role!=JWS)){sending=false;free(tx);tx=nullptr;return;}
    if(!sending){
      if(!expires(now,lastFrame,120))return;
      if(!tx)tx=allocFrame();if(!tx)return;
      hooks.snapshot(tx);sending=true;txRow=0;if(!++nextFrame)++nextFrame;lastFrame=now;
    }
    if(!expires(now,lastChunk,2))return;lastChunk=now;
    for(unsigned budget=0;budget<4&&sending;budget++){
    uint8_t rows=(PAYLOAD-FRAME_HEAD)/(w*fmt);if(rows>h-txRow)rows=h-txRow;
    size_t bytes=size_t(rows)*w*fmt;const uint8_t* pixels=tx+size_t(txRow)*w*fmt;
    uint8_t*payload=pkt+HEADER;size_t encoded=rleEncode(pixels,bytes,payload+FRAME_HEAD,PAYLOAD-FRAME_HEAD);
    bool compressed=encoded&&encoded<bytes;
    if(!compressed){encoded=bytes;memcpy(payload+FRAME_HEAD,pixels,bytes);}
    Chunk ck={nextFrame,w,h,fmt,txRow,rows,uint8_t(compressed)};writeChunk(payload,ck);
    if(!send(peerIp,FRAME,peerBoot,payload,FRAME_HEAD+encoded)){sending=false;return;}
    txRow+=rows;if(txRow==h)sending=false;
    }
  }
  void fallback(uint32_t now){
#if defined(ESP32)
    // Only join an explicitly configured JWS AP. Never scan/join arbitrary peers or overwrite saved router credentials.
    if(hasKey()&&sizeof(MATRIX_LINK_DIRECT_SSID)>1&&sizeof(MATRIX_LINK_DIRECT_PASSWORD)>8&&
       WiFi.status()!=WL_CONNECTED&&expires(now,firstLoop,20000)&&expires(now,lastDirect,20000)){
      lastDirect=now;WiFi.persistent(false);WiFi.begin(MATRIX_LINK_DIRECT_SSID,MATRIX_LINK_DIRECT_PASSWORD);
    }
#endif
  }
public:
  Link(uint8_t role_,uint16_t w_,uint16_t h_,uint8_t fmt_,Hooks hooks_):hooks(hooks_),role(role_),fmt(fmt_),w(w_),h(h_){}
  ~Link(){free(tx);free(rx);}
  Link(const Link&)=delete;Link& operator=(const Link&)=delete;
  void begin(){id=deviceId();boot=random64();firstLoop=millis();lastHello=firstLoop-2000;}
  void poll(){
    uint32_t now=millis();fallback(now);
    if(!started){if(!expires(now,lastStart,500))return;lastStart=now;started=udp.begin(PORT);if(!started)return;}
    receive(now);
    if(active&&expires(now,lastPeer,7500))resetPeer();
    if(expires(now,lastHello,2000)){lastHello=now;broadcastHello();}
    if(active&&expires(now,lastState,1000)){lastState=now;statePacket();}
    retryControl(now);
  }
  void afterDraw(){uint32_t now=millis();stream(now);if(!localMirror&&rx){free(rx);rx=nullptr;}}
  void setMirror(bool enabled){if(localMirror==enabled)return;localMirror=enabled;haveFrame=false;rxNext=0;rxFrame=0;if(!enabled){free(rx);rx=nullptr;}}
  bool mirrored()const{return active&&localMirror&&!(role==JWS&&remoteMirror)&&haveFrame&&!expires(millis(),lastRxFrame,1500);}
  bool connected()const{return active;}
  bool discovered()const{return seen&&!expires(millis(),lastSeen,7500);}
  bool wantsMirror()const{return localMirror;}
  uint8_t commandStatus()const{return controlResult;}
  bool sendControl(uint8_t action,uint8_t value){
    if(!active||controlResult==1||!hasKey()||action<BRIGHTNESS||action>MIRROR||(action==MIRROR&&value>1)||(action==BUTTON&&(value<1||value>3)))return false;
    if(!++controlId)++controlId;controlAction=action;controlValue=value;controlResult=1;controlStarted=millis();controlSent=controlStarted-200;retryControl(controlStarted);return true;
  }
};
}
