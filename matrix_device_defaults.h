#pragma once
// Local-only network settings. Existing saved STA credentials may be reused;
// never publish a real Wi-Fi, AP or OTA password.
#if defined(ESP8266)
#include <ESP8266WiFi.h>
#elif defined(ESP32)
#include <WiFi.h>
#endif
#if __has_include("matrix_link_config.h")
#include "matrix_link_config.h"
#endif
#ifndef MATRIX_DEVICE_STA_SSID
#define MATRIX_DEVICE_STA_SSID ""
#endif
#ifndef MATRIX_DEVICE_STA_PASSWORD
#define MATRIX_DEVICE_STA_PASSWORD ""
#endif
#ifndef MATRIX_DEVICE_AP_PASSWORD
#define MATRIX_DEVICE_AP_PASSWORD ""
#endif
#ifndef MATRIX_DEVICE_OTA_PASSWORD
#define MATRIX_DEVICE_OTA_PASSWORD ""
#endif
inline bool matrixDeviceHasAP(){return sizeof(MATRIX_DEVICE_AP_PASSWORD)>=9 && sizeof(MATRIX_DEVICE_AP_PASSWORD)<=64;}
inline bool matrixDeviceHasOTA(){return sizeof(MATRIX_DEVICE_OTA_PASSWORD)>=13;}
inline void matrixDeviceConnectSta(){
  WiFi.persistent(false);
  if(sizeof(MATRIX_DEVICE_STA_SSID)>1)WiFi.begin(MATRIX_DEVICE_STA_SSID,MATRIX_DEVICE_STA_PASSWORD);
  else WiFi.begin();
}
