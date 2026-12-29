#include "shalat.h"
#include "interfacesubsub.h"

/////////////////////////////////////
// SCREEN DRAW ROUTINE
/////////////////////////////////////

uint64_t lastTimeOTA = 0;
bool isOTAUploading(){
  return (lastTimeOTA != 0) && (millis() - lastTimeOTA < 5000); // 5s timeout
}

void display_debugmode(int mode, int value){
  lastTimeOTA = millis();
  update_time();
  display.fillScreen(display.color888(0,0,0));
  char buff[20];
  if(debug_mini_mode){
    sprintf(buff,"%s",WiFi.localIP().toString().c_str());
    buff[7] = 0;
    font_load(&font_kouzu3x5);
    font_text(buff,0+1,1,255);
    font_text(buff+8,32-font_width(buff+8),7,255);
  }else{
    drawClockPlain(3, 1, timeinfo, 255 );
    drawDatePlain(0, 10, timeinfo, 255 );
    int progressbarwidth = 80;
    int progressbarX = 32+48-progressbarwidth/2;
    int progressbarprog = value*progressbarwidth/100;
    switch(mode){
      case 0: // Title and IP
        if(strlen(matrixSettings.sm->message[2].message)>0){
          sprintf(buff,"%s",matrixSettings.sm->message[2].message);
        }else{
          sprintf(buff,"%s","MATRIX SOLUTIONS v0.2");
        }
        font_load(&font_kouzuNx6);
        font_text(buff,32+49-font_width(buff)/2,1,display.color888(0,255,0));
        sprintf(buff,"%s",WiFi.localIP().toString().c_str());
        font_load(&font_kouzu3x5);
        font_text(buff,32+48-font_width(buff)/2,9,display.color888(255,255,255));
        break;
      case 1: // Starting OTA...
        sprintf(buff,"Starting OTA...");
        font_load(&font_kouzuNx7);
        font_text(buff,32+48-font_width(buff)/2,4,display.color888(255,255,255));
        break;
      case 2: // Downloading %d\%%
        font_load(&font_kouzuNx7);
        sprintf(buff,"Downloading %d%%",value);
        font_text(buff,32+48-font_width(buff)/2,1,display.color888(255,255,255));
        font_text("Downloading",32+48-font_width(buff)/2,1,display.color888(0,255,0));
        display.drawRect(progressbarX-1, 9,progressbarwidth+2,6,display.color888(255,255,255));
        display.fillRect(progressbarX  ,10,progressbarprog   ,4,display.color888(0,255,0));
        break;
      case 3: // OTA Complete! Restarting
        sprintf(buff,value<100?"OTA Fail!":"OTA Complete!");
        font_load(&font_kouzuNx6);
        font_text(buff,32+48-font_width(buff)/2,1,value<100?display.color888(255,0,0):display.color888(0,255,0));
        sprintf(buff,"restarting...");
        font_load(&font_kouzuNx6);
        font_text(buff,32+48-font_width(buff)/2,9,display.color888(255,255,0));
        break;
      default: break;
      
    }
  }
  //display.setDepth(1);
  display.display(true);
  //display.setDepth(0);
}

void display_demo_judul(int x, int y, int t) {
  int brt = t < 0 ? (1.f - clamp(-(float)t * 0.001f - 1.f)) * 255 : clamp((float)t * 0.001f - 1.f) * 255;
  int allt = hueRG(brt, 0);

  if ( true || matrixSettings.ls->vsync ) {
    // Sub-pixel 8.8 fixed-point position (32 px/sec, period 8 px = 2048 sub-units)
    int pos  = (int)((millis() * 32ULL * 256ULL) / 1000ULL) & 2047;
    int s0   = pos >> 8;
    int s1   = (s0 + 1) & 7;
    int frac = pos & 255;
    int a0   = 255 - frac;
    int a1   = frac;

    // Horizontal top & bottom borders (k in 0..95)
    for (int k = s0; k < 96; k += 8) {
      pixel(x + 32 + k,        y,      allt, a0);
      pixel(x + 32 + (95 - k), 15 + y, allt, a0);
    }
    for (int k = s1; k < 96; k += 8) {
      pixel(x + 32 + k,        y,      allt, a1);
      pixel(x + 32 + (95 - k), 15 + y, allt, a1);
    }

    // Vertical right & left borders (k in 0..15)
    for (int k = s0; k < 16; k += 8) {
      pixel(x + 32 + 95, y + k,      allt, a0);
      pixel(x + 32,      15 - k + y, allt, a0);
    }
    for (int k = s1; k < 16; k += 8) {
      pixel(x + 32 + 95, y + k,      allt, a1);
      pixel(x + 32,      15 - k + y, allt, a1);
    }
  } else {
    // Crisp integer stepping when vsync is off
    int s = (millis() * 32 / 1000) % 8;
    for (int k = s; k < 96; k += 8) { pixel(x + 32 + k, y, allt); pixel(x + 32 + 95 - k, 15 + y, allt); }
    for (int k = s; k < 16; k += 8) { pixel(x + 32 + 95, y + k, allt); pixel(x + 32, 15 - k + y, allt); }
  }
  //  . . . . . . . . . . . . //
  //  -       LANGGAR       - //
  //  -     AL-MUKARRAM     - //
  //  ' ' ' ' ' ' ' ' ' ' ' ' //
  char buffA[32], buffB[32];
  char *textA = buffA, *textB = buffB;
  sprintf(buffA,"%s",namaHari[timeinfo.tm_wday]);
  sprintf(buffB,"%d %s %d",timeinfo.tm_mday,namaBulan[timeinfo.tm_mon],timeinfo.tm_year+1900);
  if(strlen(matrixSettings.sm->message[0].message)>0){
    textA = matrixSettings.sm->message[0].message;
    textB = matrixSettings.sm->message[1].message;
  }
  //static char textA[] = "LANGGAR";
  //static char textB[] = "AL-ANSHAR";
  //static char textA[] = "LKSA AMANAH";
  //static char textB[] = "BIRAYANG";
  
  //static char textA[] = "MADRASAH ALIYAH";
  //static char textB[] = "NEGERI 3 HST";
  font_load(&font_kouzu5x6);
  font_string_motion(
    font_drawarg(textA,x+32+48-font_width(textA)/2,2,hueRG(255,256),255),
    t<0?font_motionarg(
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -ease_out(clamp(t))*16; },
      [](float t)->float{ return -(clamp(t))*255.; },
      [](float t)->float{ return 0.f; },
      0.2f, (float)-t*0.001
    ):font_motionarg(
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -ease_out(clamp(1.-t))*16; },
      [](float t)->float{ return -(clamp(1.-t))*255; },
      [](float t)->float{ return 0.f; },
      0.2f, (float)t*0.001
    )
  );
  {}
  font_load(&font_kouzu4x5);
  font_string_motion(
    font_drawarg(textB,x+32+48-font_width(textB)/2,9,hueRG(255,512),255),
    t<0?font_motionarg(
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return ease_out(clamp(t))*16; },
      [](float t)->float{ return -(clamp(t))*255; },
      [](float t)->float{ return 0.f; },
      0.1f, (float)-t*0.001-.5f
    ):font_motionarg(
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return ease_out(clamp(1.-t))*16; },
      [](float t)->float{ return -(clamp(1.-t))*255; },
      [](float t)->float{ return 0.f; },
      0.1f, (float)t*0.001-.5f
    )
  );
  {}
}
void display_demo_alamat(int x, int y, int t){
  //                          //
  //  LANGGAR AL-MUKARRAM     //
  //  Telaga Sari Birayang    //
  //                          //
  char buffA[32], buffB[32];
  sprintf(buffA,"%s","Laa ilaaha illa Allah");
  sprintf(buffB,"%s","Muhammad Rasuulullaah");
  char *textA = buffA, *textB = buffB;
  if(strlen(matrixSettings.sm->message[2].message)>0){
    textA = matrixSettings.sm->message[2].message;
    textB = matrixSettings.sm->message[3].message;
  }
  //static char textA[] = "LANGGAR AL-ANSHAR";
  //static char textB[] = "Aluan Besar, Batu Benawa";
  //static char textA[] = "Langgar Al-Mukarramah";
  //static char textB[] = "Desa Durian Lunjuk";
  //static char textA[] = "MAN 3 Hulu Sungai Tengah";
  //static char textB[] = "Birayang, Batang Alai Sel.";
  font_load(&font_kouzuNx6);
  //font_text(textA,x+32+48-font_width(textA)/2,1,255);
  font_string_motion(
    font_drawarg(textA, x+32+49-font_width(textA)/2, y+1, hueRG(255,256)),
    t<0?font_motionarg(
      [](float t)->float{ return -ease_out(clamp(t))*128; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -(clamp(t))*255.f; },
      0.05f, (float)-t*0.001-0.f
    ):font_motionarg(
      [](float t)->float{ return ease_out(clamp(1.-t))*128; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -(1.-clamp(t))*255.f; },
      0.05f, (float)t*0.001-0.f
    )
  );
  {}
  font_load(&font_kouzuNx5);
  //font_text(textB,x+32+48-font_width(textB)/2,9,255);
  font_string_motion(
    font_drawarg(textB, x+32+48-font_width(textB)/2, y+9, hueRG(255,512)),
    t<0?font_motionarg(
      [](float t)->float{ return -ease_out(clamp(t))*128; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -(clamp(t))*255.f; },
      0.05f, (float)-t*0.001-0.5f
    ):font_motionarg(
      [](float t)->float{ return ease_out(clamp(1.-t))*128; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -(1.-clamp(t))*255.f; },
      0.05f, (float)t*0.001-0.5f
    )
  );

  display.fillRect(0,0,32,16,display.color888(0,0,0));
  drawClockPlain(x+3, y+1, timeinfo, 255 );
  drawDatePlain(x+0, y+10, timeinfo, 255 );
  {}
}

void draw_salahpanel(int t, int f){
  const char* text0 = "Waktu";
  const char* text2 = prayTimesNameShort[salah_idx];
  const char* text1 = "Jelang";
  const char* text3 = prayTimesNameFull[(salah_idx+1)%8];
  char buff[32];
  float a0, a1;
  // Panel 0: draw hour, min, sec
  draw_hourminsecpanel();
  bool blink = (now_millis)%1000<500;
  // Panel 1: current salah time
  float tf = (float)t*0.001;
  float ff = (float)f*0.001;
  a0 = ease_out(1.f-clamp(tf     )+clamp(ff     ))*16;
  a1 = ease_out(1.f-clamp(tf-0.25)+clamp(ff-0.25))*16;
  font_load(&font_kouzuNx6); font_text(text0,32*1+16-font_width(text0)/2,0-a0,hueRG(255,512)); // Waktu
  font_load(&font_kouzuNx8); font_text(text2,32*1+16-font_width(text2)/2,8+a1,hueRG(255,256)); // Magrb
  // Panel 2: incoming next salah time remaining
  int r = remainder(salah_next-now_time,60*60*24);
  if(r<60*60){
    sprintf(buff,blink?"%02d:%02d":"%02d %02d",r/60,r%60);
  }else{
    sprintf(buff,blink?"%d:%02d:%02d":"%d %02d %02d",r/60/60,(r/60)%60,r%60);
  }
  a0 = ease_out(1.f-clamp(tf-.5 )+clamp(ff-.5 ))*16;
  a1 = ease_out(1.f-clamp(tf-.75)+clamp(ff-.75))*16;
  font_load(&font_kouzuNx6); font_text(text1,32*2+16-font_width(text1)/2,0-a0,hueRG(255,512)); // Jelang
  font_load(&font_kouzuNx6); font_text(buff,32*2+16-font_width(buff)/2,9+a1,hueRG(255,192));
  
  // Panel 3: incoming next salah time and name
  sprintf(buff,"%02d:%02d",(salah_next/60/60)%24,(salah_next/60)%60);
  a0 = ease_out(1.f-clamp(tf-1.  )+clamp(ff-1.  ))*16;
  a1 = ease_out(1.f-clamp(tf-1.25)+clamp(ff-1.25))*16;
  font_load(&font_kouzuNx6); font_text(text3,32*3+16-font_width(text3)/2,0-a0,hueRG(255,512));
  font_load(&font_kouzuNx8); font_text(buff,32*3+16-font_width(buff)/2,8+a1,hueRG(255,256));
}

void display_semua_tanggal_waktu(int x, int y, int t){
  char buf[32];

  // tanggal masehi
  font_load(&font_kouzuNx6);
  font_drawfunc(&pixelvignet);
  sprintf(buf,"%d  %s  %04d",timeinfo.tm_mday,namaBulan[timeinfo.tm_mon],timeinfo.tm_year+1900);
  font_string_motion(
    font_drawarg(buf, x+32+48-font_width(buf)/2, y+0, 255),
    t<0?font_motionarg(
      [](float t)->float{ return ease_out(clamp(t))*128; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -(clamp(t))*255.f; },
      0.05f, (float)-t*0.001-0.f
    ):font_motionarg(
      [](float t)->float{ return -ease_out(clamp(1.-t))*128; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -(1.-clamp(t))*255.f; },
      0.05f, (float)t*0.001-0.f
    )
  );
  {}
  // tanggal hijriah
  font_load(&font_kouzuNx6);
  sprintf(buf,"%d  %s  %04d",hijrinfo.day,cbulan[hijrinfo.month-1],hijrinfo.year);
  font_string_motion(
    font_drawarg(buf, x+32+48-font_width(buf)/2, y+8, 255),
    t<0?font_motionarg(
      [](float t)->float{ return ease_out(clamp(t))*128; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -(clamp(t))*255.f; },
      0.05f, (float)-t*0.001-0.5f
    ):font_motionarg(
      [](float t)->float{ return -ease_out(clamp(1.-t))*128; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return 0.f; },
      [](float t)->float{ return -(1.-clamp(t))*255.f; },
      0.05f, (float)t*0.001-0.5f
    )
  );
  {}
  font_drawfunc(&pixel);
  display.fillRect(0,0,32,16,display.color888(0,0,0));
  font_load(&font_kouzuNx6);
  font_text(namaHari[timeinfo.tm_wday], x+16-font_width(namaHari[timeinfo.tm_wday])/2, y+0, 255 );
  drawClock(x+3, y+7, timeinfo, 255 );
  //sprintf(buf,"%d",timeinfo.tm_mday); // tanggal
  //font_text(buf, x+46-font_width(buf), y+0, 255);
  //sprintf(buf,"%s",namaBulan[timeinfo.tm_mon]); // bulan
  //font_text(buf, x+77-font_width(buf)/2, y+0, 255);
  //sprintf(buf,"%04d",timeinfo.tm_year+1900); // tahun
  //font_text(buf, x+128-font_width(buf), y+0, 255);
  //sprintf(buf,"%d",hijrinfo.day); // tanggal
  //font_text(buf, x+46-font_width(buf), y+8, 255);
  //sprintf(buf,"%s",cbulan[hijrinfo.month-1]); // bulan
  //font_text(buf, x+77-font_width(buf)/2, y+8, 255);
  //sprintf(buf,"%04d",hijrinfo.year); // tahun
  //font_text(buf, x+128-font_width(buf), y+8, 255);
}

int display_running_judul(const char *s, int ox, int oy){
  font_load(&font_segoeui8p);
  font_setClip(32, 128);
  font_drawfunc(&pixelvignet);
  font_text(s,ox,oy+1,255);
  font_drawfunc(&pixel);
  font_resetClip();
  return ox+font_width(s);
}

#include "hadis_quran.h"
int hadis_harian_idx = 0;
int quran_harian_idx = 0;

int draw_jadwalsholatrunning(int t, const char *s, int e){
  char buff[16];
  char buf2[16];

  int dd = timeinfo.tm_mday-1;
  int mm = timeinfo.tm_mon;
  int cb = max(255-255*e/1000,0);

  font_load(&font_kouzuNx8);
  int strxlen = font_width(s);
  float ox = ((float)t*30/1000);
  font_setClip(32, 128);
  font_drawfunc(&pixelvignet);
  font_string(font_drawarg(s,144-fmod(ox,strxlen+144),8,255,cb));
  font_drawfunc(&pixel);
  font_resetClip();
  ox = 144-ox+strxlen;


  int k = (t/6000)%8;
  int l = t%6000;
  int w = get_salah_time(mm,dd,k);
  const char *shalat = prayTimesNameFull[(k%8)];
  sprintf(buff,"%02d:%02d",(w/60/60)%24,(w/60)%60);
  sprintf(buf2,"%s  %s",shalat,buff);
  float lf = (float)l*0.001f;
  float m = (l<5000?ease_out(1.f-clamp(lf)):ease_out(clamp(lf-5.)))*96.f;
  int n = 0;
  /*
  int n = ox<0?ease_inout(clamp((float)-ox/15.f))*5:0;
  if(ox<-20){
    n -= 1;
    font_load(&font_kouzu5x8);
  }else{
    font_load(&font_kouzu5x6);
  }
  */
  font_load(&font_kouzu5x6);
  font_string(font_drawarg(shalat,32+48-font_width(buf2)/2-m,n,hueRG(255,512),cb));
  font_string(font_drawarg(buff,32+48+font_width(buf2)/2-font_width(buff)+m,n,hueRG(255,256),cb));

  return ox;
}

void draw_currentsalahtime(int x, int y, int d){
  const char* text0 = "Waktu";
  const char* text2 = prayTimesNameShort[salah_idx];
  font_load(&font_kouzuNx6); font_text(text0,x+16-font_width(text0)/2,0+y, 255, d); // Waktu
  font_load(&font_kouzuNx8); font_text(text2,x+16-font_width(text2)/2,8+y, 255, d); // Magrb
}

float display_running_panjang2(const char *s, float ox, float oy) {
  font_load(&font_kouzu6x16);
  font_setClip(32, 128);
  font_drawfunc(&pixelvignet);
  font_text(s, ox, oy, 255);
  font_drawfunc(&pixel);
  font_resetClip();
  return ox + font_width(s);
}