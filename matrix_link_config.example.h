#pragma once
// Copy to matrix_link_config.h in BOTH sketches. Keep that file private.
// Use one randomly generated 16+ character key shared only by the two devices.
// Empty key = discovery only; never enables remote control or time/frame ingestion.
#define MATRIX_LINK_KEY ""
// Optional ESP32 fallback: existing JWS access point SSID and WPA password.
// Same-LAN discovery works without these. Never put real credentials into Git.
#define MATRIX_LINK_DIRECT_SSID ""
#define MATRIX_LINK_DIRECT_PASSWORD ""

// Optional router credentials; blank SSID reuses previously saved STA data.
#define MATRIX_DEVICE_STA_SSID ""
#define MATRIX_DEVICE_STA_PASSWORD ""
// Protected SoftAP only (8–63 characters). Blank disables SoftAP.
// Arduino/Elegant OTA require a local private password of at least 12 characters.
#define MATRIX_DEVICE_AP_PASSWORD ""
#define MATRIX_DEVICE_OTA_PASSWORD ""
