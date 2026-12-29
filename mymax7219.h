// Written by Kouzeru, 8 October 2022


#define CANVAS_WIDTH (32)
#define CANVAS_HEIGHT (16)
#define MAX_BITDEPTH (16)
#define PANEL_REPEAT (1)
#define CANVAS_SIZE ((CANVAS_WIDTH/32)*(CANVAS_HEIGHT))

#define OEN 15
#define LAT D8

#define DISPLAY_MATRIX_REGISTER_DECODEMODE 9
#define DISPLAY_MATRIX_REGISTER_INTENSITY 10
#define DISPLAY_MATRIX_REGISTER_SCANLIMIT 11
#define DISPLAY_MATRIX_REGISTER_DISPLAYON 12
#define DISPLAY_MATRIX_REGISTER_UNKNOWN_A 13
#define DISPLAY_MATRIX_REGISTER_UNKNOWN_B 14
#define DISPLAY_MATRIX_REGISTER_DISPLAYTEST 15

#include <SPI.h>
#include <Adafruit_GFX.h>

uint32_t subframeInterval = 0x2000;
uint32_t planeframe = 1;
uint8_t brightnessled = 255;
uint8_t brightnessval = 255;
uint8_t planedimA = 0;
uint8_t planedimB = 0;
uint8_t bitextend = 4;
uint8_t bitlimit = MAX_BITDEPTH-1;
uint8_t vsync = 0;
bool enable_dual_buffer = true;
volatile int32_t flushesPerFrame = 0;
volatile uint32_t delayval = subframeInterval;
bool beepin;

uint64_t lastCycle;

uint8_t bufferDisp[MAX_BITDEPTH][CANVAS_HEIGHT][CANVAS_WIDTH/8];

const uint32_t bufferPlaneSize = CANVAS_HEIGHT*CANVAS_WIDTH/8;
volatile bool refreshing = false;
volatile bool bufferflip = false;

volatile uint32_t planescount = 0;
volatile uint32_t framescount = 0;
volatile uint32_t framesrefr = 0;

void IRAM_ATTR displayMatrixApplyBuf(uint8_t* arg, size_t size) {
  //digitalWrite(LAT, LOW);
  GPO &= ~(1 << LAT);

  const uint32_t mask = ~((SPIMMOSI << SPILMOSI) | (SPIMMOSI << SPILMISO));
  SPI1U1 = (SPI1U1 & mask) | (size*8-1 << SPILMOSI) | (size*8-1 << SPILMISO);

  uint32_t * dataPtr = (uint32_t*)arg;
  uint32_t * fifoPtr = (uint32_t*)&SPI1W0;
  for ( int i=0; i<(size+3)/4;i++ ){ *fifoPtr++ = dataPtr[i]; }
  SPI1CMD |= SPIBUSY; while(SPI1CMD & SPIBUSY){}

  //SPI.writeBytes(arg, size);
  //for (char k = 0; k < 8; k++) {
  //  SPI.write16(cmd<<8 | *arg++);
  //}
  GPO |= (1 << LAT);
  //digitalWrite(LAT, HIGH);
  //digitalWrite(LAT, LOW);
}

void IRAM_ATTR displayMatrixApplyAll(char cmd, char arg) {
  uint16_t bufr[8];
  for (char k = 0; k < 8; k++) {
    bufr[k] = arg<<8 | cmd;
  }
  displayMatrixApplyBuf((uint8_t*)bufr, 16);
}

volatile int flushcount;
volatile int framecount;
volatile int planecount=0;
volatile int rowcount;

const char planemaps[] PROGMEM = { 
  0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,6,
  0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,7,
  0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,6,
  0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,8,
};

int IRAM_ATTR displayMatrixFlush(int bitlimit, int bitextend, int mode=0){

  int pl = planecount++%8;
  if ( pl == 0 ){
    framecount++;
    //refreshing = false;
  }
  refreshing = false;
  if (pl == 7){
    pl = 8;
  }
  if (pl == 6){
    pl += pgm_read_byte(&planemaps[framecount&3]);
  }
  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_DECODEMODE, 0b00000000);
  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_SCANLIMIT, 0b1111);
  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_DISPLAYON, true);
  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_DISPLAYTEST, false);
  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_INTENSITY,31>>pl);
  for (char k = 0; k < 8; k++){
    uint16_t bufr[8];
    for(char l = 0; l < 4; l++){
      uint8_t a = pl<8?bufferDisp[pl][7-k][l]:0;
      bufr[3-l] = a<<8 | (k+1);
    }
    for(char l = 0; l < 4; l++){
      uint8_t a = pl<8?bufferDisp[pl][k+8][l]:0;
      a = ((a&0b11110000)>>4)|((a&0b00001111)<<4);
      a = ((a&0b11001100)>>2)|((a&0b00110011)<<2);
      a = ((a&0b10101010)>>1)|((a&0b01010101)<<1);
      bufr[l+4] = a<<8 | (k+1);
    }
    displayMatrixApplyBuf((uint8_t*)bufr, 16);
  }
  
  return 256;
}

void IRAM_ATTR interruptDisplayRow(){
  flushesPerFrame++;
  int k = displayMatrixFlush(bitlimit, bitextend, planeframe);
  timer0_write(lastCycle = ESP.getCycleCount() + delayval*k);
  //while((int)(lastCycle)-(int)(ESP.getCycleCount())<0){ lastCycle += delayval*k;}
  //timer0_write(lastCycle);
}

class MyMax7219 : public GFXcanvas8 {
  bool started = false;
public:
  MyMax7219(uint16_t w, uint16_t h);
  void updateImage();
  void begin();
  void initdisplay();
  void startdisplay();
  void display(bool);
  void setBrightness(uint8_t v);
  void setBrightness8(uint8_t v);
  void setDepth(uint8_t v);
  void blendPixel(int x, int y, uint16_t c, uint8_t d);
  static void alarm(bool beep);
  uint8_t getBrightness8();
  uint32_t color888(uint8_t r, uint8_t g, uint8_t b);
  int _depth = MAX_BITDEPTH;
};

MyMax7219::MyMax7219(uint16_t w, uint16_t h)
    : GFXcanvas8(w, h) {}

void MyMax7219::initdisplay(){
  SPI.begin();
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));

  Serial.println("SPI initialized");

  pinMode(LAT, OUTPUT);

  //this->fillScreen(0);
  Serial.println("Display filled");
  this->display(true);
  Serial.println("Display refreshed");

  Serial.println("Display initialized");

  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_DECODEMODE, 0b00000000);
  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_SCANLIMIT, 0b1111);
  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_DISPLAYON, true);
  displayMatrixApplyAll(DISPLAY_MATRIX_REGISTER_DISPLAYTEST, false);
}

void MyMax7219::startdisplay(){
  timer0_isr_init();
  //timer1_enable(TIM_DIV1,TIM_EDGE,TIM_LOOP);
  timer0_attachInterrupt(interruptDisplayRow);
  lastCycle = ESP.getCycleCount();
  timer0_write(lastCycle+=delayval); // 40fps, 640fps
  //timer1_write(delayval); // 40fps, 640fps
  Serial.println("Display started");
  started = true;
}

void MyMax7219::begin(){
  this->initdisplay();
  this->startdisplay();
}

void IRAM_ATTR MyMax7219::display(bool flush=false) {
  while (refreshing && !flush) {}
  uint8_t* bufferf = (uint8_t*)this->getBuffer();

  for (int y = 0; y < CANVAS_HEIGHT; y++) {
    for (int x = 0; x < CANVAS_WIDTH; x += 8) {
      uint32_t colpixl = 0;
      uint8_t* colbyte = (uint8_t*)&bufferDisp[0][y][0];
      uint8_t* colbyte_origin = colbyte+(x>>3);
      
      uint8_t buff[16];
      for(int i=0; i<8; i++){
        colpixl   = bufferf[y*_width+x+i];
        //colpixl  *= colpixl;
        //colpixl   = *(&lumConvTab[colpixl&255]);
        //colpixl  *= brightnessval+1;
        //colpixl >>= (i&1)?planedimA:planedimB;
        buff[i  ] = colpixl;// >> 16;
        //buff[i+8] = colpixl >> 8;
      }
      colbyte = colbyte_origin;
      for(int j=0; j<1; j++){
        uint64_t a;
        a = *((uint64_t*)&buff+j);
        a = (a & 0xaa55aa55aa55aa55) | (a & 0x5500550055005500) >> 7 | (a & 0x00aa00aa00aa00aa) << 7 ;
        a = (a & 0xcccc3333cccc3333) | (a & 0x3333000033330000) >> 14| (a & 0x0000cccc0000cccc) << 14;
        a = (a & 0xf0f0f0f00f0f0f0f) | (a & 0x0f0f0f0f00000000) >> 28| (a & 0x00000000f0f0f0f0) << 28;
        
        for (char i = 0; i < 8; i++){
          *colbyte = a >> ( 56 - 8*i );
          colbyte += bufferPlaneSize;
        }
      }
    }
  }
  /*
  for (char p = 0; p < 8; p++){
    for (char y = 0; y < 16; y++) {
      for (char x = 0; x < 32; x += 8) {
        char colbyte = 0, colpixl = 0;
        for (char z = 0; z < 8; z++) {
          colbyte <<= 1;
          colpixl = buffer[y*_width + x + z];
          colbyte |= ( colpixl >> (7-p) ) & 1;
        }
        bufferDisp[p][y][x/8] = p<7?colbyte:0;
      }
    }
  }
  */
  refreshing = true;
  //displayMatrixFlush(bitlimit, bitextend, planeframe);
}

void MyMax7219::setBrightness(uint8_t v){
  brightnessled = v;
}

void MyMax7219::setBrightness8(uint8_t v){
  brightnessval = v;
}

uint8_t MyMax7219::getBrightness8(){
  return brightnessval;
}

void MyMax7219::setDepth(uint8_t v){
  if( v ) _depth = v;
  else _depth = 16;
}

void IRAM_ATTR MyMax7219::blendPixel(int x, int y, uint16_t c, uint8_t d){
  if(d<255){
    uint16_t n = getPixel( x, y );
    uint16_t g = max(c>>8,c&255) * ( d + 1 );
    g = ( g + ( n & 255 ) * ( 256 - d ) ) >> 8;
    drawPixel(x, y, g);
  }else{
    drawPixel(x, y, max(c>>8,c&255));
  }
}

uint32_t MyMax7219::color888(uint8_t r, uint8_t g, uint8_t b){return g;}

void MyMax7219::alarm(bool beep){
  if(beepin!=beep){
    if(beep){
      //planeframe = 0;
      //planedimA = 2;
      //bitextend = 2;
      //pinMode(3,OUTPUT);
      //digitalWrite(3,LOW);
      beepin = true;
      Serial.println("Beep high!");
    }else{
      Serial.println("Beep low!");
      beepin = false;
      //planeframe = 1;
      //bitextend = 4;
      //planedimA = 0;
      //pinMode(3,INPUT_PULLUP);
      //if(digitalRead(3)&&0){
      //Serial.begin(115200);
      //}else{
      //pinMode(3,OUTPUT);
      //digitalWrite(3,LOW);
      //}
    }
  }
}
