#include "matrix_link_ui.h"
#include <cassert>
#include <random>
#include <cstdio>
FakeWiFi WiFi;uint32_t simTime=10000;int endpoint=0;
std::deque<Datagram> wire[2];std::vector<Datagram> history;
bool linkUp=true,dropNextFrameChunk=false,dropNextControl=false,dropNextAck=false;
std::mt19937 gen(92);
uint32_t esp_random(){return gen();}
int states[2]={},controls[2]={},frames[2]={};uint8_t lastAction=0,lastValue=0;
uint8_t jwsPicture[2048],hubPicture[16384],jwsOutput[2048],hubOutput[16384];
using namespace ml;
void state(State&s){s={2026,12,29,48000,0,2,128,0,uint8_t(endpoint==0),{1,2,3,4,5,6,7,8}};}
void onState(const State&s,uint8_t r){assert(s.y==2026);assert(r!=uint8_t(endpoint+1));states[endpoint]++;if(endpoint==1)assert(s.hasSchedule&&s.prayers[7]==8);}
void control(uint8_t a,uint8_t v){controls[endpoint]++;lastAction=a;lastValue=v;}
void snapshot(uint8_t*p){if(endpoint==0)memcpy(p,jwsPicture,sizeof jwsPicture);else memcpy(p,hubPicture,sizeof hubPicture);}
void present(const uint8_t*p){frames[endpoint]++;if(endpoint==0)memcpy(jwsOutput,p,sizeof jwsOutput);else memcpy(hubOutput,p,sizeof hubOutput);}
void run(Link&a,Link&b,unsigned duration){
 for(unsigned n=0;n<duration;n+=10){simTime+=10;endpoint=0;a.poll();a.afterDraw();endpoint=1;b.poll();b.afterDraw();}
}
void checkHub(){for(unsigned y=0;y<64;y++)for(unsigned x=0;x<128;x++){
 unsigned sx,sy;uint16_t color=mapPixel(x,y,128,64,128,16,sx,sy)?gray565(jwsPicture[sy*128+sx]):0;
 assert(u16(hubOutput+2*(y*128+x))==color);
}}
void checkJws(){for(unsigned y=0;y<16;y++)for(unsigned x=0;x<128;x++){
 unsigned sx,sy;uint8_t color=mapPixel(x,y,128,16,128,64,sx,sy)?gray(u16(hubPicture+2*(sy*128+sx))):0;
 assert(jwsOutput[y*128+x]==color);
}}
int main(){
 for(size_t i=0;i<sizeof jwsPicture;i++)jwsPicture[i]=(i*17)%256;
 for(size_t i=0;i<sizeof hubPicture;i+=2)put16(hubPicture+i,(i*139)%65536);
 Hooks hooks={state,onState,control,snapshot,present};Link j(JWS,128,16,GRAY8,hooks),h(HUB,128,64,RGB565,hooks);
 endpoint=0;j.begin();endpoint=1;h.begin();run(j,h,7000);
#ifdef NO_KEY_TEST
 assert(j.discovered()&&h.discovered()&&!j.connected()&&!h.connected());
 assert(!j.sendControl(BRIGHTNESS,77));assert(!states[0]&&!states[1]&&!frames[0]&&!frames[1]);puts("unpaired discovery only passed");return 0;
#endif
 assert(j.connected()&&h.connected()&&states[0]>0&&states[1]>0);
 endpoint=0;assert(j.sendControl(BRIGHTNESS,77));Datagram old=history.back();run(j,h,100);assert(controls[1]==1&&lastAction==BRIGHTNESS&&lastValue==77);
 wire[1].push_back(old);run(j,h,100);assert(controls[1]==1); // replay
 auto forged=old;forged.bytes[HEADER+1]=88;wire[1].push_back(forged);run(j,h,100);assert(controls[1]==1);
 endpoint=1;dropNextControl=true;dropNextAck=true;assert(h.sendControl(BUTTON,3));run(j,h,800);assert(controls[0]==1&&lastAction==BUTTON&&h.commandStatus()==2);
 endpoint=1;h.setMirror(true);run(j,h,2600);assert(h.mirrored()&&frames[1]>0);checkHub();
 endpoint=1;h.setMirror(false);endpoint=0;j.setMirror(true);dropNextFrameChunk=true;run(j,h,2600);assert(j.mirrored()&&frames[0]>0);checkJws();
 // Request both directions: JWS remains source, HUB receiver, never mirror a mirror.
 endpoint=1;h.setMirror(true);run(j,h,2600);assert(!j.mirrored()&&h.mirrored());checkHub();
 // Drop all traffic: local rendering resumes; state/control sessions expire.
 linkUp=false;run(j,h,8500);assert(!j.connected()&&!h.connected()&&!j.mirrored()&&!h.mirrored());
 linkUp=true;run(j,h,7000);assert(j.connected()&&h.connected());assert(h.mirrored());checkHub();
 wire[1].push_back(old);run(j,h,100);assert(controls[1]==1);
 // Reboot one node; old packets cannot be re-used against a fresh boot challenge.
 // New session created after the old node has timed out.
 endpoint=0;j.setMirror(false);endpoint=1;h.setMirror(false);run(j,h,1500);
 Link reboot(JWS,128,16,GRAY8,hooks);endpoint=0;reboot.begin();run(reboot,h,9000);assert(reboot.connected()&&h.connected());
 wire[1].push_back(old);run(reboot,h,100);assert(controls[1]==1);
 endpoint=0;assert(reboot.sendControl(BRIGHTNESS,44));run(reboot,h,100);assert(controls[1]==2&&lastValue==44);
 printf("authenticated discovery, state exchange, acknowledged retried controls, replay/tamper rejection, bidirectional frames, contention, loss, reconnect and reboot passed (%d/%d complete frames)\n",frames[0],frames[1]);
}
