#include "matrix_link_wire.h"
#include <cassert>
#include <random>
#include <vector>
#include <cstdio>
using namespace ml;
int main(){
 uint8_t p[PACKET]={};Header h={STATE,JWS,1,2,3,4,STATE_BYTES},v;assert(writeHeader(p,h));assert(readHeader(p,HEADER+STATE_BYTES+TAG,v));assert(v.id==1&&v.boot==2&&v.to==3&&v.seq==4);
 for(size_t n=0;n<HEADER+STATE_BYTES+TAG;n++)assert(!readHeader(p,n,v));p[4]=2;assert(!readHeader(p,sizeof p,v));p[4]=1;
 assert(newer(1,0xffffffffu)&&!newer(1,1)&&!newer(2,4)&&expires(10,0xfffffff0,26));
 assert(validDate(2024,2,29)&&!validDate(2025,2,29)&&!validDate(2026,4,31));
 State s={2026,12,29,12345,999,2,125,1,1,{1,2,3,4,5,6,7,86399}},st;
 encodeState(p,s);assert(decodeState(p,STATE_BYTES,st)&&st.prayers[7]==86399&&st.ms==999);
 p[10]=3;assert(!decodeState(p,STATE_BYTES,st));p[10]=2;p[14]=1;assert(!decodeState(p,STATE_BYTES,st));
 assert(preferClock(2,1,HUB)&&!preferClock(1,2,JWS)&&preferClock(1,1,JWS)&&!preferClock(1,1,HUB));
 std::mt19937 rand(42);std::vector<uint8_t> src(948),dst(948),enc(1900);
 for(int k=0;k<10000;k++){size_t n=rand()%948+1;for(size_t z=0;z<n;z++)src[z]=k%3==0?rand()%4:k%3==1?rand()%256:z/128;size_t c=rleEncode(src.data(),n,enc.data(),enc.size());assert(c);assert(rleDecode(enc.data(),c,dst.data(),n));assert(memcmp(src.data(),dst.data(),n)==0);assert(!rleDecode(enc.data(),c-1,dst.data(),n));if(c>1)assert(!rleEncode(src.data(),n,enc.data(),1));}
 for(unsigned y=0;y<64;y++)for(unsigned x=0;x<128;x++){unsigned sx,sy;if(mapPixel(x,y,128,64,128,16,sx,sy)){assert(y>=24&&y<40&&sx==x&&sy==y-24);}else assert(y<24||y>=40);}
 for(unsigned y=0;y<16;y++)for(unsigned x=0;x<128;x++){unsigned sx,sy;if(mapPixel(x,y,128,16,128,64,sx,sy)){assert(x>=48&&x<80&&sx==(x-48)*4&&sy==y*4);}else assert(x<48||x>=80);}
 // Malicious malformed frame metadata, arbitrary decoder input with bounded output.
 for(int k=0;k<20000;k++){for(auto&b:enc)b=rand();size_t n=rand()%enc.size();Chunk c;readChunk(enc.data(),n,c);rleDecode(enc.data(),n,dst.data(),rand()%dst.size());}
 puts("wire, date, replay ordering, fit and 30,000 codec cases passed");
}
