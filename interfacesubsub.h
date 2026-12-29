/////////////////////////////////////
// TIME DATE CLOCK DRAW ROUTINE
/////////////////////////////////////
const char* namaHari[] = { "Ahad", "Senin", "Selasa", "Rabu", "Kamis", "Jum'at", "Sabtu", };
const char* namaBulanPend[] = { "Jan", "Feb", "Mar", "Apr", "Mei", "Jun", "Jul", "Agu", "Sep", "Okt", "Nov", "Des", };
const char* namaBulan[] = { "Januari", "Februari", "Maret", "April", "Mei", "Juni", "Juli", "Agustus", "September", "Oktober", "November", "Desember", };
const char *cbulan[] = { "Muharram","Safar","Rabiul Awal","Rabiul Akhir", "Jumadil Awal","Jumadil Akhir","Rajab", "Sya'ban","Ramadhan","Syawwal","Dzulkaidah","Dzulhijjah" };

void drawClock(int x, int y, tm t, int c, int m=-1){
  char buf[20];
  font_load(&font_kouzu5x8);

  float z, tt = (float)(millis()%4000)/4000*PI*2;
  sprintf(buf,"%02d",t.tm_hour);
  z = (sinf((float)(x+0)/32+tt)+1)/2*0.10+0.90; z *= z; z *= z;
  font_text(buf, x+ 0, y, hueRG(z*c,256));

  sprintf(buf,"%02d",t.tm_min );
  z = (sinf((float)(x+15)/32+tt)+1)/2*0.10+0.9; z *= z; z *= z;
  font_text(buf, x+15, y, hueRG(z*c,256));

  //sprintf(buf,"%02d",t.tm_sec );
  //z = (sinf((float)(x+30)/32+tt)+1)/2*0.25+0.75; z *= z; z *= z;
  //drawbigfont(buf, x+30, y, c?z*255:0);

  float a = (cosf((float)(m==-1?now_millis:m)/1000.f*2.f*PI)+1.f)/2.f; a *= a*c;
  font_text(":", x+11, y, hueRG(a,128));
  //drawbigfont(":", x+25, y, a*c);
}

void drawClockPlain(int x, int y, tm t, int c, int m=-1){
  char buf[20]; font_load(&font_kouzu5x8);
  sprintf(buf,"%02d",t.tm_hour); font_text(buf, x+ 0, y, hueRG(c,256));
  sprintf(buf,"%02d",t.tm_min ); font_text(buf, x+15, y, hueRG(c,256));
  if((m==-1?now_millis:m)<500) { font_text(":", x+11, y, hueRG(c,128)); }
}

void drawDate(int x, int y, tm t, int c){
  char buf[20]; font_load(&font_kouzu3x5);
  if(t.tm_mday<10) sprintf(buf,"%01d",t.tm_mday);
  else             sprintf(buf,"%02d",t.tm_mday);
  font_text(buf, x+ 0, y, 0x40FF);
  font_text(namaBulanPend[t.tm_mon], x+10, y, 0x40FF);
  sprintf(buf,"%02d",t.tm_year%100);
  font_text(buf, x+24, y, 0x40FF);
}

void drawDatePlain(int x, int y, tm t, int c){
  char buf[20]; font_load(&font_kouzu3x5);
  sprintf(buf,"%02d %02d   ",t.tm_mday,t.tm_mon+1);
  font_text(buf, x+ 0, y, hueRG(c,512));
  sprintf(buf,"      %02d",t.tm_year%100);
  font_text(buf, x+ 0, y, hueRG(c,512));
  sprintf(buf,"  /  /  ");
  font_text(buf, x+ 0, y, hueRG(c,192));
}

void drawMiniClock(int ox, int oy){
  char tt = (millis()%10240)/40;
  for(char x=0;x<48;x++){
    float k = (sint((x-tt)*4)+1.f)/2.f; k *= k; k *= k;
    int l = k*4.f;
    for(char y=0;y<16;y++){
      if(((x-y&31)==x-y))
        pixel(ox+((x-y)&31),oy+y,hueRG(l,(15-y)*32),255);
    }
  }
  char scry = (millis()>>8)%96;
  drawClock(ox+3, oy+8, timeinfo, 255 );

  font_load(&font_kouzu3x5);
  if (millis()%4000>2000){
    font_text(namaHari[timeinfo.tm_wday], ox+0, oy+0, hueRG(0xFF,512));
  }else{
    drawDate(ox+0, oy+0, timeinfo, 0xFF );
  }
  int t = (millis()%1000)*256/1000;

  for(int x=0;x<32;x++){
    float k = (sint(x*(256/32)-64+t)+1.f)/2.f;
    pixel(ox+x,6,hueRG(k*k*255,128));
  }
}

void drawMiniClockArabPlain(int ox, int oy, int t){
  if(t%12000<10000){
    font_load(&font_arab5x8);
    sprintf(buff,"%02d %02d",timeinfo.tm_hour,timeinfo.tm_min);
    font_text(buff,ox+16-font_width(buff)/2,oy+1,0xFFFF);
    if(now_millis%1000<500)
      font_text("    :  ",ox+16-font_width(buff)/2,oy+1,0xFF);

    switch((t%12000)/2000){
      case 0: // DD/MM/YY
      case 5:
        font_load(&font_arab3x5);
        sprintf(buff,"%02d/%02d/%02d",hijrinfo.day,hijrinfo.month,hijrinfo.year%100);
        font_text(buff, ox+16-font_width(buff)/2, oy+10, hueRG(255,256) );
        break;
      case 1: // HARI
        font_load(&font_arabhari);
        sprintf(buff,"%c",timeinfo.tm_wday+0x20);
        font_text(buff, ox+16-font_width(buff)/2, oy+10, hueRG(255,512) );
        break;
      case 2: // TARX: DD
        font_load(&font_arabname);
        sprintf(buff,"%c",0x20+7+12);
        font_text(buff, ox+32-font_width(buff), oy+10, hueRG(255,128) );
        font_load(&font_arab3x5);
        sprintf(buff,"%02d",hijrinfo.day);
        font_text(buff, ox, oy+10, 255 );
        break;
      case 3: // BULAN
        font_load(&font_arabname);
        sprintf(buff,"%c",hijrinfo.month+0x20+7-1);
        font_text(buff, ox+16-font_width(buff)/2, oy+10, hueRG(255,128) );
        break;
      case 4: // HIJR: YY
        font_load(&font_arabname);
        sprintf(buff,"%c",0x20+7+13);
        font_text(buff, ox, oy+10, 255 );
        font_load(&font_arab3x5);
        sprintf(buff,"%04d",hijrinfo.year);
        font_text(buff, ox+32-font_width(buff), oy+10, hueRG(255,384) );
        break;
    }
  }else{
    drawClockPlain(3+ox,  1+oy, timeinfo, 255 );
    drawDatePlain( 0+ox, 10+oy, timeinfo, 255 );
  }
}

void drawMiniClockArab(int ox, int oy){
  char buff[20];
  char tt = (millis()%10240)/40;
  for(char y=0;y<16;y++)
    for(char x=0;x<32;x++){
      float k = (sint((x+y-tt)*4)+1.f)/2.f; k *= k; k *= k;
      pixel(ox+x,oy+y,k*4.f,255);
     }
  font_load(&font_arab5x8);
  if(now_millis%1000<500)
    sprintf(buff,"%02d:%02d",timeinfo.tm_hour,timeinfo.tm_min);
  else
    sprintf(buff,"%02d %02d",timeinfo.tm_hour,timeinfo.tm_min);
  font_text(buff,ox+16-font_width(buff)/2,oy+8,255);

  if (millis()%4000>2000){
    font_load(&font_arabhari);
    sprintf(buff,"%c",timeinfo.tm_wday+0x20);
    font_text(buff, ox+16-font_width(buff)/2, oy+0, 255 );
  }else{
    font_load(&font_arab3x5);
    sprintf(buff,"%02d      ",hijrinfo.day);
    font_text(buff, ox+16-font_width(buff)/2, oy+0, hueRG(255,255));
    sprintf(buff,"      %02d",hijrinfo.year%100);
    font_text(buff, ox+16-font_width(buff)/2, oy+0, hueRG(255,512-64));
    font_load(&font_arabbulan);
    sprintf(buff,"%c",hijrinfo.month-1+0x20);
    font_text(buff, ox+16-font_width(buff)/2, oy+0, hueRG(255,64) );
  }

  double t = (double)millis()/1000;

  for(int x=0;x<32;x++){
    float k = (sinf((float)x/32*2*PI+(float)(millis()%1000)/1000*2*PI)+1)/2;
    pixel(ox+x,6,k*k*255);
  }
}

void drawSmallClock(int x, int y, tm t, int c, int m=-1){
  char buf[32];
  font_load(&font_kouzu3x5);
  sprintf(buf,"%02d %02d   ",t.tm_hour,t.tm_min);
  font_text(buf, x+ 0, y, hueRG(c,128));
  sprintf(buf,"      %02d",t.tm_sec);
  font_text(buf, x+ 0, y, hueRG(c,0));
  sprintf(buf,"  :  :  ");
  if((m==-1?now_millis:m)<500)
    font_text(buf, x+ 0, y, hueRG(c,512));
}

int drawMiniRunning(int ox, int oy, int32_t t, const char *s){
  if(millis()%4000 > 2000){
    drawSmallClock(ox+1,oy,timeinfo,255);
  }else{
    drawDate(ox,oy,timeinfo,255);
  }

  for(int x=0;x<32;x++){
    float k = (sinf((float)x/32*2*PI+(float)(millis()%2000)/2000*2*PI)+1)/2;
    pixel(ox+x,6,k*k*255);
  }
  int xx = t*40/1000;
  font_load(&font_kouzuMx8,2);
  font_setClip(ox, ox + 32);
  int ret = (((ox+32)*2-xx)+font_text(s, (ox+32)*2-xx, 8))/2;
  font_resetClip();
  return ret;
}


void display_jadwal_shalat_horizontal(float x, float y){
  // Imsak Subuh Suruq Dhuha Zuhur Ashar Mgrib Isya  
  // xx:xx xx:xx xx:xx xx:xx xx:xx xx:xx xx:xx xx:xx
  char buff[20];
  int dd = timeinfo.tm_mday-1;
  int mm = timeinfo.tm_mon;
  font_setClip(32, 128);
  for (int k=0; k<8; k++){
    int w = get_salah_time(mm,dd,k);
    bool blink = millis()%1000<500;
    bool insalahtime = remainder(now_time-salah_time,60*60*24)>60*20;
    int cst = (k==salah_idx)?((blink||insalahtime)*191+64):128;
    int csn = (k==salah_idx)?((blink||insalahtime)*191+64):128;
    sprintf(buff,"%02d:%02d",(w/60/60)%24,(w/60)%60);
    font_load(&font_kouzuNx8); font_text(buff,k*32+3+x,8,hueRG(csn,256));
    font_load(&font_kouzuNx6); font_text(prayTimesNameFull[(k%8)],k*32+3+x,0,hueRG(cst,512));
  }
  font_resetClip();
}

void draw_hourminsecpanel(){
  // Panel 0: draw hour, min, sec
  bool blink = (now_millis)%1000<500;
  font_drawfunc(&pixelvignet);
  font_load(&font_kouzu6x16); sprintf(buff,"%02d",timeinfo.tm_hour); font_text(buff,0,0 ,hueRG(255,512));
  font_drawfunc(&pixel);
  font_load(&font_kouzu6x8); sprintf(buff,"%02d",timeinfo.tm_min);   font_text(buff,18,0,hueRG(255,128));
  font_load(&font_kouzu6x7); sprintf(buff,"%02d",timeinfo.tm_sec);   font_text(buff,18,9,hueRG(255,0));
  font_load(&font_kouzu6x16); font_text(blink?":":" ",12,0,hueRG(255,256));
}


void drawDemo0(uint8_t offset){
  for(char y=0;y<16;y++)
    for(char x=0;x<32;x++)
      pixel(x,y,(x+offset+(y>>1)*32)&255);
}

void drawDemo1(int offset){
  for(char y=0;y<16;y+=4)
    for(char x=0;x<32;x++)
      pixel(x,y+((offset>>8)&3),offset&255);
}

void drawDemo2(uint8_t offset){
  for(char y=0;y<16;y++)
    for(char x=0;x<32;x++)
      pixel(x,y,255);
}

void drawDemo3(uint8_t offset){
  for(char y=0;y<16;y++)
    for(char x=0;x<32;x++)
      pixel(x,y,(255-x-offset-(y>>1)*32)&255);
}