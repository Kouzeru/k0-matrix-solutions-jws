#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// K0 Matrix Link v1. All integers are explicit little-endian, never native structs.
namespace ml {
constexpr uint16_t PORT=41415;
constexpr size_t HEADER=38, TAG=16, PAYLOAD=960, PACKET=HEADER+PAYLOAD+TAG;
enum Type:uint8_t { HELLO=1, CHALLENGE=2, RESPONSE=3, STATE=4, CONTROL=5, FRAME=6, CONTROL_ACK=7 };
enum Role:uint8_t { JWS=1, HUB=2 };
enum Format:uint8_t { GRAY8=1, RGB565=2 };
enum Action:uint8_t { BRIGHTNESS=1, BUTTON=2, MIRROR=3 };
inline uint16_t u16(const uint8_t*p){return uint16_t(p[0])|uint16_t(p[1])<<8;}
inline uint32_t u32(const uint8_t*p){return uint32_t(u16(p))|uint32_t(u16(p+2))<<16;}
inline uint64_t u64(const uint8_t*p){return uint64_t(u32(p))|uint64_t(u32(p+4))<<32;}
inline void put16(uint8_t*p,uint16_t x){p[0]=x;p[1]=x>>8;}
inline void put32(uint8_t*p,uint32_t x){put16(p,x);put16(p+2,x>>16);}
inline void put64(uint8_t*p,uint64_t x){put32(p,x);put32(p+4,x>>32);}
inline bool equalTag(const uint8_t*a,const uint8_t*b){uint8_t v=0; for(size_t i=0;i<TAG;i++)v|=a[i]^b[i]; return v==0;}
struct Header { uint8_t type,role; uint64_t id,boot,to; uint32_t seq; uint16_t len; };
inline bool validHeader(const Header&h){
  return h.type>=HELLO && h.type<=CONTROL_ACK && (h.role==JWS||h.role==HUB) && h.id && h.boot && h.seq && h.len<=PAYLOAD && (h.type==HELLO ? h.to==0 : h.to!=0);
}
inline bool writeHeader(uint8_t*p,const Header&h){
  if(!validHeader(h)) return false;
  memcpy(p,"K0ML",4);p[4]=1;p[5]=h.type;p[6]=h.role;p[7]=0;
  put64(p+8,h.id);put64(p+16,h.boot);put64(p+24,h.to);put32(p+32,h.seq);put16(p+36,h.len);return true;
}
inline bool readHeader(const uint8_t*p,size_t n,Header&h){
  if(n<HEADER+TAG||memcmp(p,"K0ML",4)||p[4]!=1||p[7])return false;
  h={p[5],p[6],u64(p+8),u64(p+16),u64(p+24),u32(p+32),u16(p+36)};
  return validHeader(h)&&n==HEADER+h.len+TAG;
}
inline bool newer(uint32_t a,uint32_t b){return a!=b && uint32_t(a-b)<0x80000000u;}
inline bool expires(uint32_t now,uint32_t since,uint32_t ms){return uint32_t(now-since)>=ms;}
inline bool validDate(unsigned y,unsigned m,unsigned d){
  if(y<2023||y>2099||m<1||m>12||d<1)return false;
  static const uint8_t max[]={31,28,31,30,31,30,31,31,30,31,30,31};
  return d<=unsigned(max[m-1])+unsigned(m==2&&y%4==0);
}
constexpr size_t STATE_BYTES=48;
struct State {
  uint16_t y; uint8_t m,d; uint32_t seconds; uint16_t ms;
  uint8_t quality,brightness,mirror,hasSchedule; uint32_t prayers[8];
};
inline bool validState(const State&s){
  if(s.quality>2||s.mirror>1||s.hasSchedule>1||s.ms>=1000||s.seconds>=86400)return false;
  if((s.quality||s.hasSchedule)&&!validDate(s.y,s.m,s.d))return false;
  if(s.hasSchedule) for(int i=0;i<8;i++)if(s.prayers[i]>=86400||(i&&s.prayers[i]<s.prayers[i-1]))return false;
  return true;
}
inline void encodeState(uint8_t*p,const State&s){
  memset(p,0,STATE_BYTES);put16(p,s.y);p[2]=s.m;p[3]=s.d;put32(p+4,s.seconds);put16(p+8,s.ms);
  p[10]=s.quality;p[11]=s.brightness;p[12]=s.mirror;p[13]=s.hasSchedule;
  for(int i=0;i<8;i++)put32(p+16+i*4,s.prayers[i]);
}
inline bool decodeState(const uint8_t*p,size_t n,State&s){
  if(n!=STATE_BYTES||p[14]||p[15])return false;
  s.y=u16(p);s.m=p[2];s.d=p[3];s.seconds=u32(p+4);s.ms=u16(p+8);
  s.quality=p[10];s.brightness=p[11];s.mirror=p[12];s.hasSchedule=p[13];
  for(int i=0;i<8;i++)s.prayers[i]=u32(p+16+i*4);
  return validState(s);
}
inline bool preferClock(uint8_t remote,uint8_t local,uint8_t remoteRole){
  return remote && (remote>local || (remote==local&&remoteRole==JWS));
}
inline bool geometry(uint16_t w,uint16_t h,uint8_t fmt){return w==128&&((h==16&&(fmt==GRAY8||fmt==RGB565))||(h==64&&fmt==RGB565));}
inline uint16_t gray565(uint8_t x){return uint16_t((x>>3)<<11|(x>>2)<<5|(x>>3));}
inline uint8_t gray(uint16_t x){uint16_t r=(x>>11)*255/31,g=((x>>5)&63)*255/63,b=(x&31)*255/31;return uint8_t((77*r+150*g+29*b+128)>>8);}
// A pixel-perfect native image or nearest-neighbour aspect-fit across differently sized panels.
inline bool mapPixel(unsigned x,unsigned y,unsigned dw,unsigned dh,unsigned sw,unsigned sh,unsigned&sx,unsigned&sy){
  unsigned fw=dw,fh=dh;
  if(dw*sh>dh*sw)fw=dh*sw/sh;else if(dw*sh<dh*sw)fh=dw*sh/sw;
  unsigned ox=(dw-fw)/2,oy=(dh-fh)/2;
  if(x<ox||y<oy||x>=ox+fw||y>=oy+fh)return false;
  sx=(x-ox)*sw/fw;sy=(y-oy)*sh/fh;return true;
}
// Each chunk is independently RLE coded (or raw) and output must remain in scratch until the whole chunk validates.
inline size_t rleEncode(const uint8_t*src,size_t n,uint8_t*out,size_t cap){
  size_t i=0,o=0;
  while(i<n){size_t run=1;while(i+run<n&&run<128&&src[i+run]==src[i])run++;
    if(run>=3){if(o+2>cap)return 0;out[o++]=uint8_t(0x80|(run-1));out[o++]=src[i];i+=run;}
    else {size_t start=i;i+=run;while(i<n&&i-start<128){size_t k=1;while(i+k<n&&k<3&&src[i+k]==src[i])k++;if(k>=3)break;i++;}size_t len=i-start;if(o+1+len>cap)return 0;out[o++]=uint8_t(len-1);memcpy(out+o,src+start,len);o+=len;}
  }return o;
}
inline bool rleDecode(const uint8_t*src,size_t n,uint8_t*out,size_t expected){
  size_t i=0,o=0;while(i<n){unsigned b=src[i++],len=(b&127)+1;if(len>expected-o)return false;
    if(b&128){if(i>=n)return false;memset(out+o,src[i++],len);}
    else{if(len>n-i)return false;memcpy(out+o,src+i,len);i+=len;}o+=len;
  }return o==expected;
}
constexpr uint8_t FRAME_HEAD=12;
struct Chunk {uint32_t frame; uint16_t w,h; uint8_t fmt,row,rows,codec;};
inline bool readChunk(const uint8_t*p,size_t n,Chunk&c){
  if(n<FRAME_HEAD)return false;c={u32(p),u16(p+4),u16(p+6),p[8],p[9],p[10],p[11]};
  return c.frame && geometry(c.w,c.h,c.fmt)&&c.rows&&c.row<c.h&&unsigned(c.row)+c.rows<=c.h&&c.codec<=1&&size_t(c.w)*c.rows*c.fmt<=PAYLOAD-FRAME_HEAD;
}
inline void writeChunk(uint8_t*p,const Chunk&c){put32(p,c.frame);put16(p+4,c.w);put16(p+6,c.h);p[8]=c.fmt;p[9]=c.row;p[10]=c.rows;p[11]=c.codec;}
}
