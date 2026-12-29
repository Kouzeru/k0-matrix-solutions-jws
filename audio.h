#include <Arduino.h>
#if defined(ARDUINO_ARCH_RP2040)
void setup() {}
void loop() {}
#else

#ifdef ESP32
  #include <WiFi.h>
  #include "SPIFFS.h"
#else
  #include <ESP8266WiFi.h>
#endif
#include "AudioGeneratorAAC.h"
#include "AudioOutputI2SNoDAC.h"

// To run, set your ESP8266 build to 160MHz, and include a SPIFFS of 512KB or greater.
// Use the "Tools->ESP8266/ESP32 Sketch Data Upload" menu to write the MP3 to SPIFFS
// Then upload the sketch normally.  

// pno_cs from https://ccrma.stanford.edu/~jos/pasp/Sound_Examples.html

AudioGeneratorAAC *aac;

#define loadFromSPIFFS
#ifdef loadFromSPIFFS
  #include "AudioFileSourceSPIFFS.h"
  #define SONGNAME ("/audio.aac")
  AudioFileSourceSPIFFS *file;
#else
  #include "AudioFileSourcePROGMEM.h"
  #include "sampleaac.h"
  #define SONGNAME (sampleaac)
  AudioFileSourcePROGMEM *file;
#endif

AudioOutputI2SNoDAC *out;

void setupaudio()
{
  //WiFi.mode(WIFI_OFF); 
  Serial.begin(115200);
  delay(1000);
  SPIFFS.begin();

  audioLogger = &Serial;
  #ifdef loadFromSPIFFS
    file = new AudioFileSourceSPIFFS(SONGNAME);
  #else
    file = new AudioFileSourcePROGMEM(SONGNAME, sizeof(SONGNAME));
  #endif
  out = new AudioOutputI2SNoDAC();
  aac = new AudioGeneratorAAC();
  aac->begin(file, out);
}

void loopaudio()
{
  if (aac->isRunning()) {
    if (!aac->loop()){
      aac->stop();
      aac->~AudioGeneratorAAC();
    }
  } else {
    //Serial.printf("AAC done\n");
    //delay(1000);
  }
}
#endif