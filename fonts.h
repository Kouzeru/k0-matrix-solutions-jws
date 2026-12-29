#pragma GCC optimize ("O2")

struct font_1b8p { const uint8_t *data; const uint16_t *pos; };
struct font_1b16p { const uint16_t *data; const uint16_t *pos; };
struct font_1b32p { const uint32_t *data; const uint16_t *pos; };
struct font_2b8p { const uint16_t *data; const uint16_t *pos; };
struct font_2b16p { const uint32_t *data; const uint16_t *pos; };
struct font_2b32p { const uint64_t *data; const uint16_t *pos; };

#include "fonts/font_segoeui8p.h"
#include "fonts/font_kouzu3x5.h"
#include "fonts/font_kouzu4x5.h"
#include "fonts/font_kouzu5x6.h"
#include "fonts/font_kouzu5x8.h"
#include "fonts/font_kouzu6x7.h"
#include "fonts/font_kouzu6x8.h"
#include "fonts/font_kouzu6x16.h"
#include "fonts/font_kouzuNx5.h"
#include "fonts/font_kouzuNx6.h"
#include "fonts/font_kouzuNx7.h"
#include "fonts/font_kouzuNx8.h"
#include "fonts/font_kouzuMx8.h"
#include "fonts/font_arab3x5.h"
#include "fonts/font_arab5x8.h"
#include "fonts/font_arabhari.h"
#include "fonts/font_arabbulan.h"
#include "fonts/font_arabname.h"
#include "fonts/icon_checklist.h"
#include "fonts/icon_alarm.h"

struct font_1b8p font_current;
int font_bytesize = 1;
int font_bitdepth = 1;
int font_bitmask = 0b1;
int font_unitvalue = 0xFF;
int font_xstrip = 1;
int font_clipMinX = 0;
int font_clipMaxX = CANVAS_WIDTH;

void font_setClip(int minX = 0, int maxX = CANVAS_WIDTH){
  font_clipMinX = max(0, minX);
  font_clipMaxX = min(CANVAS_WIDTH, maxX);
}

void font_resetClip(){
  font_clipMinX = 0;
  font_clipMaxX = CANVAS_WIDTH;
}

// loads the font
void font_load(const struct font_1b8p *font, int xstrip=1){
  font_current = *((struct font_1b8p*)font);
  font_bytesize = 1;
  font_bitdepth = 1;
  font_bitmask = 0b1;
  font_unitvalue = 0xFF;
  font_xstrip = xstrip;
}
void font_load(const struct font_1b16p *font, int xstrip=1){
  font_current = *((struct font_1b8p*)font);
  font_bytesize = 2;
  font_bitdepth = 1;
  font_bitmask = 0b1;
  font_unitvalue = 0xFF;
  font_xstrip = xstrip;
}
void font_load(const struct font_2b16p *font, int xstrip=3){
  font_current = *((struct font_1b8p*)font);
  font_bytesize = 4;
  font_bitdepth = 2;
  font_bitmask = 0b11;
  font_unitvalue = 0x55;
  font_xstrip = xstrip;
}

bool isPointerInFlash(const void* ptr) {
    return ((uintptr_t)ptr >= 0x40200000);
}

void pixel(int x, int y, int c, int d); // set Pixel
void (*font_pixel)(int, int, int, int) = &pixel; 

// sets what functin is used to draw pixl for font drawing
void font_drawfunc(void (*func)(int,int,int,int)){
  font_pixel = func; 
}

// draw character ch, returns character width
int IRAM_ATTR font_draw(char ch, float x, float y, int c=255, int d=255){
  // Check for printable characters
  if( ch >= 32 && ch < 127 ){
    // Font pointer and length
    int o = pgm_read_word(&font_current.pos[ch-32]);
    int l = pgm_read_word(&font_current.pos[ch-31])-o;
    int m = font_bytesize*8;
    // Boundary check within clip region
    int ox = (int)x - (x < (int)x);
    if((ox + l)/font_xstrip < font_clipMinX) return l;
    if((ox + 0)/font_xstrip >= font_clipMaxX) return l;
    int oy = (int)y - (y < (int)y);
    int fx = x*256-ox*256;
    int fy = y*256-oy*256;
    uint32_t alpha_scale = font_unitvalue * (d + 1);

    for(int j=0, i=o*font_bytesize; j<=l; j++, ox++){
      if( ( ox % font_xstrip ) == 0 ){
        int oxr = ox/font_xstrip;
        if (oxr < font_clipMinX) { i += font_bytesize; continue; }
        if (oxr >= font_clipMaxX) break;

        if( fy ){
          // Full 2D bilinear (fx + fy)
          uint32_t a = 0;
          uint32_t b = 0;
          int n = 0;
          for(int z=0; z<font_bytesize; z++, i++){
            a = ( a >> 8 ) | ((j>0?pgm_read_byte(&font_current.data[i-font_bytesize]):0)<<24);
            b = ( b >> 8 ) | ((j<l?pgm_read_byte(&font_current.data[i              ]):0)<<24);
          }
          a >>= 32 - m;
          b >>= 32 - m;
          for(int k=0; k<=m; k+=font_bitdepth, n++){
            int p = k>0?(( a >> (k-font_bitdepth) ) & font_bitmask):0;
            int q = k>0?(( b >> (k-font_bitdepth) ) & font_bitmask):0;
            int v = k<m?(( a >> (k              ) ) & font_bitmask):0;
            int w = k<m?(( b >> (k              ) ) & font_bitmask):0;
            if( w + v + p + q ){
              p = p * alpha_scale >> 8;
              q = q * alpha_scale >> 8;
              v = v * alpha_scale >> 8;
              w = w * alpha_scale >> 8;
              q = ( q * (256-fx) + p * fx ) >> 8;
              w = ( w * (256-fx) + v * fx ) >> 8;
              w = ( w * (256-fy) + q * fy ) >> 8;
              (*font_pixel)(oxr,oy+n,c,w);
            }
          }
        }
        else if( fx ){
          // Fast 1D horizontal sub-pixel (fy == 0)
          uint32_t a = 0;
          uint32_t b = 0;
          int n = 0;
          switch((font_bytesize-1)&3){
            case 0:
              a = (j > 0 ? pgm_read_byte(&font_current.data[i-1]) : 0) << 24;
              b = (j < l ? pgm_read_byte(&font_current.data[i  ]) : 0) << 24;
              i += 1; break;
            case 1:
              a = (j > 0 ? pgm_read_word_unaligned(&font_current.data[i-2]) : 0) << 16;
              b = (j < l ? pgm_read_word_unaligned(&font_current.data[i  ]) : 0) << 16;
              i += 2; break;
            case 3:
              a = (j > 0 ? pgm_read_dword_unaligned(&font_current.data[i-4]) : 0);
              b = (j < l ? pgm_read_dword_unaligned(&font_current.data[i  ]) : 0);
              i += 4; break;
          }
          a >>= 32 - m;
          b >>= 32 - m;
          int fx_inv = 256 - fx;
          for(int k=0; k<m; k+=font_bitdepth, n++){
            int v = ( a >> k ) & font_bitmask;
            int w = ( b >> k ) & font_bitmask;
            if( v | w ){
              uint32_t out = ((uint32_t)(w * fx_inv + v * fx) * alpha_scale) >> 16;
              (*font_pixel)(oxr,oy+n,c,out);
            }
          }
        }
        else {
          // Fastest integer-aligned path (fx == 0 && fy == 0)
          uint32_t b = 0;
          int n = 0;
          switch((font_bytesize-1)&3){
            case 0: b = (j < l ? pgm_read_byte(&font_current.data[i]) : 0) << 24; i += 1; break;
            case 1: b = (j < l ? pgm_read_word_unaligned(&font_current.data[i]) : 0) << 16; i += 2; break;
            case 3: b = (j < l ? pgm_read_dword_unaligned(&font_current.data[i]) : 0); i += 4; break;
          }
          b >>= 32 - m;
          for(int k=0; k<m; k+=font_bitdepth, n++){
            int w = ( b >> k ) & font_bitmask;
            if( w ){
              w = w * alpha_scale >> 8;
              (*font_pixel)(oxr,oy+n,c,w);
            }
          }
        }
      }
      else {
        i += font_bytesize;
      } 
    }
    return l;
  }else{
    return 0;
  }
}

// draw string with direct arguments passed, returns string width
int IRAM_ATTR font_text(const char *s, float ox, float oy, int c=255, int d=255){
  int x = 0, ix = (int)ox;
  bool inflash = isPointerInFlash(s); 
  for(int i=0, ch; ch = inflash?pgm_read_byte(&s[i]):s[i]; i++){
    x += font_draw ( ch, ox+x, oy, c, d); 
    if( ( ix + x ) / font_xstrip >= font_clipMaxX) break;
  }
  return x;
}

struct font_drawargs{
  const char *string;
  float offset_x;
  float offset_y;
  int color_v;
  int blend_v;
};

struct font_drawargs font_drawarg(
  const char *string,
  float offset_x = 0,
  float offset_y = 0,
  int color_v = 255,
  int blend_v = 255
  ){
  struct font_drawargs args = { 
    string, offset_x, offset_y, color_v, blend_v
  }; 
  return args;
}

int font_string(struct font_drawargs a){
  return font_text(a.string, a.offset_x, a.offset_y, a.color_v, a.blend_v);
}

float font_zerof(float t){ return 0; }

struct font_motionargs {
  float (*t_func_x)(float); // easing function for x
  float (*t_func_y)(float); // easing function for y
  float (*t_func_c)(float); // easing function for c
  float (*t_func_d)(float); // easing function for d
  float t_interval; // interval interletters
  float t_start; // start timer
};

struct font_motionargs font_motionarg(
  float (*t_func_x)(float) = font_zerof,
  float (*t_func_y)(float) = font_zerof,
  float (*t_func_c)(float) = font_zerof,
  float (*t_func_d)(float) = font_zerof,
  float t_interval = 0.f,
  float t_start = 1.f
){
  struct font_motionargs args = {
    t_func_x, t_func_y, t_func_c, t_func_d, t_interval, t_start
  };
  return args;
}

int font_string_motion(struct font_drawargs a, struct font_motionargs b){
  int x = 0; 
  bool inflash = isPointerInFlash(a.string);
  for(int i=0, ch; ch = inflash?pgm_read_byte(&a.string[i]):a.string[i]; i++){
    float ts = b.t_start-b.t_interval*i;
    float ox = a.offset_x + b.t_func_x(ts) + x;
    float oy = a.offset_y + b.t_func_y(ts);
    int c  = a.color_v + b.t_func_c(ts);
    int d  = a.blend_v + b.t_func_d(ts);
    x += font_draw ( ch, ox, oy, c, d);
  }
  return x;
}

int font_width(const char *s){
  int x = 0; 
  bool inflash = isPointerInFlash(s);
  for(int i=0, ch; ch = inflash?pgm_read_byte(&s[i]):s[i]; i++){
    if( ch >= 32 && ch < 127 ){
      int p = pgm_read_word(&font_current.pos[ch-32]);
      x += pgm_read_word(&font_current.pos[ch-31])-p;
    }
  }
  return x;
}