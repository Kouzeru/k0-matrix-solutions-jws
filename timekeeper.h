// THIS IS THE LIB HANDLE TIME KEEPING

#define RTC_I2C

bool use_rtc = true;
uint8_t beeping = -1;
bool triggeralarm = false;
int32_t triggeralarmtime;

#ifdef RTC_I2C
  #include <Wire.h>
  #include <RtcDS1307.h>
  RtcDS1307<TwoWire> Rtc(Wire);
  void setBeep(bool beep, const char *debug = ""){
    //Serial.print("beep, ");
    //Serial.print(debug);
    //Serial.print(": ");
    //Serial.println(beep);
    if(beep!=beeping){
      MySPIHub15::alarm(beep);
      if(beep){
        if(use_rtc)
          Rtc.SetSquareWavePin(DS1307SquareWaveOut_4kHz); 
      }else{
        if(use_rtc)
          Rtc.SetSquareWavePin(DS1307SquareWaveOut_High); 
      }
      digitalWrite(D0,beep);
      beeping = beep;
    }
  };
#else
  #include <RtcDS1302.h>
  ThreeWire myWire(SDA,SCL,D0); // IO, SCLK, CE
  RtcDS1302<ThreeWire> Rtc(myWire);
  void setBeep(bool beep, const char *debug = ""){
    pinMode(3,OUTPUT);
    digitalWrite(3,beep);
  };
#endif

void setBeepFor(int number){
  triggeralarmtime = millis()+number;
  triggeralarm = true;
  setBeep(true);
}

struct tm timeinfo;
static time_t lastTime = 0;
static time_t lastTimePlus = 0;
static int32_t lastTimeMillis = 0;
static int32_t now_millis = 0;
static volatile int32_t now_time;

#define countof(a) (sizeof(a) / sizeof(a[0]))

void printDateTime(time_t raw_time){
  struct tm time_info = *localtime(&raw_time);
  char datestring[26];

  snprintf_P(datestring, 
          countof(datestring),
          PSTR("%02u/%02u/%04u %02u:%02u:%02u"),
          time_info.tm_mon+1,
          time_info.tm_mday,
          time_info.tm_year,
          time_info.tm_hour,
          time_info.tm_min,
          time_info.tm_sec 
          );
  Serial.print(datestring);
}

void set_rtc_time(time_t raw_time){
  RtcDateTime epoch;
  epoch.InitWithUnix64Time(raw_time);
  Rtc.SetDateTime(epoch);
}

int scanforrtc() {
  Serial.print("This program is compiled since: ");
  RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
  printDateTime(compiled.Unix64Time());
  Serial.println();

  #ifdef RTC_I2C
    int error;
    int address = 0x68;
    int mmm = millis();
    Wire.begin();

    Serial.println("Detecting for RTC...");
    // do this for only 2 secs
    while (millis()-mmm < 2000) { 
      Wire.beginTransmission(address);
      error = Wire.endTransmission();
      if (error == 0) {
        Serial.println("RTC is found!");
        Rtc.Begin();
        if (!Rtc.IsDateTimeValid())  {
          Serial.println("RTC lost confidence in the DateTime!");
          // Common Causes:
          //    1) first time you ran and the device wasn't running yet
          //    2) the battery on the device is low or even missing
          Rtc.SetDateTime(compiled);
        }
        if (!Rtc.GetIsRunning()) {
            Serial.println("RTC was not actively running, starting now");
            Rtc.SetIsRunning(true);
        }
        return Rtc.IsDateTimeValid();
      }
      else if (error == 4) {
        Serial.println("Fail to detect RTC!");
        delay(100);
      }
      interruptDisplayRowFirst();
      delay(1);
    }
  #else
    Rtc.Begin();
    Serial.println();

    if (!Rtc.IsDateTimeValid())  {
      Serial.println("RTC lost confidence in the DateTime!");
      // Common Causes:
      //    1) first time you ran and the device wasn't running yet
      //    2) the battery on the device is low or even missing
      Rtc.SetDateTime(compiled);
    }

    if (Rtc.GetIsWriteProtected())
    {
        Serial.println("RTC was write protected, enabling writing now");
        Rtc.SetIsWriteProtected(false);
    }

    if (!Rtc.GetIsRunning()) {
        Serial.println("RTC was not actively running, starting now");
        Rtc.SetIsRunning(true);
    }
    if(Rtc.IsDateTimeValid()){
      return true;
    }
  #endif
  return false;
}

//#include "ESP8266WiFiType.h"
#ifdef ESP8266
  #include <ESP8266WiFi.h>
#endif
#ifdef ESP32
  #include <WiFi.h>
#endif

const char* ssid       = "SABAR";
const char* password   = "S484R1977";
#define TIMEZONE_GMT (+8)
  
const char* ntpServer = "id.pool.ntp.org";
const long  gmtOffset_sec = 3600*TIMEZONE_GMT;
const int   daylightOffset_sec = 3600*0;

#include <NTPClient.h>
#include <WiFiUdp.h>
#include <time.h>

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, ntpServer, gmtOffset_sec);
char buff[22];

time_t getEpochNTP(){
  timeClient.begin();
  timeClient.update();
  return timeClient.getEpochTime();
  /*
  if(timeClient.updateWithTimeout(1000))
    return timeClient.getEpochTime();
  else
    return 0;
  */
}

time_t syncNTP(void (*func)())
{
  //connect to WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.printf("Connecting to %s ", ssid);
  
  uint32_t lastmill = millis();
  uint32_t lastmill2 = lastmill;
  while (WiFi.status() != WL_CONNECTED && millis()-lastmill < 8000) {
    func();
    if(millis()-lastmill2>500){
      Serial.print(".");
      lastmill2 += 500;
    }
    delay(1);
  }
  Serial.println(" CONNECTED");

  time_t epochTime = getEpochNTP();

  struct tm * timeinfo;
  timeinfo = localtime(&epochTime);

  strftime(buff, sizeof(buff), "%A, %B %d %Y %H:%M:%S", timeinfo);
  Serial.println(buff);

  //disconnect WiFi as it's no longer needed
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  return epochTime;
}

