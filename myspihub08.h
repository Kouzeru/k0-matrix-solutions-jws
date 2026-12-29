#pragma once
//#include "esp32-hal-gpio.h"
// Written by Kouzerumatsukite,
// driver was written since 9 Nov 2022
// reworked a bit since 17 Mar 2023
#include <sigma_delta.h>
#include <Adafruit_GFX.h>
#include <SPI.h>
//#include "parallelpin.h"
#pragma GCC optimize ("O2")

#define CANVAS_WIDTH (128)
#define CANVAS_HEIGHT (16)
#define MAX_BITDEPTH (12)
#define PANEL_REPEAT (1)
//#define STATIC_DOUBLE_BUFFER // enable static double buffer
//#define USE_TIMER0 // use timer0 instead of timer1

#define DRR 13 // -> DR   // Data-Receive
#define DRG 12 // -> DG   // Data-Receive
#define CLK 14 // -> CLK  // Data-Clock
#define OEN 15
#define LAT D0
#define RSA 1
#define RSB 3
#define RSC 0
#define RSD 2

#define RSMASK (~((1<<RSA)|(1<<RSB)|(1<<RSC)|(1<<RSD)))
const uint32_t rsval[] = {
  (0<<RSD)|(0<<RSC)|(0<<RSB)|(0<<RSA),
  (0<<RSD)|(0<<RSC)|(0<<RSB)|(1<<RSA),
  (0<<RSD)|(0<<RSC)|(1<<RSB)|(0<<RSA),
  (0<<RSD)|(0<<RSC)|(1<<RSB)|(1<<RSA),
  (0<<RSD)|(1<<RSC)|(0<<RSB)|(0<<RSA),
  (0<<RSD)|(1<<RSC)|(0<<RSB)|(1<<RSA),
  (0<<RSD)|(1<<RSC)|(1<<RSB)|(0<<RSA),
  (0<<RSD)|(1<<RSC)|(1<<RSB)|(1<<RSA),
  (1<<RSD)|(0<<RSC)|(0<<RSB)|(0<<RSA),
  (1<<RSD)|(0<<RSC)|(0<<RSB)|(1<<RSA),
  (1<<RSD)|(0<<RSC)|(1<<RSB)|(0<<RSA),
  (1<<RSD)|(0<<RSC)|(1<<RSB)|(1<<RSA),
  (1<<RSD)|(1<<RSC)|(0<<RSB)|(0<<RSA),
  (1<<RSD)|(1<<RSC)|(0<<RSB)|(1<<RSA),
  (1<<RSD)|(1<<RSC)|(1<<RSB)|(0<<RSA),
  (1<<RSD)|(1<<RSC)|(1<<RSB)|(1<<RSA),
};

//#define CANVAS_SIZE ((CANVAS_WIDTH/8)*(CANVAS_HEIGHT/4))
#define CANVAS_SIZE 32
#define TRANSFER_SIZE (CANVAS_SIZE*PANEL_REPEAT)

///*
const uint16_t lumConvTab[] = { 
        0,    27,    56,    84,   113,   141,   170,   198,   227,   255,   284,   312,   340,   369,   397,   426, 
      454,   483,   511,   540,   568,   597,   626,   657,   688,   720,   754,   788,   824,   860,   898,   936, 
      976,  1017,  1059,  1102,  1146,  1191,  1238,  1286,  1335,  1385,  1436,  1489,  1543,  1598,  1655,  1713, 
     1772,  1833,  1895,  1958,  2023,  2089,  2156,  2225,  2296,  2368,  2441,  2516,  2592,  2670,  2750,  2831, 
     2914,  2998,  3084,  3171,  3260,  3351,  3443,  3537,  3633,  3731,  3830,  3931,  4034,  4138,  4245,  4353, 
     4463,  4574,  4688,  4803,  4921,  5040,  5161,  5284,  5409,  5536,  5665,  5796,  5929,  6064,  6201,  6340, 
     6482,  6625,  6770,  6917,  7067,  7219,  7372,  7528,  7687,  7847,  8010,  8174,  8341,  8511,  8682,  8856, 
     9032,  9211,  9392,  9575,  9761,  9949, 10139, 10332, 10527, 10725, 10925, 11127, 11332, 11540, 11750, 11963, 
    12178, 12395, 12616, 12839, 13064, 13292, 13523, 13757, 13993, 14231, 14473, 14717, 14964, 15214, 15466, 15722, 
    15980, 16240, 16504, 16771, 17040, 17312, 17587, 17865, 18146, 18430, 18717, 19006, 19299, 19595, 19894, 20195, 
    20500, 20808, 21119, 21433, 21750, 22070, 22393, 22720, 23049, 23382, 23718, 24057, 24400, 24745, 25094, 25446, 
    25802, 26160, 26522, 26888, 27256, 27628, 28004, 28382, 28765, 29150, 29539, 29932, 30328, 30727, 31130, 31536, 
    31946, 32360, 32777, 33197, 33622, 34049, 34481, 34916, 35354, 35797, 36243, 36692, 37146, 37603, 38064, 38528, 
    38996, 39469, 39945, 40424, 40908, 41395, 41886, 42382, 42881, 43383, 43890, 44401, 44916, 45434, 45957, 46484, 
    47014, 47549, 48088, 48630, 49177, 49728, 50283, 50842, 51406, 51973, 52545, 53120, 53700, 54284, 54873, 55465, 
    56062, 56663, 57269, 57878, 58492, 59111, 59733, 60360, 60992, 61627, 62268, 62912, 63561, 64215, 64873, 65535
};
//*/

#define HSPI_BASE        0x60000100
#define REG(addr)        (*(volatile uint32_t *)(HSPI_BASE + (addr)))
#define SPI_USER_REG     0x1C
#define SPI_FWRITE_DUAL  12

//ParallelPin ppin(RSA,RSB,-1,-1,LAT,OEN);

uint32_t subframeInterval = 0x2000;
uint32_t planeframe = 1;
uint8_t brightnessled = 255;
uint8_t brightnessval = 255;
uint8_t planedimA = 0;
uint8_t planedimB = 0;
uint8_t bitextend = 4;
uint8_t bitlimit = MAX_BITDEPTH-1;
uint8_t vsync = 0;

bool beepin = 0;

const uint32_t bufferPlaneSize = CANVAS_HEIGHT*(2*CANVAS_WIDTH)/8;

typedef uint32_t PlaneBuffer_t[MAX_BITDEPTH][CANVAS_HEIGHT][2*CANVAS_WIDTH/32];
PlaneBuffer_t bufferDisp0;
#ifdef STATIC_DOUBLE_BUFFER 
// preallocate second buffer statically
PlaneBuffer_t bufferDisp1;
PlaneBuffer_t* bufferPtr[2] = { &bufferDisp0, &bufferDisp1 };
#else
PlaneBuffer_t* bufferPtr[2] = { &bufferDisp0, nullptr };
#endif

volatile bool refreshing = false;
volatile bool bufferflip = false;
volatile bool enable_dual_buffer = false;

volatile uint32_t planescount = 0;
volatile uint32_t framescount = 0;
volatile uint32_t framesrefr = 0;
volatile uint32_t framemicroslast = 0;
volatile uint32_t framemicrosperiod = 0;
volatile uint32_t displaymicroslast = 0;

const char planemaps[] = { 
  0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,6,
  0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,7,
  0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,6,
  0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,8,
};

const char planemaps2[] = {
  0,1,2,2,3,3,3,3,4,4,4,4,4,4,4,4,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
  7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
  8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
  8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
};
//char planemaps[] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,3,4, };
//char planemaps[] = { 0,1,2,2,3,3,3,3,4,4,4,4,4,4,4,4, };

volatile int flushcount;
volatile int framecount;
volatile int planecount;
volatile int rowcount;
bool rownext;

int IRAM_ATTR displayMatrixFlush(int bitlimit, int bitextend, int mode=0){
  int s = (1<<bitextend)-1;
  int br, pl, k = 1;

  if(planecount>=s){
    pl = (bitextend+(planecount-s));
    br = ((brightnessled+1)>>(planecount+1-s));
  }else{
    //pl = (bitextend-pgm_read_byte(&planemaps2[s-planecount]));
    pl = (bitextend-planemaps2[s-planecount]);
    br = brightnessled;
  }
  {
    while (SPI1CMD & SPIBUSY) {}
    uint32_t sigmaDeltaValue = (br^255) | br<<8 | 0x10000; // target | prec<<8
    (*(uint32_t *)0x60000368) = sigmaDeltaValue;
    //uint32_t rowAddressPins = ( GPO & RSMASK ) | pgm_read_dword(&rsval[rowcount&15]);
    //GPO = rowAddressPins;
    //uint32_t rowAddressPins = pgm_read_dword(&rsval[rowcount & 15]);
    uint32_t rowAddressPins = rsval[rowcount & 15];
    GPOC = ~(rowAddressPins | RSMASK);
    GPOS = rowAddressPins;
    //GPO |= (1<<LAT);
    GP16O |= 1;
  }
  k = bitextend-pl-1; k = 1 << (k<0?0:k); planecount += k;
  //pl = (planecount>=s)?(bitextend+(planecount-s)):(bitextend-pgm_read_byte(&planemaps2[s-planecount]));
  pl = (planecount>=s)?(bitextend+(planecount-s)):(bitextend-planemaps2[s-planecount]);
  if( pl > bitlimit || rownext ){ planecount = 0;  
    if(++rowcount >= 16){ rowcount = 0;  framescount++; 
      if(++framecount >= vsync ){ framecount = 0;
        framemicrosperiod = micros() - framemicroslast;
        framemicroslast += framemicrosperiod;
        if(refreshing){ bufferflip = !bufferflip; refreshing = false;}
      }
    }
  }
  
  rownext = false;
  if(planecount>=s){
    pl = (bitextend+(planecount-s));

    br = (brightnessled+1) >> (planecount+1-s);
    if( br == 0 ){
      br = (brightnessled+1) >> (planecount+0-s);
      if (( br == 0 )){
        br = (brightnessled+1) >> (planecount-1-s);
        if (( br == 0 )){
          rownext = true;
          pl = -1;
        }else{
          //pl = pgm_read_byte(&planemaps[framescount&255]);
          pl = planemaps[framescount&255];
          if ( pl == 8 ){
            //pl += pgm_read_byte(&planemaps[(framescount>>8)&255]);
            pl += planemaps[(framescount>>8)&255];
          }
          pl += bitextend+(planecount-s);
        }
      }
    }
  }else{
    //pl = bitextend-pgm_read_byte(&planemaps2[s-planecount]);
    pl = bitextend-planemaps2[s-planecount];
  }

  uint32_t * dataPtr;
  uint32_t * fifoPtr = (uint32_t*)&SPI1W0;

  if( ( pl >= 0 ) && ( pl < bitlimit ) && ( pl < MAX_BITDEPTH ) ){
    uint8_t activeBuf = (enable_dual_buffer && bufferflip) ? 1 : 0;
    dataPtr = (uint32_t*)(*bufferPtr[activeBuf])[pl][rowcount];
    for ( int i=0; i<(CANVAS_SIZE+3)/4;i++ ){ *fifoPtr++ = dataPtr[i]; }
  }else{
    for ( int i=0; i<(CANVAS_SIZE+3)/4;i++ ){ *fifoPtr++ = 0x00000000; }
  }
  
  flushcount++;
  GP16O &= ~1;
  SPI1CMD |= SPIBUSY;
  //while(SPI1CMD & SPIBUSY){}
  // there are no wait because i want the transfer performed ASYNChorously
  return k;
}

volatile int32_t flushesPerFrame = 0;
volatile uint32_t delayval = subframeInterval;

int64_t lastCycle;

volatile uint32_t prevTicks = subframeInterval;


#ifdef USE_TIMER0
  // if using timer0
  void IRAM_ATTR interruptDisplayRow(){
    flushesPerFrame++;
    int k = displayMatrixFlush(bitlimit, bitextend, planeframe);
    lastCycle = ESP.getCycleCount() + delayval*k;
    timer0_write(lastCycle);
    //while((int)(lastCycle)-(int)(ESP.getCycleCount())<0){ lastCycle += delayval*k;}
    //timer0_write(lastCycle);
  }
#else
  // if using timer1
  void IRAM_ATTR interruptDisplayRow() {
    flushesPerFrame++;
    int k = displayMatrixFlush(bitlimit, bitextend, planeframe);
    if(false){
      uint32_t elapsed = prevTicks - T1V; // total ticks spent in ISR
      uint32_t nextTicks = delayval * k;
      // Guard against underflow if ISR took longer than nextTicks
      uint32_t loadTicks = (nextTicks > elapsed + 16) ? (nextTicks - elapsed) : 16;
      prevTicks = loadTicks;
      timer1_write(loadTicks);
    }else{
      timer1_write(delayval * k);
    }
  }
#endif


void interruptDisplayRowFirst(){
  displayMatrixFlush(0,1,1);
}

char demoselect = 0;

class MySPIHub15 : public GFXcanvas16 {
  bool started = false;
  int _depth = MAX_BITDEPTH;
public:
  MySPIHub15(uint16_t w, uint16_t h);
  void updateImage();
  void begin();
  void initdisplay();
  void startdisplay();
  void display(bool);
  void setBrightness(uint8_t v);
  void setBrightness8(uint8_t v);
  void setDepth(uint8_t v = MAX_BITDEPTH);
  void blendPixel(int x, int y, uint16_t c, uint8_t d);
  bool setDualBuffer(bool enable);
  bool getDualBuffer();
  uint8_t getBrightness8();
  uint16_t color888(uint8_t r, uint8_t g, uint8_t b){ return (r<<8) | g; }
};

MySPIHub15::MySPIHub15(uint16_t w, uint16_t h)
    : GFXcanvas16(w, h) {}

bool MySPIHub15::setDualBuffer(bool enable) {
  if (enable) {
    if (enable_dual_buffer) return true;
    #ifndef STATIC_DOUBLE_BUFFER
        if (ESP.getMaxFreeBlockSize() < sizeof(PlaneBuffer_t) + 2048) return false;
        PlaneBuffer_t* newBuf = (PlaneBuffer_t*)calloc(1, sizeof(PlaneBuffer_t));
        if (!newBuf) return false;
        bufferPtr[1] = newBuf;
    #endif
    bufferflip = false;
    refreshing = false;
    enable_dual_buffer = true;
    return true;
  } else {
    if (!enable_dual_buffer) return true;
    enable_dual_buffer = false;
    bufferflip = false;
    refreshing = false;
    #ifndef STATIC_DOUBLE_BUFFER
        if (started) {
          int f = flushcount;
          while (flushcount == f) { yield(); }
        }
        if (bufferPtr[1]) {
          free(bufferPtr[1]);
          bufferPtr[1] = nullptr;
        }
    #endif
    return true;
  }
}

bool MySPIHub15::getDualBuffer(){
  return enable_dual_buffer;
}

void MySPIHub15::initdisplay(){
  SPI.begin();
  SPI.beginTransaction(SPISettings(20000000, MSBFIRST, SPI_MODE0));

  REG(SPI_USER_REG) |= (1 << SPI_FWRITE_DUAL);  // SPI_FWRITE_DUAL
  // keep in mind the size limit of FIFO is 64 bytes
  const uint32_t mask = ~((SPIMMOSI << SPILMOSI) | (SPIMMOSI << SPILMISO));
  SPI1U1 = (SPI1U1 & mask) | (TRANSFER_SIZE*8-1 << SPILMOSI) | (TRANSFER_SIZE*8-1 << SPILMISO);
  //Serial.println("SPI initialized");

  pinMode(DRR, SPECIAL);
  pinMode(DRG, SPECIAL);
  pinMode(OEN, OUTPUT);
  pinMode(LAT, OUTPUT);
  pinMode(RSA, OUTPUT);
  pinMode(RSB, OUTPUT);
  pinMode(RSC, OUTPUT);
  pinMode(RSD, OUTPUT);

  this->fillScreen(0);
  //Serial.println("Display filled");
  this->display(true);
  //Serial.println("Display refreshed");

  sigmaDeltaSetup(0, 312500/0x10);
  sigmaDeltaAttachPin(OEN, 0);
  sigmaDeltaSetPrescaler(0x80);
  //Serial.println("Display initialized");
}

//if using timer0

#ifdef USE_TIMER0
void MySPIHub15::startdisplay(){
  timer0_isr_init();
  timer0_attachInterrupt(interruptDisplayRow);
  lastCycle = ESP.getCycleCount() + delayval;
  timer0_write(lastCycle); // 40fps, 640fps
  //Serial.println("Display started");
  started = true;
}
#else
// if using timer1
void MySPIHub15::startdisplay(){
  timer1_isr_init();
  timer1_enable(TIM_DIV1,TIM_EDGE,TIM_SINGLE);
  timer1_attachInterrupt(interruptDisplayRow);
  prevTicks = delayval;
  timer1_write(delayval); // 40fps, 640fps
  //Serial.println("Display started");
  started = true;
}
#endif
void MySPIHub15::begin(){
  this->initdisplay();
  this->startdisplay();
}

void MySPIHub15::display(bool flush=false) {
  //if((int32_t)(ESP.getCycleCount()-lastCycle) > 0x100000){
  //  Serial.println("Interrupt late! ");
  //  lastCycle = ESP.getCycleCount() + 0x100000;
  //  timer0_write(lastCycle);
  //}
  while( refreshing & !flush ){ yield(); }
  displaymicroslast = micros();
  uint8_t* bufferf = (uint8_t*)this->getBuffer();
  union { uint8_t  b[16]; uint64_t u64[2]; } buff;
  bool b = (bufferflip^!flush) & (enable_dual_buffer);
  for (int y = 0; y < CANVAS_HEIGHT; y++) {
    if(!(enable_dual_buffer) && started && vsync>0)
      while( (rowcount) == y ) yield();
    int by = (y*_width*2);
    for (int x = 0; x < CANVAS_WIDTH*2; x += 8) {
      uint32_t colpixl = 0;
      uint8_t* colbyte = (uint8_t*)&(*bufferPtr[b])[0][y][x>>5] + ((x>>3)&3);

      for(int i=0; i<8; i++){
        int bx = (x+7-i);//^255;
        colpixl   = bufferf[bx+by];
        //colpixl  *= colpixl;
        colpixl   = *(&lumConvTab[colpixl&255]);
        //colpixl   = pgm_read_word(&lumConvTab[colpixl&255]);
        colpixl  *= brightnessval+1;
        colpixl >>= (i&1)?planedimA:planedimB;
        buff.b[i  ] = colpixl >> 16;
        buff.b[i+8] = colpixl >> 8;
      }
      int bitplane = 0;
      for(int j=0; j<2; j++){
        if (!(bitplane < _depth)) break;
        uint64_t a = buff.u64[j];
        a = (a & 0xaa55aa55aa55aa55) | (a & 0x5500550055005500) >> 7 | (a & 0x00aa00aa00aa00aa) << 7 ;
        a = (a & 0xcccc3333cccc3333) | (a & 0x3333000033330000) >> 14| (a & 0x0000cccc0000cccc) << 14;
        a = (a & 0xf0f0f0f00f0f0f0f) | (a & 0x0f0f0f0f00000000) >> 28| (a & 0x00000000f0f0f0f0) << 28;
        
        for (char i = 0; i < 8; i++){
          if (!(bitplane < _depth)) break;
          *colbyte = a >> (56 - 8 * i);
          colbyte += bufferPlaneSize;
          bitplane++;
        }
      }
    }
  }
  if(enable_dual_buffer)
    refreshing = !flush;
  else
    refreshing = !flush & (vsync>1);
  framesrefr++;
}

void MySPIHub15::setBrightness(uint8_t v){
  brightnessled = v;
}

void MySPIHub15::setBrightness8(uint8_t v){
  brightnessval = v;
}

uint8_t MySPIHub15::getBrightness8(){
  return brightnessval;
}

void MySPIHub15::setDepth(uint8_t bitdepth) {
  if (bitdepth && bitdepth <= MAX_BITDEPTH)
    _depth = bitdepth;
  else
    _depth = MAX_BITDEPTH;
}

void IRAM_ATTR MySPIHub15::blendPixel(int x, int y, uint16_t c, uint8_t d){
  if ( ( x & 127 ) != x ) return;
  if ( ( y &  15 ) != y ) return;
  c = ( c >> 8 ) | ( c << 8 );
  if(d<255){
    //uint16_t n = getPixel( x, y );
    uint16_t n = buffer[x + y * _width];
    uint16_t r = ( c >> 8  ) * ( d + 1 );
    uint16_t g = ( c & 255 ) * ( d + 1 );
    r = ( r + ( n >> 8  ) * ( 256 - d ) ) >> 8;
    g = ( g + ( n & 255 ) * ( 256 - d ) ) >> 8;
    buffer[x + y * _width] = ( r << 8 ) | g;
    //drawPixel(x, y, ( r << 8 ) | g);
  }else{
    buffer[x + y * _width] = c;
  //  //drawPixel(x, y, c);
  }
}