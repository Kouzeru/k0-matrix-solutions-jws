#pragma once
#include "matrix_link.h"
#include <time.h>
namespace ml {
inline bool wallState(State&s,time_t t,int ms,uint8_t quality,uint8_t bright){
  struct tm v={};localtime_r(&t,&v);
  s.y=v.tm_year+1900;s.m=v.tm_mon+1;s.d=v.tm_mday;
  s.seconds=v.tm_hour*3600+v.tm_min*60+v.tm_sec;s.ms=ms>=0&&ms<1000?ms:0;s.brightness=bright;
  s.quality=validDate(s.y,s.m,s.d)?quality:0;
  return validDate(s.y,s.m,s.d);
}
inline time_t wallTime(const State&s){
  struct tm t={};t.tm_year=s.y-1900;t.tm_mon=s.m-1;t.tm_mday=s.d;
  t.tm_hour=s.seconds/3600;t.tm_min=(s.seconds/60)%60;t.tm_sec=s.seconds%60;t.tm_isdst=-1;
  return mktime(&t);
}
inline bool needsClock(const State&s,time_t local,uint8_t localQuality,uint8_t remoteRole){
  if(!preferClock(s.quality,localQuality,remoteRole))return false;
  time_t proposed=wallTime(s);if(proposed<=0)return false;
  int64_t d=int64_t(proposed)-int64_t(local);
  return localQuality==0 ? (d>=1||d<=-1) : (d>=2||d<=-2);
}
// One bounded command mailbox. Network send and display operations execute only in the loop.
struct Ui {
  volatile uint32_t queued=0;
  enum Target:uint8_t{TARGET_LOCAL=1,TARGET_REMOTE=2};
  bool queue(uint8_t target,uint8_t action,uint8_t value){
    if(queued||(target!=TARGET_LOCAL&&target!=TARGET_REMOTE)||action<BRIGHTNESS||action>MIRROR||
      (action==MIRROR&&value>1)||(action==BUTTON&&(value<1||value>3)))return false;
    queued=(uint32_t(target)<<16)|(uint32_t(action)<<8)|value;return true;
  }
  void apply(Link&link,void(*control)(uint8_t,uint8_t)){
    uint32_t p=queued;if(!p)return;queued=0;
    uint8_t target=p>>16,action=p>>8,value=p;
    if(target==TARGET_REMOTE){link.sendControl(action,value);return;}
    if(action==MIRROR)link.setMirror(value);else control(action,value);
  }
  static bool parseByte(const String&s,uint8_t&v){
    if(s.length()==0||s.length()>3)return false;unsigned x=0;
    for(unsigned i=0;i<s.length();i++){char c=s[i];if(c<'0'||c>'9')return false;x=x*10+c-'0';}
    if(x>255)return false;v=x;return true;
  }
};
static const char UI_HTML[] PROGMEM=R"MLUI(
<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1"><title>K0 Matrix Link</title>
<style>body{font:16px system-ui;background:#152025;color:#eee;margin:24px}button,input{font:inherit;padding:8px;margin:4px}section{padding:12px;background:#26363c;border-radius:12px;margin:8px 0}small{color:#bad}</style>
<h1>K0 Matrix Link</h1><p id="s">Checking...</p>
<section><h2>Mirror</h2><button onclick="act(1,3,1)">Show peer here</button><button onclick="act(1,3,0)">Stop mirroring here</button><br><button onclick="act(2,3,1)">Show this on peer</button><button onclick="act(2,3,0)">Stop mirroring peer</button></section>
<section><h2>Peer controls</h2><button onclick="act(2,2,3)">Up / brighter</button><button onclick="act(2,2,1)">OK / mode</button><button onclick="act(2,2,2)">Down / dimmer</button><br><label>Brightness <input id="b" type="range" min="1" max="255" value="128"></label><button onclick="act(2,1,b.value)">Apply</button></section>
<small>Pair once via the shared build key. Keep both displays on a trusted LAN. Mirror one direction at a time.</small>
<script>async function status(){try{let r=await fetch('/matrix-link/status',{cache:'no-store'});s.textContent=await r.text()}catch(e){s.textContent='Disconnected'}}async function act(t,a,v){let r=await fetch('/matrix-link/control?t='+t+'&a='+a+'&v='+v,{method:'POST',headers:{'X-Matrix-Link':'1'}});if(!r.ok)alert(await r.text());status()}status();setInterval(status,1500);</script>
)MLUI";
inline String status(Link&link){
  if(!hasKey())return link.discovered()?"Peer discovered; configure shared key to pair.":"Discovery active; shared key not configured.";
  if(!link.connected())return "Searching for paired peer...";
  String s=link.wantsMirror()?(link.mirrored()?"Connected; mirroring":"Connected; waiting for frame"):"Connected; local display";
  if(link.commandStatus()==1)s+="; command pending";
  else if(link.commandStatus()==2)s+="; command acknowledged";
  else if(link.commandStatus()==3)s+="; command delivery unconfirmed";
  return s;
}
}
