#ifndef TIMEKEEPER_H
#define TIMEKEEPER_H

#include <time.h>
#include <Wire.h>

class DS1307 {
  bool _connected = false;
  bool _isDS3231 = false; // Store the detected chip type

public:
  DS1307(uint8_t address = 0x68) : _address(address) {}

  bool isConnected() {
    Wire.beginTransmission(_address);
    return (Wire.endTransmission() == 0);
  }  

  bool begin(int sda, int scl) {
    Wire.setTimeout(200); // Set timeout to 200ms (1 second)
    Wire.begin();
    Wire.setClock(10000);  // Set to Fast Mode (400 kHz). Use 100000 for Standard Mode.

    _connected = isConnected();
    if (_connected) {
      _isDS3231 = detectDS3231(); // Automatically detect the chip
    }
    return _connected;
  }

  // Expose the detected chip type in case your main sketch needs to know
  bool isDS3231() {
    return _isDS3231;
  }

  void setTime(uint8_t second, uint8_t minute, uint8_t hour, uint8_t dayOfWeek, uint8_t day, uint8_t month, uint16_t year) {
    Wire.beginTransmission(_address);
    Wire.write(0x00); // Start at register 0x00
    Wire.write(decToBcd(second));
    Wire.write(decToBcd(minute));
    Wire.write(decToBcd(hour));
    Wire.write(decToBcd(dayOfWeek));
    Wire.write(decToBcd(day));
    Wire.write(decToBcd(month));
    Wire.write(decToBcd(year - 2000)); // Convert to 2-digit year
    Wire.endTransmission();
  }

  void getTime(uint8_t &second, uint8_t &minute, uint8_t &hour, uint8_t &dayOfWeek, uint8_t &day, uint8_t &month, uint16_t &year) {
    Wire.beginTransmission(_address);
    Wire.write(0x00); // Start at register 0x00
    Wire.endTransmission();

    Wire.requestFrom(_address, (uint8_t)7);
    second = bcdToDec(Wire.read() & 0x7F);
    minute = bcdToDec(Wire.read());
    hour = bcdToDec(Wire.read() & 0x3F);
    dayOfWeek = bcdToDec(Wire.read());
    day = bcdToDec(Wire.read());
    month = bcdToDec(Wire.read());
    year = 2000 + bcdToDec(Wire.read());
  }

  uint64_t getUnixTime() {
    uint8_t second, minute, hour, dayOfWeek, day, month;
    uint16_t year;
    getTime(second, minute, hour, dayOfWeek, day, month, year);

    struct tm t;
    t.tm_sec = second;
    t.tm_min = minute;
    t.tm_hour = hour;
    t.tm_mday = day;
    t.tm_mon = month - 1; // tm_mon is 0-based
    t.tm_year = year - 1900; // tm_year is years since 1900
    t.tm_isdst = -1; // No daylight saving time

    return mktime(&t);
  }

  void setUnixTime(uint64_t unixTime) {
    struct tm *t = localtime((time_t *)&unixTime);
    setTime(t->tm_sec, t->tm_min, t->tm_hour, t->tm_wday, t->tm_mday, t->tm_mon + 1, t->tm_year + 1900);
  }

  // Set SQW pin outupt, regardless chip type
  void setBeep(bool enable) {
    //using PNP transistor for Active Buzzer
    if(_isDS3231){
      setSqwLevelDS3231(!enable);
    }else{
      setSqwLevelDS1307(!enable);
    }
  }

  // Native DS1307 SQW control
  void setSqwLevelDS1307(bool high) {
    Wire.beginTransmission(_address);
    Wire.write(0x07);
    Wire.write(high<<7);
    Wire.endTransmission();
  }

  // New DS3231 logic for static SQW logic levels workaround
  void setSqwLevelDS3231(bool high) {
    if (high) {
      // 1. Read Control Register (0x0E)
      Wire.beginTransmission(_address);
      Wire.write(0x0E); 
      Wire.endTransmission();
      Wire.requestFrom(_address, (uint8_t)1);
      uint8_t ctrl = Wire.read();
      
      // 2. Set INTCN (Bit 2) = 1, Clear A1IE (Bit 0) = 0, Clear A2IE (Bit 1) = 0
      ctrl = (ctrl | 0x04) & ~0x03; 
      Wire.beginTransmission(_address);
      Wire.write(0x0E);
      Wire.write(ctrl);
      Wire.endTransmission();
      
      // 3. Clear alarm flags in Status Register (0x0F) to release the pin
      Wire.beginTransmission(_address);
      Wire.write(0x0F);
      Wire.endTransmission();
      Wire.requestFrom(_address, (uint8_t)1);
      uint8_t status = Wire.read();
      
      status = status & ~0x03; // Clear A1F (Bit 0) and A2F (Bit 1)
      Wire.beginTransmission(_address);
      Wire.write(0x0F);
      Wire.write(status);
      Wire.endTransmission();
      
    } else {
      // 1. Set Alarm 1 to trigger once per second
      Wire.beginTransmission(_address);
      Wire.write(0x07); // Alarm 1 registers start at 0x07
      Wire.write(0x80); // Reg 0x07: A1M1 = 1
      Wire.write(0x80); // Reg 0x08: A1M2 = 1
      Wire.write(0x80); // Reg 0x09: A1M3 = 1
      Wire.write(0x80); // Reg 0x0A: A1M4 = 1
      Wire.endTransmission();
      
      // 2. Read Control Register (0x0E)
      Wire.beginTransmission(_address);
      Wire.write(0x0E);
      Wire.endTransmission();
      Wire.requestFrom(_address, (uint8_t)1);
      uint8_t ctrl = Wire.read();
      
      // 3. Set INTCN (Bit 2) = 1 and set A1IE (Bit 0) = 1 to route alarm to SQW pin
      ctrl = ctrl | 0x05; 
      Wire.beginTransmission(_address);
      Wire.write(0x0E);
      Wire.write(ctrl);
      Wire.endTransmission();
    }
  }

private:
  uint8_t _address;

  bool detectDS3231() {
    // 1. Read and backup the current value at 0x0F
    Wire.beginTransmission(_address);
    Wire.write(0x0F);
    Wire.endTransmission();
    Wire.requestFrom(_address, (uint8_t)1);
    uint8_t saved_0F = Wire.read();

    // 2. Write 0xFF to 0x0F to test memory behavior
    Wire.beginTransmission(_address);
    Wire.write(0x0F);
    Wire.write(0xFF);
    Wire.endTransmission();

    // 3. Read it back
    Wire.beginTransmission(_address);
    Wire.write(0x0F);
    Wire.endTransmission();
    Wire.requestFrom(_address, (uint8_t)1);
    uint8_t test_0F = Wire.read();

    // 4. Restore the original value immediately 
    Wire.beginTransmission(_address);
    Wire.write(0x0F);
    Wire.write(saved_0F);
    Wire.endTransmission();

    // 5. Evaluate the result
    // If DS1307 (RAM), test_0F will hold the 0xFF we just wrote.
    // If DS3231 (Status Register), bits 6, 5, and 4 are hardwired to 0.
    if ((test_0F & 0x70) == 0x00) {
      return true; // It's a DS3231
    }
    
    return false; // It's a DS1307
  }

  uint8_t decToBcd(uint8_t val) {
    return ((val / 10 * 16) + (val % 10));
  }

  uint8_t bcdToDec(uint8_t val) {
    return ((val / 16 * 10) + (val % 16));
  }
};

#endif // TIMEKEEPER_H