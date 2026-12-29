#include <Wire.h> // must be included here so that Arduino library object file references work
#include <EEPROM.h>
//////////////////////////////
// EEPROM MAP, 000-3FF

// 000 - WIFI SSID (15 chars max) [16-bit checksum 070]
// 010 - WIFI PASS (15 chars max) [16-bit checksum 072]
// 020 - Pray Time Offset         [16-bit checksum 074]
// 030 - Pray Incoming Duration   [16-bit checksum 076]
// 040 - Pray Ongoing Duration    [16-bit checksum 078]
// 050 - Pray Silent Duration     [16-bit checksum 07A]
// 060 - Pray Incoming Alarm      [16-bit checksum 07C]
// 061 - Pray Ongoing Alarm       [16-bit checksum 07E]
// 062 - Led settings             [16-bit checksum 06A]
// 06C - UNIX Timestamp last setting saved
// 070 - 16-bit checksums
// 080 - Time Adjust - Data
// 0F8 - Time Adjust - UNIX Timestamp Last Update
// 0FC - Time Adjust - Length
// 0FD - Time Adjust - Position
// 0FE - Time Adjust - 16-bit Checksum
// 100 - Short Messages
// 200 - Long Messages
struct PraySettings {
  // geser waktu shalat
  int16_t pray_time_offset[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
  // jelang waktu shalat
  int16_t pray_incoming_duration[8] = { 0, 15*60, 10*60, 10*60, 15*60, 15*60, 15*60, 15*60 } ;
  // masuk waktu shalat
  int16_t pray_ongoing_duration[8] = { 0, 20*60, 15*60, 15*60, 5*60, 5*60, 2*60, 10 } ;
  // masa tenang tuk shalat
  int16_t pray_silent_duration[8] = { 0, 30*60, 30*60, 30*60, 30*60, 30*60, 30*60, 30*60 } ;
  
  // alarm jelang shalat
  bool pray_incoming_alarm[8] = { 0, 1, 0, 0, 1, 1, 1, 0 };
  // alarm masuk shalat
  bool pray_ongoing_alarm[8] = { 0, 1, 0, 0, 1, 1, 1, 1 } ;
} praySettings;

struct WifiSettings {
  char wifi_ssid[16];
  char wifi_pass[16];

  WifiSettings(){
    sprintf(wifi_ssid,"kzr_%d",ESP.getChipId());
    sprintf(wifi_pass,"");
  }
} wifiSettings;

struct LedSettings {
  uint8_t led_bright = 255;
  uint8_t led_value  = 255;
  uint8_t led_dim_a  =   0;
  uint8_t led_dim_b  =   0;
  uint8_t bcm_level  =   4;
  uint8_t bit_depth  =  15;
  uint8_t period     =  64;
  uint8_t vsync      =   0;
} ledSettings;

struct TimeAdjust {
  int16_t timeLogs[60];
  int32_t lastUpdate=0;
  uint8_t length=0;
  uint8_t position=0;
  uint16_t checksum=0;
} timeAdjust;

typedef struct InstanceMessage {
  char message[256];
  //uint32_t timestamp; // last change in UNIX timestamp
  //uint8_t length;  // string length
  //uint8_t bitflags; // configurations
  //uint16_t checksum; // 16-bit checksum
} InstaceMessage;

typedef struct ShortMessage {
  char message[32];
} ShortMessage;

#define EEPROM_ADDR_LONG_MSG2_BASE 0x386
#define EEPROM_ADDR_LONG_MSG2_CSUM 0x302
#define LONG_MSG2_SIZE             120

struct InstanceMessages {
  InstanceMessage message[2];
  InstanceMessages(){
    //sprintf(message[0].message, "%s", "Selamat Datang di Langgar Al-Anshar, Jl. Penastani IV RT.1 RW.1, Aluan Besar, Kec. Batu Benawa - Luruskan Dan Rapikan Shaf / Barisan Shalat - Matikan HP Anda / Mode Silent");
    //sprintf(message[0].message, "%s", "Selamat Datang di Langgar Al-Mukarram, Telaga Sari Birayang, di Jl. Gerilya H. Hasan Baseri RT.2/RW.5 Birayang, Kec. Batang Alai Selatan, Kab. Hulu Sungai Tengah.");
    //sprintf(message[0].message, "%s", "Selamat Datang di LKSA Amanah, Telaga Sari Birayang.");
    //sprintf(message[0].message, "%s", "Selamat Datang di Langgar Al-Mukarramah, Desa Durian Lunjuk RT 3 / RW 2, Batang Alai Selatan, Hulu Sungai Tengah.");
    //sprintf(message[0].message, "%s", "Selamat datang di Madrasah Aliyah Negeri 3 Hulu Sungai Tengah, Jl. Gerilya H. Hasan Baseri Birayang, Kecamatan Batang Alai Selatan");
    //sprintf(message[0].message, "%s", "Selamat datang di LKSA Pondok Pesantren Subulussalam, Karatungan, Limpasu.");
    //sprintf(message[0].message, "%s", "Selamat datang di Pondok Pesantren Subulussalam, Karatungan, Limpasu.");
    //sprintf(message[0].message, "%s", "Selamat datang di Mushola Al-Kautsar, Kec. Bantarsari, Kab. Cilacap.");
    //sprintf(message[0].message, "%s", "Selamat datang di Langgar Al-Fajar Darul Amaan, Desa Wawai RT.02");
    //sprintf(message[0].message, "%s", "Selamat datang di Mesjid Al-Muhsinin, di Desa Adat Pembakulan RT.01 RW.01, Kecamatan Batang Alai Timur, Kabupaten Hulu Sungai Tengah.");
    //sprintf(message[0].message, "%s", "Selamat datang di Langgar Darul Ihsan, Birayang Timur");
    //sprintf(message[0].message, "%s", "Selamat Datang di Langgar As-Sakinah Birayang Timur.");
    //sprintf(message[0].message, "%s", "Selamat datang di Langgar An-Nuur Telaga Sari Birayang RT 6 / RW 2, Batang Alai Selatan, Hulu Sungai Tengah, Kalimantan Selatan.");
    //sprintf(message[0].message, "%s", "Selamat Datang di STAI AL-Washliyah Barabai");
    //sprintf(message[0].message, "%s", "Selamat Datang di Langgar Darul Mataab, Desa Lunjuk RT 3 / RW 2, Batang Alai Selatan, Hulu Sungai Tengah");
    sprintf(message[0].message, "%s", "Selamat Datang di MTsN 2 Hulu Sungai Tengah, Jl. Abdul Muis Ridhani No. 80, Desa Mandingin, Kecamatan Barabai, Kabupaten Hulu Sungai Tengah, Kalimantan Selatan 71315.");
    //sprintf(message[0].message, "%s", "Selamat Datang di Omega Cellphone, Banyumas. - Melayani Servis HP, Aksesoris HP, Token Listrik, Top Up E-Money dan Pulsa Data");
    //sprintf(message[0].message, "%s", "Zenaro Depot Air Minum, Kalibagor, Banyumas.");
    //sprintf(message[0].message, "%s", "Rifai, Hayru, Mahdi, Rabbani, Aditya, Ramadhani, Hafiy Muzakki, Haramain, Zakaria, Ridhani, Nizat, Ardhani Rayyan Shafar, Faisal Adya Putera, Fatih Alvaro Ilmi, dll");
    //sprintf(message[0].message, "%s", "Alawi, Alif, Fahdi, Almisqi, Amin, Al-hafiz, Badali, Ammar, Aries, Arif, Azka, Azmi, Danu, Naufal, Zikri, Fahri, Farhan, Faris, Fauzi, Fiqri, Tsaqib, Haan, Hadya, Hafidz, Hanif, Herman, Hifzul, Hilmi, Ihya, Ikhsan, Ilham, Iqbal, Arifin, Kahfi, Khairul, Nafil, Naufal");
    //sprintf(message[0].message, "%s", "");
    sprintf(message[1].message, "%s", "MTsN 2 Hulu Sungai Tengah - Madrasah Hebat, Bermutu, Maju, Unggul dan Mendunia.");
  }
} instanceMessages;

struct ShortMessages {
  ShortMessage message[4];
  ShortMessages(){
    //sprintf(message[0].message, "%s", "LANGGAR");
    //sprintf(message[1].message, "%s", "AL-ANSHAR");
    //sprintf(message[2].message, "%s", "Langgar Al-Anshar");
    //sprintf(message[3].message, "%s", "Aluan Besar, Batu Benawa");
    //sprintf(message[0].message, "%s", "LANGGAR");
    //sprintf(message[1].message, "%s", "AL-MUKARRAM");
    //sprintf(message[2].message, "%s", "Langgar Al-Mukarram");
    //sprintf(message[3].message, "%s", "Telaga Sari, Birayang");
    //sprintf(message[0].message, "%s", "Pondok Pesantren");
    //sprintf(message[1].message, "%s", "Subulussalaam");
    //sprintf(message[2].message, "%s", "Ponpes Subulussalam");
    //sprintf(message[3].message, "%s", "Karatungan, Limpasu");
    //sprintf(message[0].message, "%s", "");
    //sprintf(message[1].message, "%s", "");
    //sprintf(message[2].message, "%s", "");
    //sprintf(message[3].message, "%s", "");
    sprintf(message[0].message, "%s", "Musholla");
    sprintf(message[1].message, "%s", "Ar-Rasyidiyah");
    sprintf(message[2].message, "%s", "Musholla Ar-Rasyidiyah");
    sprintf(message[3].message, "%s", "MTsN 2 Hulu Sungai Tengah");
  }
} shortMessages;

#define EEPROM_ADDR_BRIGHT_SCHEDULE_BASE 0x340
#define EEPROM_ADDR_BRIGHT_SCHEDULE_CSUM 0x304

struct BrightSchedule {
  bool    active;     // 1 = slot enabled, 0 = slot disabled
  uint8_t hour;       // 0..23
  uint8_t minute;     // 0..59
  uint8_t brightness; // 0..255 (sets brightnessled)
};

struct BrightSchedules {
  bool enabled = false; // Master switch for brightness schedule
  BrightSchedule slot[4];
  BrightSchedules() {
    slot[0] = { true,   5, 30, 255 }; // Subuh/Pagi: terang penuh
    slot[1] = { true,  18,  0, 140 }; // Maghrib: sedang
    slot[2] = { true,  21, 30,  40 }; // Malam: redup
    slot[3] = { false,  0,  0, 255 }; // Slot cadangan
  }
} brightSchedules;

#define EEPROM_ADDR_LIGHT_POWER_BASE 0x358
#define EEPROM_ADDR_LIGHT_POWER_CSUM 0x306

struct LightPowerSettings {
  bool enabled = false;
  uint8_t startHour = 22;
  uint8_t startMinute = 0;
  uint16_t durationMinutes = 360; // e.g. 06:00 (6 hours, max 23:59 = 1439 mins)
  char text[32] = "MTsN 2 HST";
};
LightPowerSettings lightPower;

#define EEPROM_ADDR_DEBUG_SETTINGS 0x380
#define DEBUG_SETTINGS_MAGIC       0xDB67


struct DebugSettings {
  uint16_t magic;
  uint16_t  flags; // bit-packed 16 booleans
  uint8_t  checksum;
};

class MatrixSettings {
  uint16_t magicCode = 0x3224;
  uint16_t addr = 0;

  public:
  PraySettings *ps;
  WifiSettings *ws;
  LedSettings *ls;
  TimeAdjust *ta;
  InstanceMessages *im;
  ShortMessages *sm;
  DebugSettings* ds;
  BrightSchedules *bs;
  LightPowerSettings *lp;

  MatrixSettings(){
    ps = &praySettings;
    ws = &wifiSettings;
    ls = &ledSettings;
    ta = &timeAdjust;
    im = &instanceMessages;
    sm = &shortMessages;
    bs = &brightSchedules;
    lp = &lightPower;
    EEPROM.begin(1024);

    *ta = TimeAdjust(); //timeAdjust_save();
    if(load_all()){
      *ps = PraySettings(); praySettings_save();
      *ws = WifiSettings(); wifiSettings_save();
      *ls = LedSettings(); ledSettings_save();
      *im = InstanceMessages(); instanceMessages_save();
      *sm = ShortMessages(); shortMessages_save();
      *bs = BrightSchedules(); brightSchedules_save();
      *lp = LightPowerSettings(); lightPower_save();
      debugSettings_reset();
      commit();
      Serial.println("Settings initialized!");
    } else {
      Serial.println("Settings loaded!");
    }
  }
  bool load_all(){
    debugSettings_load(); // Initialize ds pointer & validate independently
    return \
    !praySettings_load() ||
    !wifiSettings_load() || 
    !ledSettings_load() || 
    !instanceMessages_load()||
    !shortMessages_load() ||
    !brightSchedules_load() ||
    !lightPower_load();
  }
  void reset_all(){
    *ps = PraySettings();
    *ws = WifiSettings();
    *ls = LedSettings();
    *ta = TimeAdjust();
    *im = InstanceMessages();
    *sm = ShortMessages();
    *bs = BrightSchedules();
    *lp = LightPowerSettings(); 

    praySettings_save();
    wifiSettings_save();
    ledSettings_save();
    //timeAdjust_save();
    instanceMessages_save();
    shortMessages_save();
    brightSchedules_save();
    debugSettings_reset();
    lightPower_save();
    commit();
    Serial.println("All settings reset to default!");
  }

  void praySettings_save(){
    int16_t i,j;
    int16_t checksums[6] = { 0 };
    seek(0x20);
    for(i=0,j=0;i<8;) { j = ps->pray_time_offset[i++]; write16(j); checksums[0] += j; }
    for(i=0,j=0;i<8;) { j = ps->pray_incoming_duration[i++]; write16(j); checksums[1] += j; }
    for(i=0,j=0;i<8;) { j = ps->pray_ongoing_duration[i++]; write16(j); checksums[2] += j; }
    for(i=0,j=0;i<8;) { j = ps->pray_silent_duration[i++]; write16(j); checksums[3] += j; }
    for(i=0,j=0;i<8;) { j += ps->pray_incoming_alarm[i++] + j; } write8(j); checksums[4] += j;
    for(i=0,j=0;i<8;) { j += ps->pray_ongoing_alarm[i++] + j; } write8(j); checksums[5] += j;
    seek(0x74);
    for(i=0;i<6;) { write16(checksums[i++] ^ magicCode); }
    Serial.println("Pray Settings saved");
  }
  bool praySettings_load(){
    int16_t i,j;
    int16_t checksums[6] = { 0 };
    seek(0x20);
    for(i=0,j=0;i<8;) { j = read16(); ps->pray_time_offset[i++] = j; checksums[0] += j; }
    for(i=0,j=0;i<8;) { j = read16(); ps->pray_incoming_duration[i++] = j; checksums[1] += j; }
    for(i=0,j=0;i<8;) { j = read16(); ps->pray_ongoing_duration[i++] = j; checksums[2] += j; }
    for(i=0,j=0;i<8;) { j = read16(); ps->pray_silent_duration[i++] = j; checksums[3] += j; }
    for(i=0,j=read8();i<8;) { ps->pray_incoming_alarm[i++] = (j>>(7-i))&1; } checksums[4] += j;
    for(i=0,j=read8();i<8;) { ps->pray_ongoing_alarm[i++] = (j>>(7-i))&1; } checksums[5] += j;
    seek(0x74);
    for(i=0,j=0;i<6;) { j += checksums[i++] ^ read16() ^ magicCode; }
    return ( j == 0 ); // true if checksum match
  }
  void wifiSettings_save(){
    int16_t i,j;
    int16_t checksums[2] = { 0 };
    seek(0x00);
    for(i=0,j=0;i<16;) { j = ws->wifi_ssid[i++]; write8(j); checksums[0] += j; }
    for(i=0,j=0;i<16;) { j = ws->wifi_pass[i++]; write8(j); checksums[1] += j; }
    seek(0x70);
    for(i=0;i<2;) { write16(checksums[i++] ^ magicCode); }
  }
  bool wifiSettings_load(){
    int16_t i,j;
    int16_t checksums[2] = { 0 };
    seek(0x00);
    for(i=0,j=0;i<16;) { j = read8(); ws->wifi_ssid[i++] = j; checksums[0] += j; }
    for(i=0,j=0;i<16;) { j = read8(); ws->wifi_pass[i++] = j; checksums[1] += j; }
    seek(0x70);
    for(i=0,j=0;i<2;) { j += checksums[i++] ^ read16() ^ magicCode; }
    return ( j == 0 ); // true if checksum match
  }
  void ledSettings_save(){
    int i,j, checksum = 0;
    seek(0x62); 
    j = ls->led_bright; write8(j); checksum += j; 
    j = ls->led_value ; write8(j); checksum += j;
    j = ls->led_dim_a ; write8(j); checksum += j;
    j = ls->led_dim_b ; write8(j); checksum += j;
    j = ls->bcm_level ; write8(j); checksum += j;
    j = ls->bit_depth ; write8(j); checksum += j;
    j = ls->period    ; write8(j); checksum += j;
    j = ls->vsync     ; write8(j); checksum += j;
    seek(0x6A);
    write16( checksum ^ magicCode );
    Serial.println("Led Settings saved");
  }
  bool ledSettings_load(){
    int i,j, checksum = 0;
    seek(0x62); 
    j = read8(); ls->led_bright = j; checksum += j;
    j = read8(); ls->led_value  = j; checksum += j;
    j = read8(); ls->led_dim_a  = j; checksum += j;
    j = read8(); ls->led_dim_b  = j; checksum += j;
    j = read8(); ls->bcm_level  = j; checksum += j;
    j = read8(); ls->bit_depth  = j; checksum += j;
    j = read8(); ls->period     = j; checksum += j;
    j = read8(); ls->vsync      = j; checksum += j;
    seek(0x6A);
    j = checksum ^ read16() ^ magicCode;
    return ( j == 0 );
  }
  void timeAdjust_save(){
    uint16_t i,j,checksum=0;
    seek(0x80);
    for(i=0; i<60; i++){ j = ta->timeLogs[i]; write16(j); checksum += j; }
      
    j = ta->lastUpdate; write32(j); checksum += j; 
    j = ta->length; write8(j); checksum += j; 
    j = ta->position; write8(j); checksum += j; 
    j = checksum; ta->checksum = j; write16(j^magicCode);
  }
  bool timeAdjust_load(){
    uint16_t i,j,checksum=0;
    seek(0x80);
    for(i=0; i<60; i++){ j = read16(); ta->timeLogs[i] = j; checksum += j; }
      
    j = read32(); ta->lastUpdate = j; checksum += j; 
    j = read8(); ta->length = j; checksum += j; 
    j = read8(); ta->position = j; checksum += j; 
    j = read16()^magicCode; ta->checksum = j;
    return ( checksum != j );
  }
  void timeAdjust_reset(){
    *ta = TimeAdjust();
  }
  void timeAdjust_add(int32_t uncallibratedTime, int32_t callibratedTime){
    if( ta->lastUpdate == 0 || ta->lastUpdate > uncallibratedTime || callibratedTime - ta->lastUpdate < 12*60*60 ){
      ta->lastUpdate = callibratedTime;
      ta->position = 0;
      ta->length = 0;
    }else {
      int32_t ut = uncallibratedTime - ta->lastUpdate;
      int32_t ct = callibratedTime - ta->lastUpdate;
      int16_t tl = (ut << 8) / ct;
      ta->timeLogs[ta->position++] = tl;
      if( ta->length < 60 ){ ta->length++; }
      ta->position = ta->position % ta->length;
    }
  }
  int32_t timeAdjust_adjust(int32_t timeCurrent){
    if(ta->length > 0){
      int32_t dist = timeCurrent - ta->lastUpdate;
      int32_t sum = 0;
      for(int i=0; i<ta->length; i++){
        sum += ta->timeLogs[i];
      }
      int32_t avg = ( sum << 8 ) / ta->length;
      int32_t curTime = ( (int64_t)dist * (int64_t)avg ) >> 16;
      return curTime;
    }else{
      return timeCurrent;
    }
  }
  void instanceMessages_save(){
    uint16_t i, j, checksum = 0;
    seek(0x200);
    for(i = 0; i < 256; i++){
      j = (uint8_t)im->message[0].message[i];
      write8(j);
      checksum += j;
    }
    seek(0x300);
    write16(checksum ^ magicCode);

    checksum = 0;
    seek(EEPROM_ADDR_LONG_MSG2_BASE);
    for(i = 0; i < LONG_MSG2_SIZE; i++){
      j = (uint8_t)im->message[1].message[i];
      write8(j);
      checksum += j;
    }
    seek(EEPROM_ADDR_LONG_MSG2_CSUM);
    write16(checksum ^ magicCode);
  }

  bool instanceMessages_load(){
    uint16_t i, j, checksum = 0;
    seek(0x200);
    for(i = 0; i < 256; i++){
      j = read8();
      im->message[0].message[i] = j;
      checksum += j;
    }
    im->message[0].message[255] = '\0';
    seek(0x300);
    bool ok0 = ((checksum ^ read16() ^ magicCode) == 0);

    checksum = 0;
    seek(EEPROM_ADDR_LONG_MSG2_BASE);
    for(i = 0; i < LONG_MSG2_SIZE; i++){
      j = read8();
      im->message[1].message[i] = j;
      checksum += j;
    }
    im->message[1].message[LONG_MSG2_SIZE - 1] = '\0';
    seek(EEPROM_ADDR_LONG_MSG2_CSUM);
    bool ok1 = ((checksum ^ read16() ^ magicCode) == 0);

    if (!ok1) im->message[1].message[0] = '\0'; // Default empty on first boot without wiping msg[0]
    return ok0;
  }
  void shortMessages_save(){
    uint16_t i, ii, j, checksum = 0;
    for(ii = 0; ii < 4; ii++){
      seek(0x100 + ii * 32);
      for(i = 0; i < 32; i++){
        j = (uint8_t)sm->message[ii].message[i];
        write8(j);
        checksum += j;
      }
    }
    seek(0x180);
    write16(checksum ^ magicCode);
  }
  bool shortMessages_load(){
    uint16_t i, ii, j, checksum = 0;
    for(ii = 0; ii < 4; ii++){
      seek(0x100 + ii * 32);
      for(i = 0; i < 32; i++){
        j = read8();
        sm->message[ii].message[i] = j;
        checksum += j;
      }
      sm->message[ii].message[31] = '\0'; // Guarantee null-termination
    }
    seek(0x180);
    return ((checksum ^ read16() ^ magicCode) == 0);
  }

  static uint8_t calcDebugChecksum(const DebugSettings* s) {
    return (uint8_t)((s->magic & 0xFF) ^ (s->magic >> 8) ^ (s->flags & 0xFF) ^ (s->flags >> 8) ^ 0x5A);
  }

  void brightSchedules_save() {
    uint16_t checksum = 0;
    seek(EEPROM_ADDR_BRIGHT_SCHEDULE_BASE);
    uint8_t en = bs->enabled ? 1 : 0;
    write8(en); checksum += en;
    for (int i = 0; i < 4; i++) {
      uint8_t a = bs->slot[i].active ? 1 : 0;
      write8(a);                      checksum += a;
      write8(bs->slot[i].hour);       checksum += bs->slot[i].hour;
      write8(bs->slot[i].minute);     checksum += bs->slot[i].minute;
      write8(bs->slot[i].brightness); checksum += bs->slot[i].brightness;
    }
    seek(EEPROM_ADDR_BRIGHT_SCHEDULE_CSUM);
    write16(checksum ^ magicCode);
  }

  bool brightSchedules_load() {
    uint16_t checksum = 0;
    seek(EEPROM_ADDR_BRIGHT_SCHEDULE_BASE);
    uint8_t en = read8(); checksum += en;
    bs->enabled = (en != 0);
    for (int i = 0; i < 4; i++) {
      uint8_t a = read8();            checksum += a;
      bs->slot[i].active     = (a != 0);
      bs->slot[i].hour       = read8(); checksum += bs->slot[i].hour;
      bs->slot[i].minute     = read8(); checksum += bs->slot[i].minute;
      bs->slot[i].brightness = read8(); checksum += bs->slot[i].brightness;
    }
    seek(EEPROM_ADDR_BRIGHT_SCHEDULE_CSUM);
    return ((checksum ^ read16() ^ magicCode) == 0);
  }

  void lightPower_save() {
    uint16_t checksum = 0;
    seek(EEPROM_ADDR_LIGHT_POWER_BASE);
    uint8_t en = lp->enabled ? 1 : 0;
    write8(en);                   checksum += en;
    write8(lp->startHour);        checksum += lp->startHour;
    write8(lp->startMinute);      checksum += lp->startMinute;
    write16(lp->durationMinutes); checksum += lp->durationMinutes;
    for (int i = 0; i < 32; i++) {
      uint8_t c = (uint8_t)lp->text[i];
      write8(c);
      checksum += c;
    }
    seek(EEPROM_ADDR_LIGHT_POWER_CSUM);
    write16(checksum ^ magicCode);
  }

  bool lightPower_load() {
    uint16_t checksum = 0;
    seek(EEPROM_ADDR_LIGHT_POWER_BASE);
    uint8_t en = read8();          checksum += en;
    lp->enabled         = (en != 0);
    lp->startHour       = read8(); checksum += lp->startHour;
    lp->startMinute     = read8(); checksum += lp->startMinute;
    lp->durationMinutes = read16(); checksum += lp->durationMinutes;
    for (int i = 0; i < 32; i++) {
      uint8_t c = read8();
      lp->text[i] = c;
      checksum += c;
    }
    lp->text[31] = '\0';
    seek(EEPROM_ADDR_LIGHT_POWER_CSUM);
    return ((checksum ^ read16() ^ magicCode) == 0);
  }

  bool debugSettings_load() {
    ds = (DebugSettings*)(EEPROM.getDataPtr() + EEPROM_ADDR_DEBUG_SETTINGS);
    if (ds->magic != DEBUG_SETTINGS_MAGIC || ds->checksum != calcDebugChecksum(ds)) {
      return false; // Invalid or uninitialized EEPROM -> keep compile-time defaults
    }
    return true;
  }

  void debugSettings_save() {
    ds = (DebugSettings*)(EEPROM.getDataPtr() + EEPROM_ADDR_DEBUG_SETTINGS);
    ds->magic = DEBUG_SETTINGS_MAGIC;
    ds->checksum = calcDebugChecksum(ds);
    const uint8_t* raw = (const uint8_t*)ds;
    for (int i = 0; i < (int)sizeof(DebugSettings); i++) {
      EEPROM.write(EEPROM_ADDR_DEBUG_SETTINGS + i, raw[i]);
    }
  }

  void debugSettings_reset() {
    seek(EEPROM_ADDR_DEBUG_SETTINGS);
    write32(0); // Sets _dirty = true on ESP8266 EEPROM and clears magic + flags + checksum
    ds = (DebugSettings*)(EEPROM.getDataPtr() + EEPROM_ADDR_DEBUG_SETTINGS);
  }

  void seek(uint16_t address){
    addr = address;
  }
  void write8(uint8_t val){
    EEPROM.write(addr++, (val >> 0)&255); addr &= 1023;
  }
  void write16(uint16_t val){
    EEPROM.write(addr++, (val >> 8)&255); addr &= 1023;
    EEPROM.write(addr++, (val >> 0)&255); addr &= 1023;
  }
  void write32(uint32_t val){
    EEPROM.write(addr++, (val >>24)&255); addr &= 1023;
    EEPROM.write(addr++, (val >>16)&255); addr &= 1023;
    EEPROM.write(addr++, (val >> 8)&255); addr &= 1023;
    EEPROM.write(addr++, (val >> 0)&255); addr &= 1023;
  }
  uint8_t read8(){
    uint8_t val = 0;
    val |= EEPROM.read(addr++) << 0; addr &= 1023;
    return val;
  }
  uint16_t read16(){
    uint16_t val = 0;
    val |= EEPROM.read(addr++) << 8; addr &= 1023;
    val |= EEPROM.read(addr++) << 0; addr &= 1023;
    return val;
  }
  uint32_t read32(){
    uint32_t val = 0;
    val |= EEPROM.read(addr++) <<24; addr &= 1023;
    val |= EEPROM.read(addr++) <<16; addr &= 1023;
    val |= EEPROM.read(addr++) << 8; addr &= 1023;
    val |= EEPROM.read(addr++) << 0; addr &= 1023;
    return val;
  }
  bool commit(){
    Serial.println("Changes committed");
    return EEPROM.commit();
  }
};


