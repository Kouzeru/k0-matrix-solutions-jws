#include "pic1b.h"
#include "pic2b.h"
#include "wsqrt.h"
static uint8_t pixelBrightnessValue = 255;
void pixelBrightness(uint8_t v){
  pixelBrightnessValue = v;
}

uint16_t hueRG(uint8_t c, int h){
  // triangle wave function 0 to 512
  int sign = (h>>9)&1;
  h = (h^(-sign))&511;
  h += sign;
  // hue r and g
  int r = (c*(min(512-h,256)))>>8;
  int g = (c*(min(    h,256)))>>8;
  return ( r << 8 ) | g;
}

void IRAM_ATTR pixel(int x, int y, int c, int d=255){
  int r = ((c>> 8)*(pixelBrightnessValue+1))>>8;
  int g = ((c&255)*(pixelBrightnessValue+1))>>8;
  if(!debug_color_mode){
    r = max(r,g);
    g = r;
  }
  display.blendPixel(x,y,(r<<8)|g,d);
}

void pixeloutline(int x, int y, int c, int d=255){
  pixel(x+1,y,c,d);
  pixel(x,y+1,c,d);
  pixel(x-1,y,c,d);
  pixel(x,y-1,c,d);
}

void IRAM_ATTR pixelvignet(int x, int y, int c, int d=255){
  if( x > 31 ){
    if( x-31<8){ d = ((x- 31)*d)>>3; }
    if(128-x<8){ d = ((128-x)*d)>>3; }
  }
  //pixel(x,y,c,d);
  int r = (pgm_read_word(&wsqrt[((   y)<<4)+8])*c)>>16;
  int g = (pgm_read_word(&wsqrt[((15-y)<<4)+8])*c)>>16;
  //r = ((r*(d+1))>>8); g = ((g*(d+1))>>8);
  //pixel(x,y,(r<<8)|g,255);
  pixel(x,y,(r<<8)|g,d);
}

float clamp(float x){ return max(min(x,1.f),0.f); }
float ease_in(float x){ return 1.f-(1.f-x)*(1.f-x); }
float ease_out(float x){ return x*x; }
float ease_inout(float x){ return 3.f*x*x - 2.f*x*x*x; }

template <typename T> void canvas_pic1b(const T *img, int ox=0, int oy=0, int d=255){
  for(int x=0, i=0; x<128; x++)
    for(int y=0; y<sizeof(T)*8; y+=8, i++){
      uint64_t d1=pgm_read_byte((uint8_t*)img+i          );
      for(int k=0; k<8; k++)
        pixel(ox+x,oy+y+k,((d1>>(k))&1)*0xFF,255);
    }
}

template <typename T> void canvas_pic2b(const T *img, float ox=0, float oy=0, int d=255){
  int ix = (int)floor(ox);
  int iy = (int)floor(oy);
  int fx = ox*256-ix*256;
  int fy = oy*256-iy*256;
  if(fx || fy){ // antialiased here
    for(int x=0, i=0; x<128; x++){
      for(int y=0; y<sizeof(T)*8; y+=8, i++){
        uint64_t d1=pgm_read_byte((uint8_t*)img+i          );
        uint64_t d2=pgm_read_byte((uint8_t*)img+i+sizeof(T));
        for(int k=0; k<8; k++)
          pixel(ix+x,iy+y+k,((d1>>k)&1)*0xFF+((d2>>k)&1)*0xFF00,255);
      }
      i += sizeof(T);
    }
  }else{
    for(int x=0, i=0; x<128; x++){
      for(int y=0; y<sizeof(T)*8; y+=8, i++){
        uint64_t d1=pgm_read_byte((uint8_t*)img+i          );
        uint64_t d2=pgm_read_byte((uint8_t*)img+i+sizeof(T));
        for(int k=0; k<8; k++)
          pixel(ix+x,iy+y+k,((d1>>k)&1)*0xFF+((d2>>k)&1)*0xFF00,255);
      }
      i += sizeof(T);
    }
  }
}