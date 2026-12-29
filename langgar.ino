#include <Arduino.h>
#include "matrix_device_defaults.h"
#include <pgmspace.h>

#pragma GCC optimize ("O2")
//#include "pics.h"
//#define AUDIO

#define AUD D0
//#define MINI_MODE

// DISPLAY TYPE: choose only one
//#define MYMAX
#define HUB15
//#define HUB75

#include <I2S.h>
// USE AUDIO
#ifdef AUDIO
  #include "audio.h"
#else
  void setupaudio(){};
  void loopaudio(){};
#endif

#ifdef HUB75
  #include "myspihub75.h"
  MySPIHub75 display(CANVAS_WIDTH,CANVAS_HEIGHT);
#endif
#ifdef HUB15
  #include "myspihub15.h"
  MySPIHub15 display = MySPIHub15(CANVAS_WIDTH,CANVAS_HEIGHT);
#endif
#ifdef MYMAX
  #include "mymax7219.h"
  MyMax7219 display = MyMax7219(CANVAS_WIDTH,CANVAS_HEIGHT);
#endif

#ifdef MINI_MODE
  #undef MINI_MODE
  #define MINI_MODE true
#else
  #define MINI_MODE false
#endif

#include "button.h"
Button button;
int buttonPress;

#define BUTTON_UP 3
#define BUTTON_DW 2
#define BUTTON_OK 1

bool debug_show_fps = false;
bool debug_mini_mode = MINI_MODE;
bool debug_color_mode = true;
bool debug_dual_buffer = false;
bool debug_ota_enable = true;
bool debug_ntp_sync = true;
bool debug_display_stream = true;
bool debug_wifi_sta_connect = true;

#include "sint.h"
#include "fonts.h"
#include "pixel.h"
#include "particles.h"

/////////////////////////////////////////////////
// RTC STUFFS
/////////////////////////////////////////////////
#include "jadwal_shalat.h"
#include "hijri.h"

////////////////////////////////////////////////////
// MATRIX SETTINGS
//
#include "settings.h"
struct MatrixSettings matrixSettings;

void loadDebugConfig(const struct DebugSettings* ds) {
  uint8_t f = ds->flags;
  debug_dual_buffer      = (f >> 0) & 1;
  debug_mini_mode        = (f >> 1) & 1;
  debug_show_fps         = (f >> 2) & 1;
  debug_color_mode       = (f >> 3) & 1;
  debug_ota_enable       = (f >> 4) & 1;
  debug_display_stream   = (f >> 5) & 1;
  debug_ntp_sync         = (f >> 6) & 1;
  debug_wifi_sta_connect = (f >> 7) & 1;
}

void saveDebugConfig(struct DebugSettings* ds) {
  uint8_t f = 0;
  f |= (debug_dual_buffer      ? 1 : 0) << 0;
  f |= (debug_mini_mode        ? 1 : 0) << 1;
  f |= (debug_show_fps         ? 1 : 0) << 2;
  f |= (debug_color_mode       ? 1 : 0) << 3;
  f |= (debug_ota_enable       ? 1 : 0) << 4;
  f |= (debug_display_stream   ? 1 : 0) << 5;
  f |= (debug_ntp_sync         ? 1 : 0) << 6;
  f |= (debug_wifi_sta_connect ? 1 : 0) << 7;
  ds->flags = f;
}

#include "timekeeper2.h"

Timekeeper rtc(4, 5);

/*
int lastnewTime;
void update_time(bool realtime=false){
  int newTime;

  webUseRTC = use_rtc;
  if (webUpdateEpoch){
    if (use_rtc){
      RtcDateTime now = Rtc.GetDateTime();
      newTime = now.Unix64Time();
    }else{
      newTime = (lastTime+(millis()-lastMillis)/1000);
    }

    webUpdateEpoch = false;
    //matrixSettings.timeAdjust_add(newTime, webEpoch);
    //matrixSettings.timeAdjust_save();
    //matrixSettings.commit();
    lastTime = webEpoch;
    if(use_rtc) set_rtc_time(lastTime);
  }

  realtime_update |= realtime;
  if (use_rtc & realtime_update){
    RtcDateTime now = Rtc.GetDateTime();
    newTime = now.Unix64Time();
    if(lastnewTime != newTime){
      lastTime = newTime;
      lastMillis = millis();
      realtime_update = false;
    }
    
  }else{
    newTime = (lastTime+(millis()-lastMillis)/1000);
  }
  lastnewTime = newTime;
  //newTime = matrixSettings.timeAdjust_adjust(newTime);
  if(lastTimePlus != newTime){
    lastTimeMillis = millis();
    lastTimePlus = newTime;
  }
  webEpoch = lastTimePlus;
  timeinfo = *localtime(&lastTimePlus);
  hijrinfo = convertToHijri(lastTimePlus);
  now_time = timeinfo.tm_hour*60*60+timeinfo.tm_min*60+timeinfo.tm_sec;
  now_millis = millis()-lastTimeMillis;
  if (now_millis > 999) now_millis = 999;
}
*/
struct tm timeinfo;
static hijri_date hijrinfo;
static hijri_date hijrinfo_next;

int32_t now_time;
int32_t now_millis;
int32_t lastMillis = 0;
int32_t lastMillis1 = 0;
int32_t lastMillis2 = 0;
int32_t lastMicros1 = 0;
char buff[32];

size_t freeHeapStart;
size_t freeHeapMin;

int beeping = -1;
void setBeep(bool beep, const char *debug = ""){
  if(beep!=beeping){
    //digitalWrite(D6,beep); // miso pin
    //digitalWrite(D0,beep);
    digitalWrite(RX,beep);
    beeping = beep;
    rtc.setBeep(beep);
  }
};

int32_t triggeralarmtime;
bool triggeralarm = false;
void setBeepFor(int number){
  triggeralarmtime = millis()+number;
  triggeralarm = true;
  setBeep(true);
}

int webEpoch;
bool webUpdateEpoch=false;
void update_time(bool realtime=false){
  rtc.enable_ntp_sync    = debug_ntp_sync;
  rtc.keep_sta_connected = debug_wifi_sta_connect;
  
  if(webUpdateEpoch){
    rtc.setUnixTime(webEpoch);
    webUpdateEpoch = false;
  }
  time_t now = rtc.getUnixTime();
  timeinfo = *localtime(&now);
  hijrinfo = convertToHijri(now);
  hijrinfo_next = convertToHijri(now+60*60*24);
  now_time = timeinfo.tm_hour*60*60+timeinfo.tm_min*60+timeinfo.tm_sec;
  now_millis = rtc.getMillis();
  if (now_millis > 999) now_millis = 999;
  webEpoch = now;
}

void update_bright_schedule() {
  static int32_t lastCheckedMinute = -1;
  if (!brightSchedules.enabled) return;
  if (!rtc.time_ntp_synced && !rtc.time_rtc_synced && !rtc.peerClock) return;

  int32_t curMinute = webEpoch / 60;
  if (curMinute == lastCheckedMinute) return;
  lastCheckedMinute = curMinute;

  for (int i = 0; i < 4; i++) {
    const BrightSchedule& s = brightSchedules.slot[i];
    if (s.active && timeinfo.tm_hour == s.hour && timeinfo.tm_min == s.minute) {
      brightnessled = s.brightness;
    }
  }
}

void loadDisplayConfig(struct LedSettings* ls){
  brightnessled  = ls->led_bright  ;
  brightnessval  = ls->led_value   ;
  planedimA      = ls->led_dim_a   ;
  planedimB      = ls->led_dim_b   ;
  bitextend      = ls->bcm_level   ;
  bitlimit       = ls->bit_depth-1 ;
  delayval       = ls->period*64   ;
  vsync          = ls->vsync       ;
}

void saveDisplayConfig(struct LedSettings* ls){
  ls->led_bright = brightnessled   ;
  ls->led_value  = brightnessval   ;
  ls->led_dim_a  = planedimA       ;
  ls->led_dim_b  = planedimB       ;
  ls->bcm_level  = bitextend       ;
  ls->bit_depth  = bitlimit+1      ;
  ls->period     = delayval/64     ;
  ls->vsync      = vsync           ;
}

#include "interfaces.h"
#include "server.h"
#ifdef HUB15
#include "matrix_link_adapter.h"
#endif

void display_transition(){
  uint32_t tt = (millis()-lastMillis);
  UI_mini.drawUI(tt,0,0,debug_mini_mode);
}

void print_error_info() {
  struct rst_info *rtc_info = system_get_rst_info();

  if (rtc_info->reason == REASON_WDT_RST ||
      rtc_info->reason == REASON_EXCEPTION_RST ||
      rtc_info->reason == REASON_SOFT_WDT_RST) {

    Serial.println();
    Serial.print(F("Device was reset due to: "));
    Serial.println(ESP.getResetReason());
    delay(1);

    if (rtc_info->reason == REASON_EXCEPTION_RST) {
      Serial.print(F("Fatal exception cause: "));
      switch (rtc_info->exccause) {
        case 0: Serial.println(F("Power reboot")); break;
        case 1: Serial.println(F("Hardware WDT reset")); break;
        case 2: Serial.println(F("Fatal exception")); break;
        case 3: Serial.println(F("Software watchdog reset")); break;
        case 4: Serial.println(F("Software reset")); break;
        case 5: Serial.println(F("Deep-sleep")); break;
        case 6: Serial.println(F("Hardware reset")); break;
        default:
          Serial.print(F("Unknown (code "));
          Serial.print(rtc_info->exccause);
          Serial.println(F(")"));
          break;
      }
    }

    Serial.print(F("epc1=0x")); Serial.print(rtc_info->epc1, HEX);
    Serial.print(F(", epc2=0x")); Serial.print(rtc_info->epc2, HEX);
    Serial.print(F(", epc3=0x")); Serial.print(rtc_info->epc3, HEX);
    Serial.print(F(", excvaddr=0x")); Serial.print(rtc_info->excvaddr, HEX);
    Serial.print(F(", depc=0x")); Serial.println(rtc_info->depc, HEX);

  } else {
    Serial.println();
    Serial.println(F("Device is booted from power off"));
    delay(1);
  }
}


void print_system_info(){
  Serial.print(F("Device ID: ")); Serial.println(ESP.getChipId()); delay(1);
  Serial.print(F("Core version: ")); Serial.println(ESP.getCoreVersion()); delay(1);
  Serial.print(F("SDK version: ")); Serial.println(ESP.getSdkVersion()); delay(1);
  Serial.print(F("CPU Freq: ")); Serial.print(ESP.getCpuFreqMHz()); Serial.println(F(" MHz")); delay(1);
  Serial.print(F("Sketch Size: ")); Serial.print(ESP.getSketchSize()); Serial.println(F(" bytes")); delay(1);
  Serial.print(F("Sketch Free Space: ")); Serial.print(ESP.getFreeSketchSpace()); Serial.println(F(" bytes")); delay(1);
  Serial.print(F("Sketch MD5: ")); Serial.println(ESP.getSketchMD5()); delay(1);
  Serial.print(F("Flash Chip ID: ")); Serial.println(ESP.getFlashChipId()); delay(1);
  Serial.print(F("Flash Chip Size: ")); Serial.println(ESP.getFlashChipSize()); delay(1);
  Serial.print(F("Flash Chip Real Size: ")); Serial.println(ESP.getFlashChipRealSize()); delay(1);
  Serial.print(F("Flash Chip Speed: ")); Serial.print(ESP.getFlashChipSpeed()); Serial.println(F(" Hz")); delay(1);
  Serial.print(F("Flash CRC: ")); Serial.println(ESP.checkFlashCRC() ? F("Intact") : F("Corrupted")); delay(1);
  Serial.print(F("Heap Free before initializations: ")); Serial.println(ESP.getFreeHeap()); delay(1);
}

#include <DNSServer.h>
const byte DNS_PORT = 53;
DNSServer dnsServer;

char myAPSSID[20];

void setup() {
  freeHeapStart = ESP.getFreeHeap();
  freeHeapMin = freeHeapStart;
  //Serial.begin(115200);
  print_error_info();
  print_system_info();
  pinMode(RX,OUTPUT);
  digitalWrite(RX,LOW);

  display.initdisplay();
  display.setRotation(0);
  Serial.println(F("Display Initialized"));
  
  matrixSettings = MatrixSettings();
  loadDisplayConfig(matrixSettings.ls);
  if (matrixSettings.debugSettings_load()) {
    loadDebugConfig(matrixSettings.ds);
  }
  
  if(debug_mini_mode){
    display.fillScreen(display.color888(0,0,0));
    char textA[] = "Mohon";
    char textB[]  = "tunggu";
    font_load(&font_kouzuNx5);
    font_text(textA,0+16-font_width(textA)/2,1);
    font_text(textB,0+16-font_width(textB)/2,9);
  }else{
    canvas_pic2b(pic2b_intro);
  }
  display.display(true);
  Serial.println(F("Display Printed"));
  
  //WiFi.persistent(false);
  
  rtc.begin(debug_ntp_sync,debug_wifi_sta_connect);
  setBeep(false, "setup");
  #ifdef HUB15
  matrixRoutes();
  #endif
  beginServer();
  // OTA DETECT
  /*
  if(OTA_connect(&interruptDisplayRowFirst)){
    now_time = getEpochNTP();
    lastMillis = millis();
    lastMillis1= lastMillis;
    lastMillis2= lastMillis;

    RtcDateTime epoch; epoch.InitWithUnix64Time(now_time);
    RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
    if(use_rtc){
      if (compiled < epoch){
        Serial.print(F("Attempting to set the RTC time to "));
        printDateTime(epoch.Unix64Time());
        Serial.println();
        if (!Rtc.GetIsRunning()){
          Serial.println(F("RTC wasnt running, running it..."));
          Rtc.SetIsRunning(true);
        }
        Rtc.SetDateTime(epoch);

        now = Rtc.GetDateTime();
        Serial.print(F("Time on the RTC: "));
        printDateTime(now.Unix64Time());
        Serial.println();
        if(Rtc.IsDateTimeValid()){
          Serial.print(F("Keeping it. "));
          Serial.println();
          use_rtc = true;
        }else{
          Serial.print(F("Something's wrong, duh! Abandoning RTC..."));
          use_rtc = false;
          pinMode(D1,OUTPUT);
          pinMode(D2,OUTPUT);
        }
      }
    }
    int inStartOTA = false;
    int inProgressOTA = false;
    int inCompleteOTA = false;
    int inProgressPercent = 99;
    ElegantOTA_config(
      [&inStartOTA](){
        inStartOTA = 1;
      }, // onStart
      [&inProgressOTA,&inProgressPercent](size_t a, size_t b){
        int newProgress = a*100/b;
        if((inProgressPercent%10)>(newProgress%10))
          inProgressOTA = 1;
        inProgressPercent = newProgress;
      }, // onProgress
      [&inCompleteOTA,&inProgressPercent](bool complete){
        inCompleteOTA = 1;
        if(complete) inProgressPercent = 100;
      }  // onEnd4
    );
    while(1){
      // WiFi download mode, while updating display
      if(inStartOTA){
        if(inProgressOTA){
          if(inCompleteOTA){
            if(inCompleteOTA==1){
              display_debugmode(3,inProgressPercent);
              inCompleteOTA++;
              lastMillis2 += millis();
            }else if (millis() - lastMillis2 > 500){
              ESP.restart();
            }
          }else if(inProgressOTA==1){
            display_debugmode(2,inProgressPercent);
            inProgressOTA++;
          }
        }else if(inStartOTA==1){
          display_debugmode(1,0);
          inStartOTA++;
        }
      }else if(-lastMillis2+millis()>=500){
        display_debugmode(0,0);
        lastMillis2 += 500;
      }
      if(-lastMillis1+millis()>0){
        interruptDisplayRowFirst();
        lastMillis1=millis();
        if ( WiFi.status() != WL_CONNECTED )
          break;
      }
      OTA_handle(nullptr);
      //loopaudio();
      esp_yield();
      //delay(1);
    }
  }
  //*/
  lastMillis = millis(); //unchanging
  lastMillis1 = lastMillis;
  lastMicros1 = micros();
  lastMillis2 = lastMillis;

  WiFi.mode(matrixDeviceHasAP() ? (debug_wifi_sta_connect ? WIFI_AP_STA : WIFI_AP) : (debug_wifi_sta_connect ? WIFI_STA : WIFI_OFF));
  if (debug_wifi_sta_connect) {
    matrixDeviceConnectSta(); // Private router credentials or last SDK-saved STA credentials
  }
  display.println(WiFi.localIP());
  display.display(true);
  display.startdisplay();
  init_particles();
  
  Serial.print(F("Heap Free after webserver init: "));
  Serial.println(ESP.getFreeHeap());
  setupaudio();
  Serial.print(F("Heap Free after audio init: "));
  Serial.println(ESP.getFreeHeap());

  sprintf(myAPSSID, "kzr_%d", ESP.getChipId());
  if(matrixDeviceHasAP()) WiFi.softAP(myAPSSID, MATRIX_DEVICE_AP_PASSWORD);

  IPAddress myIP = WiFi.softAPIP();
  Serial.print(F("AP IP address: "));
  Serial.println(myIP);


  if (MDNS.begin("kouzeru")) {
    Serial.println(F("mDNS responder started"));
  } else {
    Serial.println(F("Error setting up MDNS responder!"));
  }
  MDNS.addService("http", "tcp", 80);
  if(matrixDeviceHasAP()) dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());

  Serial.print(F("Heap Free after DNS init: "));
  Serial.println(ESP.getFreeHeap());

  // init i2s
  //i2s_begin();
  //i2s_set_rate(32000);
  // steal extra pins back
  //pinMode(2, OUTPUT);
  //pinMode(15, OUTPUT);
  //pinMode(D6,OUTPUT);
  //digitalWrite(D6,LOW);
  
  // Explicitly disable Wi-Fi sleep
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  #ifdef HUB15
  matrixLink.begin();
  #endif
}

int counter;
void loop2() {
  for(int k=0; k<8192; k++)
    digitalWrite(OEN, counter++&1);
  //TaskMonitorCode(NULL);
}

int sampleCount = 0;
void fillBuzzerFIFO() {
  // Loop strictly until the FIFO rejects a push
  while (true) {
    // 16 samples HIGH (0xFFFFFFFF), 16 samples LOW (0x00000000)
    uint32_t sample_out = (sampleCount < 16) ? 0xFFFFFFFF : 0x00000000;
    //uint8_t t = sampleCount*2;
    //uint8_t sample = (t^(-(t>>5&1)))&31;
    //uint32_t sample_out = 0xFFFFFFFF << sample;
    
    // i2s_write_sample_nb takes 0 CPU wait time. 
    // It returns true if pushed, false if the 32-word FIFO is full.
    if (!i2s_write_sample_nb(sample_out)) {
      break; 
    }
    
    // Only increment if the push was successful
    sampleCount++;
    if (sampleCount >= 32) {
      sampleCount = 0; // Reset for the next 1000Hz cycle
    }
  }
}

uint32_t lastmicros2;
float last_idle=0;
float avgfps=0;

void loop() {
  if(debug_dual_buffer!=display.getDualBuffer()){
    display.setDualBuffer(debug_dual_buffer);
    //display.initializeBuffer(enable_dual_buffer);
  }

  //if(digitalRead(D0)) fillBuzzerFIFO();
  if(triggeralarm){
    if((int32_t)(triggeralarmtime-millis()) < 0){
      setBeep(false);
      triggeralarm = false;
    }
  }

  #ifdef HUB15
  matrixLink.poll();
  matrixUi.apply(matrixLink,matrixControl);
  #endif
  update_time();
  update_salah_time();
  update_bright_schedule();
  monitor_fps();
  button.update(checkWebButton());
  buttonPress = button.getHoldPress();

  if(!isWebStreaming() && !isOTAUploading()
#ifdef HUB15
    && !matrixLink.mirrored()
#endif
  ){
    display.fillScreen(display.color888(0,0,0));
    display_transition();
    uint32_t micrdiff = micros() - displaymicroslast; // not all display has this var
    if(debug_show_fps)
    {
      int xi0,xf0;
      int xi1,xf1;
      last_idle += (micrdiff*128 / framemicrosperiod - last_idle)*0.1; // not all display has this var
      xi0 = 127-last_idle; // not all display has this var
      xf0 = ((127-last_idle)-xi0)*256; // not all display has this var
      xi1 = avgfps;
      xf1 = (avgfps-xi1)*256;

      for(int y=0; y<16; y++){
        pixel((xi0+0)&127 ,y, (255-xf0)*256                );// not all display has this var
        pixel((xi0+1)&127 ,y, (    xf0)*256                );// not all display has this var
        pixel((xi1+0)&127 ,y, (255-xf1)*1                  );
        pixel((xi1+1)&127 ,y, (    xf1)*1                  );
        pixel((frames&127),y, hueRG(16*y+15,(frames&127)*8));
      }

      //font_load(&font_kouzuNx5);
      //sprintf(buff,"%.2f fps", avgfps);
      //int l = font_width(buff);
      //display.fillRect(127-l,16-6,l,6,0);
      //font_text(buff,128-l,11,128);
    }
  }

  if(debug_ota_enable){
    OTA_handle(nullptr);
  }

  display.display(!vsync);
  //TaskMonitorCode(NULL);
  uint32_t micrdiff2 = micros() - lastmicros2;
  lastmicros2 += micrdiff2;
  avgfps += ((1000000.f/micrdiff2)-avgfps)*0.1;

  loopaudio();
  if(matrixDeviceHasAP()) dnsServer.processNextRequest();
  MDNS.update();

  if(debug_display_stream)
    pushWebDisplayUpdate((uint8_t*)display.getBuffer(), CANVAS_WIDTH*CANVAS_HEIGHT*sizeof(*display.getBuffer()));
  webReleaseDecodeTarget();
  #ifdef HUB15
  matrixLink.afterDraw();
  #endif

  //freeHeapMin = min(freeHeapMin, ESP.getFreeHeap());

  //delay(1);
}
