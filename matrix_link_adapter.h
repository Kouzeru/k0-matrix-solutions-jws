#pragma once
#include "matrix_link_ui.h"

static uint8_t matrixClockQuality(){return rtc.time_ntp_synced?2:rtc.time_rtc_synced?1:0;}
static void matrixState(ml::State&s){
  bool valid=ml::wallState(s,webEpoch,now_millis,matrixClockQuality(),display.getBrightness8());
  if(valid && (s.quality||rtc.peerClock)){
    s.hasSchedule=1;
    for(int i=0;i<8;i++){
      int t=get_salah_time(timeinfo.tm_mon,timeinfo.tm_mday-1,i);
      if(t<0||t>=86400||(i&&t<int(s.prayers[i-1]))) {s.hasSchedule=0;break;}
      s.prayers[i]=t;
    }
  }
}
static void matrixOnState(const ml::State&s,uint8_t role){
  if(!webUpdateEpoch && ml::needsClock(s,webEpoch,matrixClockQuality(),role))
    rtc.setPeerWallTime(ml::wallTime(s),s.ms);
}
static void matrixControl(uint8_t a,uint8_t v){
  if(a==ml::BRIGHTNESS)display.setBrightness8(v);
  else if(a==ml::BUTTON)webButton=v;
}
// The actual HUB15 canvas is 8-bit. This adapter is for the current 128x16 default.
static void matrixSnapshot(uint8_t*p){memcpy(p,display.getBuffer(),128*16);}
static void matrixPresent(const uint8_t*p){
  if(!isWebStreaming()&&!isOTAUploading())memcpy(display.getBuffer(),p,128*16);
}
static ml::Link matrixLink(ml::JWS,128,16,ml::GRAY8,{matrixState,matrixOnState,matrixControl,matrixSnapshot,matrixPresent});
static ml::Ui matrixUi;
static bool matrixAuth(AsyncWebServerRequest*r){
  if(!ml::hasKey()){r->send(503,"text/plain","Configure Matrix Link key in matrix_link_config.h");return false;}
  if(!r->authenticate("matrix",MATRIX_LINK_KEY)){r->requestAuthentication();return false;}
  return true;
}
static void matrixRoutes(){
  server.on("/matrix-link",HTTP_GET,[](AsyncWebServerRequest*r){if(!ml::hasKey()||matrixAuth(r))r->send_P(200,"text/html",ml::UI_HTML);});
  server.on("/matrix-link/status",HTTP_GET,[](AsyncWebServerRequest*r){if(!ml::hasKey()||matrixAuth(r))r->send(200,"text/plain",ml::status(matrixLink));});
  server.on("/matrix-link/control",HTTP_POST,[](AsyncWebServerRequest*r){
    if(!matrixAuth(r))return;
    if(!r->hasHeader("X-Matrix-Link")||r->getHeader("X-Matrix-Link")->value()!="1"){r->send(403);return;}
    uint8_t t,a,v;
    if(!r->hasParam("t")||!r->hasParam("a")||!r->hasParam("v")||
      !ml::Ui::parseByte(r->getParam("t")->value(),t)||!ml::Ui::parseByte(r->getParam("a")->value(),a)||!ml::Ui::parseByte(r->getParam("v")->value(),v)){
      r->send(400,"text/plain","Bad command");return;}
    if(t==ml::Ui::TARGET_REMOTE&&(!matrixLink.connected()||matrixLink.commandStatus()==1)){r->send(409,"text/plain","Peer offline or command pending");return;}
    if(!matrixUi.queue(t,a,v)){r->send(409,"text/plain","Busy or invalid command");return;}
    r->send(202,"text/plain","Queued");
  });
}
