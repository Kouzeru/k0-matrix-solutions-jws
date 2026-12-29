#include "interfacesub.h"
#include "text_editor_carousel.h"

int demo_now = -4;
int demo_last = -999;
int demo_arg0, demo_arg1, demo_arg2, demo_arg3;
int demo_arg4, demo_arg5, demo_arg6, demo_arg7;
static char running_buff[512]; // Retains data between frames

int32_t getLightPowerElapsedMs() {
  if (!lightPower.enabled || lightPower.durationMinutes == 0) return -1;
  int nowMins = timeinfo.tm_hour * 60 + timeinfo.tm_min;
  int startMins = lightPower.startHour * 60 + lightPower.startMinute;
  int diffMins = (nowMins - startMins + 1440) % 1440; // Wraps across midnight cleanly
  if (diffMins >= (int)lightPower.durationMinutes) return -1;
  return (int32_t)(diffMins * 60 + timeinfo.tm_sec) * 1000 + (now_millis % 1000);
}

void draw_quiet_screen(int32_t elapsedMs, const char* labelText, bool mini, int ox = 0, int oy = 0) {
  pixelBrightness(255);
  float tf = (float)(elapsedMs % 4000) * 0.001f;
  draw_particles(millis());

  if (!mini) {
    font_load(&font_kouzuNx7);
    font_string_motion(
      font_drawarg(labelText, 32 + 48 - font_width(labelText) / 2, 4, hueRG(255, 384), 255),
      font_motionarg(
        [](float t) -> float { return 0.f; },
        [](float t) -> float { return 0.f; },
        [](float t) -> float { return -192.f * (1.f - cosf(t * 3.1416f * 0.5f)) * 0.5f; },
        [](float t) -> float { return 0.f; },
        0.1f, tf
      )
    );
    drawClockPlain(0 + 3, 0 + 1, timeinfo, 64 + 192 * (1.f - cosf((tf + 2.f / 3.f) * 3.1416f)) * 0.5f);
    drawDatePlain(0 + 0, 0 + 10, timeinfo, 64 + 192 * (1.f - cosf((tf + 4.f / 3.f) * 3.1416f)) * 0.5f);
  } else {
    font_load(&font_kouzuNx6);
    font_string_motion(
      font_drawarg(labelText, ox + 16 - font_width(labelText) / 2, oy, hueRG(255, 384), 255),
      font_motionarg(
        [](float t) -> float { return 0.f; },
        [](float t) -> float { return 0.f; },
        [](float t) -> float { return -192.f * (1.f - cosf(t * 3.1416f * 0.5f)) * 0.5f; },
        [](float t) -> float { return 0.f; },
        0.1f, tf
      )
    );
    drawClockPlain(ox + 3, oy + 8, timeinfo, 63 + 192 * (1.f - cosf((tf + 1.f) * 3.1416f)) * 0.5f);
  }
}

void draw_main(int32_t t){
  char buff[32];
  char hari[16];
  struct hijri_date hijr;

  uint8_t waktu_highlight = 0;
  bool waktu_tiba = false;
  int x;
  float tf, tt;
  int nowsalahdiff = remainder(now_time-salah_time,60*60*24)*1000+now_millis;
  char salahAlarmDuration[] = { 10, 15, 2, 2, 10, 7, 4, 5, };  // Menit2 alarm bunyi
  
  // Shalat reminder overlay
  // IMPORTANT REMINDER OF SALAH 
  if ( ( nowsalahdiff/1000 < praySettings.pray_silent_duration[salah_idx] ) ) {
    if ( nowsalahdiff/1000 < praySettings.pray_ongoing_duration[salah_idx] ) {
      //  Waktu
      // %shalat%
      tf = (float)(nowsalahdiff%2000)*0.001;
      if((nowsalahdiff%2000)<1000){
        if ( praySettings.pray_ongoing_alarm[(salah_idx)%8] ){
          setBeep(true, "mini waktushalat alarm on");
        }else{
          setBeep(false, "mini waktushalat alarm off");
        }
        waktu_highlight = 255*ease_inout(clamp(tf*2.f));
      }else{
        setBeep(false, "mini, waktushalat off");
        waktu_highlight = 255*ease_inout(1.-clamp((tf-1.f)*2.f));
      }
      waktu_tiba = true;
    }else{
      setBeep(false, "main, duringshalat off");
      sprintf(buff, "Shalat %s", prayTimesNameFull[salah_idx]);
      draw_quiet_screen(nowsalahdiff, buff, false);
      return;
    }
  }else if( ( remainder(salah_next-now_time,60*60*24) < praySettings.pray_incoming_duration[(salah_idx+1)%8] )){
    // Jelang %waktu_shalat%
    //  %waktu sisa jelang% 
    tf = (float)(nowsalahdiff%8000)*0.001;
    if((nowsalahdiff%8000)>5000){
      waktu_highlight = 255*ease_inout(clamp((tf-5.f)*2.f));
      if ( praySettings.pray_incoming_alarm[(salah_idx+1)%8] )
        setBeep(((nowsalahdiff%8000)>7500), "mini jelangshalat alarm on");
      else
        setBeep(false, "mini jelangshalat alarm off");
    }else{
      waktu_highlight = 255*ease_inout(1.-clamp((tf)*2.f));
      setBeep(false, "mini jelangshalat off");
    }
  }else{
    setBeep(false, "main off");
    int32_t lpElapsed = getLightPowerElapsedMs();
    if (lpElapsed >= 0) {
      draw_quiet_screen(lpElapsed, lightPower.text, false);
      return;
    }
  }

  // Button handle
  switch(buttonPress){
    case BUTTON_UP:
      demo_now--;
      break;
    case BUTTON_DW:
      demo_now++;
      break;
    case BUTTON_OK:
      break;
    default:
      break;
  }

  while(1){
    font_drawfunc(&pixel);
    pixelBrightness(255-((waktu_highlight*224)>>8));

    static int running_text_width = 0;
    switch(demo_now){
      case -4:  // AS-SALAM ALAYKUM
        // --static pic--
        if (demo_now != demo_last){ demo_last = demo_now; demo_arg0 = millis(); }
        if(millis()-demo_arg0 > 1000){ // last for 5 secs
          if(millis()-demo_arg0 > 2000) demo_now++;
          x = ease_inout(clamp((float)(millis()-demo_arg0-1000)*0.001))*16;
          canvas_pic2b(pic2b_intro,0,-x);
          canvas_pic2b(pic2b_assalam,0,16-x);
        }else{
          canvas_pic2b(pic2b_intro,0,0);
        }
        break;
      case -3:  // --transitions--
        // AS-SALAM ALAYKUM
        // --to--
        // BISMI LLAAHI R-RAHMAANI R-RAHIIM
        if (demo_now != demo_last){ demo_last = demo_now; demo_arg0 = millis(); }
        if(millis()-demo_arg0 > 3000){ // last for 5 secs
          if(millis()-demo_arg0 > 4000) demo_now++;
          x = ease_inout(clamp((float)(millis()-demo_arg0-3000)*0.001))*128;
          canvas_pic2b(pic2b_assalam,x,0);
          canvas_pic2b(pic2b_bismillah,x-128,0);
        }else{
          canvas_pic2b(pic2b_assalam, 0, 0);
        }
        break;
      case -2:  // BISMI LLAAHI R-RAHMAANI R-RAHIIM
        // --static pic--
        if (demo_now != demo_last){ demo_last = demo_now; demo_arg0 = millis(); }
        if(millis()-demo_arg0 > 3000){ // last for 5 secs
          if(millis()-demo_arg0 > 4000) demo_now+=2;
          x = ease_inout(clamp((float)(millis()-demo_arg0-3000)*0.001))*16;
          draw_particles(millis());
          drawMiniClock(0,0);
          display.fillRect(0,x,128,16+x,display.color888(0,0,0));
          canvas_pic2b(pic2b_bismillah,0,x);
        }else{
          canvas_pic2b(pic2b_bismillah,0,0);
        }
        break;
      case -1:
        demo_now = 8;
        hadis_harian_idx--;
        quran_harian_idx--;
        break;
      case 0:  // JUDUL
        if (demo_now != demo_last){
          demo_last = demo_now;
          update_time(true);
          demo_arg0 = millis();
        }
        draw_particles(millis());
        drawMiniClock(0,0);
        if(millis()-demo_arg0 > 10000){ // last for 5 secs
          if(millis()-demo_arg0 > 12500) demo_now++;
          display_demo_judul(0,0,-(millis()-demo_arg0-10000)); 
        }else{
          display_demo_judul(0,0,millis()-demo_arg0); 
        }
        break;
      case 1: { // PESAN PANJANG 2 (font_kouzu6x16)
        if (strlen(matrixSettings.im->message[1].message) == 0) {
          demo_now += (buttonPress == BUTTON_UP) ? -1 : 1;
          continue;
        }
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = millis();
          update_time(true);
        }
        tt = millis() - demo_arg0;
        draw_particles(millis());
        float fx = display_running_panjang2(matrixSettings.im->message[1].message, 128.0f - (tt * 32.0f / 1000.0f), 0.0f);
        drawMiniClock(0,0);
        if (fx < 32.0f) { // Scrolled completely past the right edge of the mini clock
          demo_now++;
        }
        break;
      }
      case 2:  // ALAMAT
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = millis();
          update_time(true);
        }
        draw_particles(millis());

        if(millis()-demo_arg0 > 10000){ // last for 5 secs
          if(millis()-demo_arg0 > 12500) demo_now++;
          display_demo_alamat(0,0,-(millis()-demo_arg0-10000));
        }else{
          display_demo_alamat(0,0,millis()-demo_arg0);
        }
        break;
      case 3:  // SELAMAT DATANG
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = 0;//millis();
          update_time(true);

          if(salah_idx<6 || timeinfo.tm_hour < 12){
            sprintf(hari,"%s",namaHari[(timeinfo.tm_wday)%7]);
            hijr = hijrinfo;
          }else{
            sprintf(hari,"Malam %s",namaHari[(timeinfo.tm_wday+1)%7]);
            hijr = hijrinfo_next;
          }

          sprintf(running_buff,"%s, %d %s %d - %s, %d %s %04dH",
            namaHari[timeinfo.tm_wday], timeinfo.tm_mday, namaBulan[timeinfo.tm_mon], timeinfo.tm_year+1900,
            hari,hijr.day,cbulan[hijr.month-1],hijr.year);
            
          if(strlen(matrixSettings.im->message[0].message)>0){
            // Fix: sprintf(buf, "%s", buf) is Undefined Behavior in C. 
            // Append safely by writing to the end of the string.
            sprintf(running_buff + strlen(running_buff), " - %s", matrixSettings.im->message[0].message);
          }
          // -------------------------------
        }
        tt = demo_arg0++*10;//*-1+millis();

        draw_particles(millis());
        x = display_running_judul(running_buff,384-tt*100/1000,0);
        drawMiniClock(0,0);


        if(x < 96){ // last till text end
          demo_now++;
          
        }
        break;
      case 4: // TANGGAL MASEHI HIJRIAH
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = millis();
          update_time(true);
        }
        draw_particles(millis());

        if(millis()-demo_arg0 > 10000){ // last for 5 secs
          if(millis()-demo_arg0 > 12500) demo_now++;
          display_semua_tanggal_waktu(0,0,-(millis()-demo_arg0-10000));
        }else{
          display_semua_tanggal_waktu(0,0,millis()-demo_arg0);
        }
        break;
      case 5: //
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = millis();
          demo_arg2 = false;
          update_time(true);
          getQuranHarianToBuffer(quran_harian_idx, running_buff, sizeof(running_buff));
        }
        draw_particles(millis());
        if(demo_arg2){
          if(millis()-demo_arg2>1000){
            demo_now++;
          }
          //draw_jadwalsholatrunning(millis()-demo_arg0,getQuranHarianPointer(quran_harian_idx),millis()-demo_arg2);
          draw_jadwalsholatrunning(millis()-demo_arg0,running_buff,millis()-demo_arg2);
        }else{
          //x = draw_jadwalsholatrunning(millis()-demo_arg0,getQuranHarianPointer(quran_harian_idx),0);
          x = draw_jadwalsholatrunning(millis()-demo_arg0,running_buff,0);
          if((x<32) && ((millis()-demo_arg0)/6000>=8)){
            demo_arg2 = millis()|1;
          }
        }
        //display.fillRect(0,0,32,16,display.color888(0,0,0));
        drawMiniClock(0,0);
        break;
      case 6:
        if (demo_now != demo_last){  
          demo_last = demo_now;  
          demo_arg0 = millis();
          update_time(true);
        }
        draw_particles(millis());

        if(millis()-demo_arg0 > 15000){ 
          if(millis()-demo_arg0 > 17500)
            demo_now++;
          draw_salahpanel(millis()-demo_arg0,millis()-demo_arg0-15000); 
        }else{
          draw_salahpanel(millis()-demo_arg0,0); }
        break;
      case 7:
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = millis();
          update_time(true);
        }
        tt = millis()-demo_arg0;
        x = 128-(tt*16/1000);
        draw_particles(millis());
        display.drawFastHLine(x+32*(salah_idx+0)+0,0,2,display.color888(64,64,64));
        display.drawFastVLine(x+32*(salah_idx+0)+0,0,16,display.color888(64,64,64));
        display.drawFastHLine(x+32*(salah_idx+0)+0,15,2,display.color888(64,64,64));
        display.drawFastHLine(x+32*(salah_idx+1)-2,0,2,display.color888(64,64,64));
        display.drawFastVLine(x+32*(salah_idx+1)-1,0,16,display.color888(64,64,64));
        display.drawFastHLine(x+32*(salah_idx+1)-2,15,2,display.color888(64,64,64));
        display_jadwal_shalat_horizontal(128-((float)tt*16/1000),0);
        display.fillRect(0,0,32,16,display.color888(0,0,0));
        for(int k=0; k<8; k++){

        }
        drawClockPlain(0+3, 0+1, timeinfo, 255 );
        drawDatePlain(0+0, 0+10, timeinfo, 255 );

        if(x < 32-256){ // last till text end
          demo_now++;
        }
        break;
      case 8:
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = 0;
          update_time(true);
          getHadisHarianToBuffer(hadis_harian_idx, running_buff, sizeof(running_buff));
        }
        tt = demo_arg0++*10;
        x = 384-tt*100/1000;
        draw_particles(millis());

        x = display_running_judul(running_buff,x,0);
        drawMiniClock(0,0);

        if(x < 96){ // last till text end
          demo_now = 0;
          quran_harian_idx++;
          hadis_harian_idx++;
        }
        break;

      default:
        demo_now = 0;
        continue;
    }

    if(waktu_highlight>0){
      pixelBrightness(255);
      if(waktu_tiba){
        font_load(&font_kouzu5x8);
        sprintf(buff,"Waktu %s",prayTimesNameFull[salah_idx]);
        font_drawfunc(&pixeloutline);
        font_string(font_drawarg(buff,32+48-font_width(buff)/2,4,  0,waktu_highlight));
        font_drawfunc(&pixel);
        font_string(font_drawarg(buff,32+48-font_width(buff)/2,4,hueRG(255,384),waktu_highlight));
      }else{
        int r = remainder(salah_next-now_time,60*60*24);

        font_drawfunc(&pixeloutline);
        font_load(&font_kouzuNx6);
        sprintf(buff,"Jelang %s",prayTimesNameFull[(salah_idx+1)%8]);
        font_string(font_drawarg(buff,32+48-font_width(buff)/2,1,  0,waktu_highlight));
        font_load(&font_kouzu5x6);
        sprintf(buff,now_millis%1000<500?"%d:%02d":"%d %02d",r/60,r%60);
        font_string(font_drawarg(buff,32+48-font_width(buff)/2,9,  0,waktu_highlight));
        font_drawfunc(&pixel);
        font_load(&font_kouzuNx6);
        sprintf(buff,"Jelang %s",prayTimesNameFull[(salah_idx+1)%8]);
        font_string(font_drawarg(buff,32+48-font_width(buff)/2,1,hueRG(255,512),waktu_highlight));
        font_load(&font_kouzu5x6);
        sprintf(buff,now_millis%1000<500?"%d:%02d":"%d %02d",r/60,r%60);
        font_string(font_drawarg(buff,32+48-font_width(buff)/2,9,hueRG(255,192),waktu_highlight));

      }
    }
    return;
  }
}

void draw_mini(int t, int ox=0, int oy=0){
  font_drawfunc(&pixel);

  //if(UserInterface::draw_edit(t, ox, oy)) return;
  static int running_text_width = 0;
  char buff[32];
  char hari[16];
  struct hijri_date hijr;

  uint8_t waktu_highlight = 0;
  bool waktu_tiba = false;
  int tt, x, y;
  float tf;
  int nowsalahdiff = remainder(now_time-salah_time,60*60*24)*1000+(now_millis%1000);
  //Serial.printf("%d,%d,%d,%d\n",now_time,salah_time,nowsalahdiff,now_millis%1000);
  if ( ( nowsalahdiff/1000 < praySettings.pray_silent_duration[salah_idx] ) ) {
    if ( nowsalahdiff/1000 < praySettings.pray_ongoing_duration[salah_idx] ) {
      //  Waktu
      // %shalat%
      tf = (float)(nowsalahdiff%2000)*0.001;
      if((nowsalahdiff%2000)<1000){
        if ( praySettings.pray_ongoing_alarm[(salah_idx)%8] ){
          setBeep(true, "mini waktushalat alarm on");
        }else{
          setBeep(false, "mini waktushalat alarm off");
        }
        waktu_highlight = 255*ease_inout(clamp(tf*2.f));
      }else{
        setBeep(false, "mini, waktushalat off");
        waktu_highlight = 255*ease_inout(1.-clamp((tf-1.f)*2.f));
      }
      waktu_tiba = true;
    }else{
      setBeep(false, "mini, duringshalat off");
      sprintf(buff, "%s", (millis() % 5000 < 2500) ? "Shalat" : prayTimesNameFull[salah_idx]);
      draw_quiet_screen(nowsalahdiff, buff, true, ox, oy);
      return;
    }
  }else if( ( remainder(salah_next-now_time,60*60*24) < praySettings.pray_incoming_duration[(salah_idx+1)%8] )){
    // Jelang %waktu_shalat%
    //  %waktu sisa jelang% 
    tf = (float)(nowsalahdiff%8000)*0.001;
    if((nowsalahdiff%8000)>5000){
      waktu_highlight = 255*ease_inout(clamp((tf-5.f)*2.f));
      if ( praySettings.pray_incoming_alarm[(salah_idx+1)%8] )
        setBeep(((nowsalahdiff%8000)>7500), "mini jelangshalat alarm on");
      else
        setBeep(false, "mini jelangshalat alarm off");
    }else{
      waktu_highlight = 255*ease_inout(1.-clamp((tf)*2.f));
      setBeep(false, "mini jelangshalat off");
    }
  }else{
    setBeep(false, "mini off");
    int32_t lpElapsed = getLightPowerElapsedMs();
    if (lpElapsed >= 0) {
      draw_quiet_screen(lpElapsed, lightPower.text, true, ox, oy);
      return;
    }
  }
  
  switch(buttonPress){
    case BUTTON_UP:
      demo_now--;
      break;
    case BUTTON_DW:
      demo_now++;
      break;
    case BUTTON_OK:
      break;
    default:
      break;
  }

  while(1){
    font_drawfunc(&pixel);
    pixelBrightness(255-((waktu_highlight*240)>>8));
    display.fillScreen(display.color888(0,0,0));
    switch(demo_now){
      case -1:
        demo_now = 7;
        hadis_harian_idx--;
        quran_harian_idx--;
        break;
        
      case 0: // JAM TANGGAL
        if (demo_now != demo_last){ 
          demo_last = demo_now; 
          demo_arg0 = millis(); 
          update_time(true);
        }
        tt = millis()-demo_arg0;
        drawMiniClock(ox,oy);
        if(tt>15000) demo_now++;
        break;
      case 1: // SELAMAT DATANG DI
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = millis();
          update_time(true);

          if(salah_idx<6){
            sprintf(hari,"%s",namaHari[(timeinfo.tm_wday)%7]);
            hijr = hijrinfo;
          }else{
            sprintf(hari,"Malam %s",namaHari[(timeinfo.tm_wday+1)%7]);
            hijr = hijrinfo_next;
          }
          sprintf(running_buff,"%s, %d %s %d - %s, %d %s %04dH",
            namaHari[timeinfo.tm_wday], timeinfo.tm_mday, namaBulan[timeinfo.tm_mon], timeinfo.tm_year+1900,
            hari,hijr.day,cbulan[hijr.month-1],hijr.year);
          if(strlen(matrixSettings.im->message[0].message)>0){
            // Fix: sprintf(buf, "%s", buf) is Undefined Behavior in C. 
            // Append safely by writing to the end of the string.
            sprintf(running_buff + strlen(running_buff), " - %s", matrixSettings.im->message[0].message);
          }
          // -------------------------------
        }
        tt = millis()-demo_arg0;
        draw_particles(millis());
        x = drawMiniRunning(ox,oy,tt,running_buff);
        if(x<=0){ demo_now++; }
        break;
      case 2: // JAM TANGGAL
        if (demo_now != demo_last){ 
          demo_last = demo_now; 
          demo_arg0 = millis(); 
          update_time(true);
        }
        tt = millis()-demo_arg0;
        draw_particles(millis());
        drawClockPlain(ox+3, oy+1, timeinfo, 255 );
        drawDatePlain(ox+0, oy+10, timeinfo, 255 );
        if(tt>10000) demo_now++;
        break;
      case 3: // QURAN SHALAT
        if (demo_now != demo_last){
          demo_last = demo_now;
          demo_arg0 = millis();
          demo_arg2 = false;
          update_time(true);
          getQuranHarianToBuffer(quran_harian_idx, running_buff, sizeof(running_buff));
        }
        tt = millis()-demo_arg0;
        draw_particles(millis());
        x = drawMiniRunning(ox,oy,tt,running_buff);
        if(x<=0){ demo_now++; }
        break;
      case 4: // JAM TANGGAL
        if (demo_now != demo_last){ 
          demo_last = demo_now; 
          demo_arg0 = millis(); 
          update_time(true);
        }
        tt = millis()-demo_arg0;
        if(tt<5000)
          drawMiniClockArab(ox,oy);
        else
          drawMiniClock(ox,oy);
        if(tt>10000) demo_now++;
        break;
      case 5:{ // WAKTU SHALAT
        if (demo_now != demo_last){ 
          demo_last = demo_now; 
          demo_arg0 = millis(); 
          update_time(true);

          // --- MOVED INSIDE INIT BLOCK ---
          int dd = timeinfo.tm_mday-1;
          int mm = timeinfo.tm_mon;
          int w;
          running_buff[0] = 0;
          for(int k=0;k<8;k++){
            w = get_salah_time(mm,dd,k);
            // Append by shifting the pointer by the current string length
            sprintf(running_buff + strlen(running_buff), "%s %d:%02d  ", prayTimesNameFull[k], (w/60)/60, (w/60)%60);
          }
          // -------------------------------
        }
        tt = millis()-demo_arg0;
        x = drawMiniRunning(ox,oy,tt,running_buff);
        if(x<=0){ demo_now++; }
        break;
      }
      case 6:  // JAM TANGGAL
        if (demo_now != demo_last){ 
          demo_last = demo_now; 
          demo_arg0 = millis(); 
          update_time(true);
        }
        tt = millis()-demo_arg0;
        drawMiniClockArabPlain(ox,oy,tt);
        if(tt>18000) demo_now++;
        break;
      case 7: // Hadits harian
        if (demo_now != demo_last){ 
          demo_last = demo_now; 
          demo_arg0 = millis();
          update_time(true);
          getHadisHarianToBuffer(hadis_harian_idx, running_buff, sizeof(running_buff));
        }
        tt = millis()-demo_arg0;
        draw_particles(millis());

        tt = millis()-demo_arg0;
        //x = drawMiniRunning(ox,oy,tt,getHadisHarianPointer(hadis_harian_idx));
        x = drawMiniRunning(ox,oy,tt,running_buff);
        if(x<=0) demo_now++;
        break;
      default:
        demo_now = 0;
        hadis_harian_idx++;
        quran_harian_idx++;
        continue;
    }
    x = ox+16;
    y = 0;
    if(waktu_highlight>0){
      pixelBrightness(255);
      if(waktu_tiba){
        font_load(&font_kouzuNx6);
        sprintf(buff,"Waktu");
        font_string(font_drawarg(buff,x-font_width(buff)/2-1,y+1-1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2-1,y+1+1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+1,y+1-1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+1,y+1+1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+0,y+1+0,255,waktu_highlight));
        sprintf(buff,"%s",prayTimesNameFull[salah_idx]);
        font_string(font_drawarg(buff,x-font_width(buff)/2-1,y+8-1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2-1,y+8+1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+1,y+8-1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+1,y+8+1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+0,y+8+0,255,waktu_highlight));
      }else{
        int r = remainder(salah_next-now_time,60*60*24);

        font_load(&font_kouzuNx6);
        sprintf(buff,"%s",millis()%2000<1000?"Jelang":prayTimesNameFull[(salah_idx+1)%8]);
        font_string(font_drawarg(buff,x-font_width(buff)/2-1,y+1+1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2-1,y+1-1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+1,y+1+1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+1,y+1-1,  0,waktu_highlight));

        font_load(&font_kouzu5x6);
        sprintf(buff,now_millis%1000<500?"%d:%02d":"%d %02d",r/60,r%60);
        font_string(font_drawarg(buff,x-font_width(buff)/2-1,y+9+1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2-1,y+9-1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+1,y+9+1,  0,waktu_highlight));
        font_string(font_drawarg(buff,x-font_width(buff)/2+1,y+9-1,  0,waktu_highlight));

        font_load(&font_kouzuNx6);
        sprintf(buff,"%s",millis()%2000<1000?"Jelang":prayTimesNameFull[(salah_idx+1)%8]);
        font_string(font_drawarg(buff,x-font_width(buff)/2+0,y+1+0,255,waktu_highlight));
        font_load(&font_kouzu5x6);
        sprintf(buff,now_millis%1000<500?"%d:%02d":"%d %02d",r/60,r%60);
        font_string(font_drawarg(buff,x-font_width(buff)/2+0,y+9+0,255,waktu_highlight));

      }
    }

    return;
  }
}

//////////////////////////////////////////////////
//  INTERFACE DRAWING
//
#include "timemath.h"

class UserInterfaceMini {
  const int color_menuname = 0x1F7F;
  const int color_deselect = 0x1F3F;
  const int color_selected = 0xFFFF;
  const int color_selectd2 = 0x3F1F;

  private:
    int color_highlight = color_selected;
    int screenMode;
    int screenModeLastTime;
    int frames=0;
    int frameslast=0;
    int framespersec=0;
    int framelastmilis=0;

    enum EditMenus {
      EditMenu_Return,
      EditMenu_DateEdit,
      EditMenu_PrayEdit,
      EditMenu_Messages,
      EditMenu_Settings,
      EditMenu_BrightSched,
      EditMenu_LightPower,
      EditMenu_WiFi,
      EditMenu_About
    };
    int menuSelect;
    int menuSelectAnim;
    int menuSelectLastTime;
    void draw_menu(int t, int ox=0, int oy=0){
      font_load(&font_kouzuNx6);
      
      const char* namaMenu[] {
        "Kembali",
        "Tanggal Waktu",
        "Waktu Shalat",
        "Pesan-Pesan",
        "Lanjutan",
        "Jadwal Redup",
        "Hemat Daya",
        "WiFi",
        "Tentang",
      };
      const int number_of_menus = sizeof(namaMenu)/sizeof(char *);
      
      int menuSelectAnimTarget = (menuSelect*256+128);
      if ((millis()-menuSelectLastTime)>20){
        menuSelectAnim += (menuSelectAnimTarget - menuSelectAnim) / 8;
        menuSelectLastTime = millis();
      }

      int menuIterate;
      int menuIterateTarget;
      float menuIterateTrans;
      for (int k=-1; k<2; k++){
        float xPos, yPos, xSize;
        menuIterate = ( menuSelectAnim >> 8 ) + k; // the first item of menu to draw within the screen
        menuIterateTarget = ((menuIterate<<8)+128);
        if( menuIterate >= 0 && menuIterate < number_of_menus ){ // if the thing is within the range
          menuIterateTrans = menuIterateTarget - menuSelectAnim; // transition
          yPos = 5+(menuIterateTrans*8/256);
          xPos = 4-min(4*abs(menuIterateTrans)/256,4.0f);
          if ( k == 0 ){
            xSize = font_width( namaMenu[menuIterate]);
            xPos = (4-xPos)+max((float)((t-1000)*15)/1000,0.0f);
            xPos = 32-fmod(((xPos+28)),(32+xSize));
          }
          font_text( namaMenu[menuIterate], (int)(xPos+0.5f), (int)(yPos+0.5f), k == 0? color_selected: color_deselect);
        }
      }
      if (abs(menuIterateTrans) < 24){
        display.fillRect(0, 5, 4, 6, display.color888(0,0,0));
      }
      font_text( ">", 0, 5, color_highlight ); 

      if ( buttonPress == BUTTON_UP ){ lastTimeAtur = millis(); if (menuSelect > 0) menuSelect -= 1; }
      if ( buttonPress == BUTTON_DW ){ lastTimeAtur = millis(); if (menuSelect < number_of_menus-1) menuSelect += 1; }
      if ( buttonPress == BUTTON_OK ){ 
        lastTimeAtur = millis(); 
        switch ( menuSelect ){
          case EditMenu_Return: // go back to main screen
            screenMode = ScreenMode_MainScreen;
            break;
          case EditMenu_DateEdit: // enter date edit mode
            screenMode = ScreenMode_EditMenu; 
            editMode = DateEditMenu_DateEdit; 
            optionSelect = 0;
            editModeModify = false;
            dateEditRelativeTime = 0;
            break;
          case EditMenu_PrayEdit: // enter pray edit mode
            screenMode = ScreenMode_EditMenu; 
            editMode = PrayEditMenu_PrayLists;
            optionSelect = 0;
            prayTimeSelect = 1;
            menuSelectAnim = 0;
            editModeModify = false;
            break;
          case EditMenu_Messages:
            screenMode = ScreenMode_EditMenu;
            msgSelect = 0;
            msgEditing = false;
            lastTimeAtur = millis();
            break;
          case EditMenu_Settings: // enter led edit mode
            screenMode = ScreenMode_EditMenu; 
            editMode = LedEditMenu_EnterEdit;
            optionSelect = 0;
            editModeModify = false;
            break;
          case EditMenu_BrightSched:
            screenMode = ScreenMode_EditMenu;
            brightSchedInit();
            break;
          case EditMenu_LightPower:
            screenMode = ScreenMode_EditMenu;
            lightPowerInit();
            break;
          case EditMenu_WiFi:
            screenMode = ScreenMode_EditMenu;
            wifiMenuInit();
            break;
          case EditMenu_About:
            screenMode = ScreenMode_EditMenu; 
            editMode = AboutMenu_AllMenus;
            optionSelect = 0;
            editModeModify = false;
            break;
          default:
            screenMode = ScreenMode_MainScreen;
        }
        
      }
    }

    int optionSelect;
    void draw_atur(int t, int ox=0, int oy=0){
      // Atur?
      // Iya Tak
      setBeep(false, "mini menu force off");
      font_load(&font_kouzuNx6);
      font_text("Atur?",1,1,color_menuname);
      font_text("Iya", 2,9,optionSelect==0?color_highlight:color_deselect);
      font_text("Tak",18,9,optionSelect==1?color_highlight:color_deselect);

      if ( buttonPress == BUTTON_UP ){ lastTimeAtur = millis(); optionSelect = 0; }
      if ( buttonPress == BUTTON_DW ){ lastTimeAtur = millis(); optionSelect = 1; }
      if ( buttonPress == BUTTON_OK ){ lastTimeAtur = millis();
        if ( optionSelect ){ 
          screenMode = ScreenMode_MainScreen; 
        } else {
          screenMode = ScreenMode_MenuList;
          menuSelect = 1; menuSelectAnim = menuSelect*256+128;
        }
      }

      return;
    }

    enum DateEditMenus {
      DateEditMenu_DateEdit,
      DateEditMenu_TimeEdit,
      DateEditMenu_SaveDialog,
      DateEditMenu_CancelDialog,
      DateEditMenu_SaveSuccess,
      DateEditMenu_DateTimeEdit,
    };
    int editMode;
    bool editModeModify;
    time_t dateEditRelativeTime;
    void draw_dateedit(int t, int ox=0, int oy=0){
      time_t raw_time = mktime(&timeinfo)+dateEditRelativeTime;
      struct tm new_time = *localtime(&raw_time);
      char buff[10];

      switch(editMode){
        case DateEditMenu_DateEdit: { // Date Mode
          // Tanggal:
          // 05/30/24
          font_load(&font_kouzuNx6);
          font_text("Tanggal:",1,1,color_menuname);
          font_load(&font_kouzu3x5);
          sprintf(buff,"%02d/%02d/%02d",new_time.tm_mday,new_time.tm_mon+1,new_time.tm_year%100);
          font_text(buff,0,9,color_deselect);
          sprintf(buff,optionSelect==0?"%02d "  :"   ",new_time.tm_mday);
          sprintf(buff,optionSelect==1?"%s%02d ":"%s   ",buff,new_time.tm_mon+1);
          sprintf(buff,optionSelect==2?"%s%02d" :"%s  ",buff,new_time.tm_year%100);
          font_text(buff,0,9,editModeModify?color_selected:color_highlight);

          if ( buttonPress == BUTTON_UP ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: dateEditRelativeTime += TimeMath::add_days(raw_time,1)-raw_time; break;
                case 1: dateEditRelativeTime += TimeMath::add_months(raw_time,1)-raw_time; break;
                case 2: dateEditRelativeTime += TimeMath::add_years(raw_time,1)-raw_time; break;
              }
            }else{
              if(optionSelect>0) optionSelect--; else { editMode = DateEditMenu_CancelDialog ; optionSelect = 1; }
            }
          }
          if ( buttonPress == BUTTON_DW ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: dateEditRelativeTime += TimeMath::add_days(raw_time,-1)-raw_time; break;
                case 1: dateEditRelativeTime += TimeMath::add_months(raw_time,-1)-raw_time; break;
                case 2: dateEditRelativeTime += TimeMath::add_years(raw_time,-1)-raw_time; break;
              }
            }else{
              if(optionSelect<2) optionSelect++; else { editMode = DateEditMenu_TimeEdit; optionSelect = 0; }
            }
          }
          if ( buttonPress == BUTTON_OK ){
            editModeModify = !editModeModify;
          }
          break;
        }
        case DateEditMenu_TimeEdit: { // Time mode
          // Waktu:
          // 20:50:33
          font_load(&font_kouzuNx6);
          font_text("Waktu:",1,1,color_menuname);
          font_load(&font_kouzu3x5);
          sprintf(buff,"%02d:%02d:%02d",new_time.tm_hour,new_time.tm_min,new_time.tm_sec);
          font_text(buff,0,9,color_deselect);
          sprintf(buff,optionSelect==0?"%02d "  :"   ",new_time.tm_hour);
          sprintf(buff,optionSelect==1?"%s%02d ":"%s   ",buff,new_time.tm_min);
          sprintf(buff,optionSelect==2?"%s%02d" :"%s  ",buff,new_time.tm_sec);
          font_text(buff,0,9,editModeModify?color_selected:color_highlight);

          if ( buttonPress == BUTTON_UP ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: dateEditRelativeTime += TimeMath::add_hours(raw_time,1)-raw_time; break;
                case 1: dateEditRelativeTime += TimeMath::add_minutes(raw_time,1)-raw_time; break;
                case 2: dateEditRelativeTime += TimeMath::add_seconds(raw_time,1)-raw_time; break;
              }
            }else{
              if(optionSelect>0) optionSelect--; else { editMode = DateEditMenu_DateEdit; optionSelect = 2; }
            }
          }
          if ( buttonPress == BUTTON_DW ){
            lastTimeAtur = millis();
            if(editModeModify){
              switch (optionSelect){
                case 0: dateEditRelativeTime += TimeMath::add_hours(raw_time,-1)-raw_time; break;
                case 1: dateEditRelativeTime += TimeMath::add_minutes(raw_time,-1)-raw_time; break;
                case 2: dateEditRelativeTime += TimeMath::add_seconds(raw_time,-1)-raw_time; break;
              }
            }else{
              if(optionSelect<2) optionSelect++; else { editMode = DateEditMenu_SaveDialog; optionSelect = 1; }
            }
          }
          if ( buttonPress == BUTTON_OK ){
            editModeModify = !editModeModify;
          }
          break;
        }
        case DateEditMenu_SaveDialog: { // Simpan?
          // Simpan?
          // Iya Tak
          font_load(&font_kouzuNx6);
          font_text("Simpan?",1,1,color_menuname);
          font_text("Iya", 2,9,optionSelect==0?color_highlight:color_deselect);
          font_text("Tak",18,9,optionSelect==1?color_highlight:color_deselect);

          if ( buttonPress == BUTTON_UP ){ lastTimeAtur = millis(); optionSelect = 0; }
          if ( buttonPress == BUTTON_DW ){ lastTimeAtur = millis(); optionSelect = 1; }
          if ( buttonPress == BUTTON_OK ){ lastTimeAtur = millis();
            if (optionSelect == 0){
              //matrixSettings.timeAdjust_reset();
              //matrixSettings.timeAdjust_save();
              matrixSettings.commit();
              webUpdateEpoch = true;
              webEpoch = raw_time;
              editMode = DateEditMenu_SaveSuccess;
            }else{
              editMode = DateEditMenu_TimeEdit; optionSelect = 2; 
            }
          }
          if ( millis() - lastTimeAtur > 5000 ){ editMode = DateEditMenu_TimeEdit; }
          break;
        }
        case DateEditMenu_CancelDialog: { // Batal?
          // Batal?
          // Iya Tak
          font_load(&font_kouzuNx6);
          font_text("Batal?",1,1,color_menuname);
          font_text("Iya", 2,9,optionSelect==0?color_highlight:color_deselect);
          font_text("Tak",18,9,optionSelect==1?color_highlight:color_deselect);

          if ( buttonPress == BUTTON_UP ){ lastTimeAtur = millis(); optionSelect = 0;}
          if ( buttonPress == BUTTON_DW ){ lastTimeAtur = millis(); optionSelect = 1;}
          if ( buttonPress == BUTTON_OK ){ lastTimeAtur = millis();
            if (optionSelect == 0){
              screenMode = ScreenMode_MenuList;
              menuSelectAnim = menuSelect*256+128;
            }else{
              editMode = DateEditMenu_DateEdit;
              optionSelect = 0;
            }
          }
          if ( millis() - lastTimeAtur > 5000 ){ editMode = 0; }
          break;
        }
        case DateEditMenu_DateTimeEdit: { // Date & Time double

          sprintf(buff,"%02d:%02d:%02d",new_time.tm_hour,new_time.tm_min,new_time.tm_sec);
          font_text(buff,0,2,color_deselect);
          sprintf(buff,optionSelect==0?"%02d "  :"   ",new_time.tm_hour);
          sprintf(buff,optionSelect==1?"%s%02d ":"%s   ",buff,new_time.tm_min);
          sprintf(buff,optionSelect==2?"%s%02d" :"%s  ",buff,new_time.tm_sec);
          font_text(buff,0,2,color_highlight);

          
          sprintf(buff,"%02d/%02d/%02d",new_time.tm_mday,new_time.tm_mon+1,new_time.tm_year%100);
          font_text(buff,1,9,color_deselect);
          sprintf(buff,optionSelect==4?"%02d "  :"   ",new_time.tm_mday);
          sprintf(buff,optionSelect==5?"%s%02d ":"%s   ",buff,new_time.tm_mon+1);
          sprintf(buff,optionSelect==6?"%s%02d" :"%s  ",buff,new_time.tm_year%100);
          font_text(buff,1,9,color_highlight);

          if ( buttonPress == BUTTON_UP ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: dateEditRelativeTime += TimeMath::add_days(raw_time,1)-raw_time; break;
                case 1: dateEditRelativeTime += TimeMath::add_months(raw_time,1)-raw_time; break;
                case 2: dateEditRelativeTime += TimeMath::add_years(raw_time,1)-raw_time; break;
                case 3: dateEditRelativeTime += TimeMath::add_hours(raw_time,1)-raw_time; break;
                case 4: dateEditRelativeTime += TimeMath::add_minutes(raw_time,1)-raw_time; break;
                case 5: dateEditRelativeTime += TimeMath::add_seconds(raw_time,1)-raw_time; break;
              }
            }else{
              if(optionSelect>0) optionSelect--; else { editMode = 0; optionSelect = 2; }
            }
          }
          if ( buttonPress == BUTTON_DW ){
            lastTimeAtur = millis();
            if(editModeModify){
              switch (optionSelect){
                case 0: dateEditRelativeTime += TimeMath::add_days(raw_time,-1)-raw_time; break;
                case 1: dateEditRelativeTime += TimeMath::add_months(raw_time,-1)-raw_time; break;
                case 2: dateEditRelativeTime += TimeMath::add_years(raw_time,-1)-raw_time; break;
                case 3: dateEditRelativeTime += TimeMath::add_hours(raw_time,-1)-raw_time; break;
                case 4: dateEditRelativeTime += TimeMath::add_minutes(raw_time,-1)-raw_time; break;
                case 5: dateEditRelativeTime += TimeMath::add_seconds(raw_time,-1)-raw_time; break;
              }
            }else{
              if(optionSelect<5) optionSelect++; else { editMode = 2; optionSelect = 1; }
            }
          }
          if ( buttonPress == BUTTON_OK ){
            editModeModify = !editModeModify;
          }
          break;
        }
        case DateEditMenu_SaveSuccess: { // Tersimpan
          font_load(&font_kouzuNx6);
          font_text("Ter-",1,1,color_menuname);
          font_text("simpan",1,8,color_menuname);
          font_load(&icon_checklist);
          font_draw(32+max(min((int)((8*(millis()-lastTimeAtur))/1000),5),0),21,0,color_selected);
          if(millis() - lastTimeAtur > 2000){
            screenMode = ScreenMode_MenuList;
            menuSelectAnim = menuSelect*256+128;
          }
          break;
        }
        default: {
          screenMode = ScreenMode_MenuList;
          break;
        }
      }
      return;
    }

    enum PrayEditMenus {
      PrayEditMenu_OffsetEdit,
      PrayEditMenu_IncomingEdit,
      PrayEditMenu_OngoingEdit,
      PrayEditMenu_SilentEdit,
      PrayEditMenu_SaveDialog,
      PrayEditMenu_CancelDialog,
      PrayEditMenu_SaveSuccess,
      PrayEditMenu_PrayLists,
    };

    bool alarm_on;
    int prayTimeSelect;
    int pray_time_offset;
    int pray_incoming_duration;
    int pray_ongoing_duration;
    int pray_silent_duration;
    bool pray_incoming_alarm;
    bool pray_ongoing_alarm;
    void draw_prayedit(int t, int ox=0, int oy=0){
      char buff[40];
      int dd = timeinfo.tm_mday-1;
      int mm = timeinfo.tm_mon;
      int xPos, xSize, tAnim = millis() - menuSelectLastTime ;
      switch(editMode){
        case PrayEditMenu_OffsetEdit: { // Geser waktu shalat
          // Shubuh geser waktu menit:
          // 20.00 +0
          int pray_time = get_salah_time_raw(mm,dd,prayTimeSelect)/60 + pray_time_offset;
          
          font_load(&font_kouzuNx6);
          sprintf(buff,"%s geser waktu menit:",prayTimesNameFull_normal[prayTimeSelect]);
          xSize = font_width( buff );
          xPos = 1+max(((tAnim-1000)*15)/1000,0);
          xPos = 32-((xPos+30))%(32+xSize);
          font_text(buff,xPos,1,color_menuname);
          
          font_load(&font_kouzu3x5); 
          sprintf(buff,"%02d:%02d",pray_time/60,pray_time%60); 
          font_text(buff,1,9,color_menuname);
          sprintf(buff,"%s%s%d",abs(pray_time_offset)<10?" ":"",pray_time_offset<0?"-":"+",abs(pray_time_offset));
          font_text(buff,21,9,editModeModify?color_selected:color_highlight);

          if ( buttonPress == BUTTON_UP ){
            if(editModeModify){
              if(++pray_time_offset > 99)
                pray_time_offset = 99;
            }else{ // go to Batal
              optionSelect = 1; 
              editMode = PrayEditMenu_CancelDialog;
            }
            lastTimeAtur = millis(); 
          }
          if ( buttonPress == BUTTON_DW ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              if(--pray_time_offset<-99)
                pray_time_offset = -99;
            }else{
              editMode = PrayEditMenu_IncomingEdit;
              menuSelectLastTime = millis();
              optionSelect = 0; // go to Jelang
            }
          }
          if ( buttonPress == BUTTON_OK ){
            editModeModify = !editModeModify;
          }
          break;
        }
        case PrayEditMenu_IncomingEdit: { // Setel jelang shalat / incoming
          // Jelang Shubuh jarak detik:
          // 20.00 M
          font_load(&font_kouzuNx6);
          sprintf(buff,"Jelang %s jarak detik:",prayTimesNameFull_normal[prayTimeSelect]);
          xSize = font_width( buff );
          xPos = 1+max(((tAnim-1000)*15)/1000,0);
          xPos = 32-((xPos+30))%(32+xSize);
          font_text(buff,xPos,1,color_menuname);

          font_load(&font_kouzu3x5);
          sprintf(buff,"%02d:%02d",pray_incoming_duration/60,pray_incoming_duration%60);
          font_text(buff,1,9,color_deselect);
          sprintf(buff,optionSelect==0?"%02d ":"   ",pray_incoming_duration/60);
          sprintf(buff,optionSelect==1?"%s%02d":"%s  ",buff,pray_incoming_duration%60);
          font_text(buff,1,9,optionSelect<2?(editModeModify?color_selected:color_highlight):color_deselect);
          font_load(&icon_alarm);
          font_draw(32+pray_incoming_alarm,23,7,optionSelect==2?(editModeModify?color_selected:color_highlight):color_deselect);

          if ( buttonPress == BUTTON_UP ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: { pray_incoming_duration += 60; if (pray_incoming_duration > 1799) pray_incoming_duration = 1799; break; }
                case 1: { pray_incoming_duration += 1; if (pray_incoming_duration > 1799) pray_incoming_duration = 1799; break; }
                case 2: { pray_incoming_alarm = true; setBeepFor(500);  break; }
              }
            }else{
              if(optionSelect>0) optionSelect--; 
              else { // masuk ke geser
                editMode = PrayEditMenu_OffsetEdit;
                menuSelectLastTime = millis();
                optionSelect = 0;
              }
            }
          }
          if ( buttonPress == BUTTON_DW ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: pray_incoming_duration -= 60; if (pray_incoming_duration < 0) pray_incoming_duration = 0; break;
                case 1: pray_incoming_duration -= 1; if (pray_incoming_duration < 0) pray_incoming_duration = 0; break;
                case 2: pray_incoming_alarm = false;  break;
              }
            }else{
              if(optionSelect<2) optionSelect++; 
              else { // masuk ke masuk
                editMode = PrayEditMenu_OngoingEdit;
                menuSelectLastTime = millis();
                optionSelect = 0; 
              }
            }
          }
          if ( buttonPress == BUTTON_OK ){
            editModeModify = !editModeModify;
          }
          break;
        }
        case PrayEditMenu_OngoingEdit: { // Setel masuk shalat / ongoing
          // Masuk Shubuh dalam detik:
          // 20.00 M
          font_load(&font_kouzuNx6);
          sprintf(buff,"Masuk %s dalam detik:",prayTimesNameFull_normal[prayTimeSelect]);
          xSize = font_width( buff );
          xPos = 1+max(((tAnim-1000)*15)/1000,0);
          xPos = 32-((xPos+30))%(32+xSize);
          font_text(buff,xPos,1,color_menuname);

          font_load(&font_kouzu3x5);
          sprintf(buff,"%02d:%02d",pray_ongoing_duration/60,pray_ongoing_duration%60);
          font_text(buff,1,9,color_deselect);
          sprintf(buff,optionSelect==0?"%02d ":"   ",pray_ongoing_duration/60);
          sprintf(buff,optionSelect==1?"%s%02d":"%s  ",buff,pray_ongoing_duration%60);
          font_text(buff,1,9,optionSelect<2?(editModeModify?color_selected:color_highlight):color_deselect);
          font_load(&icon_alarm);
          font_draw(32+pray_ongoing_alarm,23,7,optionSelect==2?(editModeModify?color_selected:color_highlight):color_deselect);

          if ( buttonPress == BUTTON_UP ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: { pray_ongoing_duration += 60; if (pray_ongoing_duration > 1799) pray_ongoing_duration = 1799; break; }
                case 1: { pray_ongoing_duration += 1; if (pray_ongoing_duration > 1799) pray_ongoing_duration = 1799; break; }
                case 2: { pray_ongoing_alarm = true; setBeepFor(500); break; }
              }
            }else{
              if(optionSelect>0) optionSelect--; 
              else { // masuk ke jelang
                menuSelectLastTime = millis(); 
                editMode = PrayEditMenu_IncomingEdit;
                optionSelect = 2; 
              }
            }
          }
          if ( buttonPress == BUTTON_DW ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: pray_ongoing_duration -= 60; if (pray_ongoing_duration < 0) pray_ongoing_duration = 0; break;
                case 1: pray_ongoing_duration -= 1; if (pray_ongoing_duration < 0) pray_ongoing_duration = 0; break;
                case 2: pray_ongoing_alarm = false;  break;
              }
            }else{
              if(optionSelect<2) optionSelect++;
              else { // masuk ke dialog simpan
                editMode = PrayEditMenu_SilentEdit;
                optionSelect = 0; 
              }
            }
          }
          if ( buttonPress == BUTTON_OK ){
            editModeModify = !editModeModify;
          }
          break;
        }
        case PrayEditMenu_SilentEdit: { // Setel masa tenang tuk shalat
          // Shalat Shubuh masa tenang dalam detik:
          // 20.00 M
          font_load(&font_kouzuNx6);
          sprintf(buff,"Shalat %s masa tenang dalam detik:",prayTimesNameFull_normal[prayTimeSelect]);
          xSize = font_width( buff );
          xPos = 1+max(((tAnim-1000)*15)/1000,0);
          xPos = 32-((xPos+30))%(32+xSize);
          font_text(buff,xPos,1,color_menuname);

          font_load(&font_kouzu3x5);
          sprintf(buff,"%02d:%02d",pray_silent_duration/60,pray_silent_duration%60);
          font_text(buff,1,9,color_deselect);
          sprintf(buff,optionSelect==0?"%02d ":"   ",pray_silent_duration/60);
          sprintf(buff,optionSelect==1?"%s%02d":"%s  ",buff,pray_silent_duration%60);
          font_text(buff,1,9,optionSelect<2?(editModeModify?color_selected:color_highlight):color_deselect);

          if ( buttonPress == BUTTON_UP ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: { pray_silent_duration += 60; if (pray_silent_duration > 5999) pray_silent_duration = 5999; break; }
                case 1: { pray_silent_duration += 1; if (pray_silent_duration > 5999) pray_silent_duration = 5999; break; }
              }
            }else{
              if(optionSelect>0) optionSelect--; 
              else { // masuk ke dialog simpan
                editMode = PrayEditMenu_OngoingEdit;
                menuSelectLastTime = millis(); 
                optionSelect = 2; 
              }
            }
          }
          if ( buttonPress == BUTTON_DW ){
            lastTimeAtur = millis(); 
            if(editModeModify){
              switch (optionSelect){
                case 0: pray_silent_duration -= 60; if (pray_silent_duration < 0) pray_silent_duration = 0; break;
                case 1: pray_silent_duration -= 1; if (pray_silent_duration < 0) pray_silent_duration = 0; break;
              }
            }else{
              if(optionSelect<1) optionSelect++;
              else { // masuk ke dialog simpan
                editMode = PrayEditMenu_SaveDialog;
                optionSelect = 1; 
              }
            }
          }
          if ( buttonPress == BUTTON_OK ){
            editModeModify = !editModeModify;
          }
          break;
        }
        case PrayEditMenu_CancelDialog: { // Batal ?
          // Batal?
          // Iya Tak
          font_load(&font_kouzuNx6);
          font_text("Batal?",1,1,color_menuname);
          font_text("Iya", 2,9,optionSelect==0?color_highlight:color_deselect);
          font_text("Tak",18,9,optionSelect==1?color_highlight:color_deselect);

          if ( buttonPress == BUTTON_UP ){ 
            optionSelect = 0; lastTimeAtur = millis(); 
          }
          if ( buttonPress == BUTTON_DW ){ 
            optionSelect = 1; lastTimeAtur = millis(); 
          }
          if ( buttonPress == BUTTON_OK ){
            if(optionSelect){
              editMode = PrayEditMenu_OffsetEdit;
              optionSelect = 0;
            }else{
              editMode = PrayEditMenu_PrayLists;
            }
            lastTimeAtur = millis();
          }
          if ( millis() - lastTimeAtur > 5000 ){ editMode = 0; }
          break;
        }
        case PrayEditMenu_SaveDialog: { // Simpan ?
          // Simpan?
          // Iya Tak
          font_load(&font_kouzuNx6);
          font_text("Simpan?",1,1,color_menuname);
          font_text("Iya", 2,9,optionSelect==0?color_highlight:color_deselect);
          font_text("Tak",18,9,optionSelect==1?color_highlight:color_deselect);

          if ( buttonPress == BUTTON_UP ){ optionSelect = 0; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_DW ){ optionSelect = 1; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_OK ){
            lastTimeAtur = millis();
            if (optionSelect == 0){ // save settings
              praySettings.pray_time_offset[prayTimeSelect] = pray_time_offset;
              praySettings.pray_incoming_duration[prayTimeSelect] = pray_incoming_duration;
              praySettings.pray_ongoing_duration[prayTimeSelect] = pray_ongoing_duration;
              praySettings.pray_silent_duration[prayTimeSelect] = pray_silent_duration;
              praySettings.pray_incoming_alarm[prayTimeSelect] = pray_incoming_alarm;
              praySettings.pray_ongoing_alarm[prayTimeSelect] = pray_ongoing_alarm;
              editMode = PrayEditMenu_SaveSuccess; // go to Tersimpan
              matrixSettings.praySettings_save();
              matrixSettings.commit();
            }else{
              editMode = PrayEditMenu_SilentEdit; // go to Tenang
              optionSelect = 1;
            }
          }
          if ( millis() - lastTimeAtur > 5000 ){ editMode = 2; }
          break;
        }
        case PrayEditMenu_SaveSuccess: { // Tersimpan
          font_load(&font_kouzuNx6);
          font_text("Ter-",1,1,color_menuname);
          font_text("simpan",1,8,color_menuname);
          font_load(&icon_checklist);
          font_draw(32+max(min((int)((8*(millis()-lastTimeAtur))/1000),5),0),21,0,color_selected);
          if(millis() - lastTimeAtur > 2000){ // back to menu
            editMode = PrayEditMenu_PrayLists;
          }
          break;
        }
        case PrayEditMenu_PrayLists: { // Daftar shalat
          int dd = timeinfo.tm_mday-1;
          int mm = timeinfo.tm_mon;

          // Smooth horizontal scroll in fixed-point (256 = 1 item = 32px)
          // Clamped to [0..4] in non-mini mode so 4x32px slots never wrap past Imsak or Isya
          int targetIdx = editorMiniMode ? prayTimeSelect : min(max(prayTimeSelect - 1, 0), 4);
          int animTarget = targetIdx * 256;
          if (millis() - menuSelectLastTime > 15) {
            menuSelectAnim += (animTarget - menuSelectAnim) / 4;
            if (abs(animTarget - menuSelectAnim) < 4) menuSelectAnim = animTarget;
            menuSelectLastTime = millis();
          }

          int count = editorMiniMode ? 1 : 4;
          int startIdx = menuSelectAnim >> 8;
          int subOff = ((menuSelectAnim & 255) * 32) >> 8;

          for (int k = 0; k <= count; k++) {
            int idx = startIdx + k;
            if (idx < 0 || idx >= 8) continue;
            int cellX = (editorMiniMode ? ox : 0) + k * 32 - subOff;
            if (cellX <= -32 || cellX >= (editorMiniMode ? ox + 32 : 128)) continue;

            int w = get_salah_time(mm, dd, idx);
            bool isSel = (idx == prayTimeSelect);
            sprintf(buff, "%02d:%02d", (w/60/60)%24, (w/60)%60);
            font_load(&font_kouzuNx8);
            font_text(buff, cellX + 3, 8, isSel ? color_menuname : color_deselect);
            font_load(&font_kouzuNx6);
            font_text(prayTimesNameFull[idx], cellX + 3, 0, isSel ? color_highlight : color_deselect);
          }

          if ( buttonPress == BUTTON_UP ){
            lastTimeAtur = millis();
            if(prayTimeSelect>0){
              prayTimeSelect--;
            }else{ // go back to main menu
              screenMode = ScreenMode_MenuList;
              menuSelectAnim = menuSelect*256+128;
            }
          }
          if ( buttonPress == BUTTON_DW ){ 
            lastTimeAtur = millis();
            if(prayTimeSelect<7){
              prayTimeSelect++; 
            }else{ // dont go to anywhere
            }
          }
          if ( buttonPress == BUTTON_OK ){
            pray_time_offset = praySettings.pray_time_offset[prayTimeSelect];
            pray_incoming_duration = praySettings.pray_incoming_duration[prayTimeSelect];
            pray_ongoing_duration = praySettings.pray_ongoing_duration[prayTimeSelect];
            pray_silent_duration = praySettings.pray_silent_duration[prayTimeSelect];
            pray_incoming_alarm = praySettings.pray_incoming_alarm[prayTimeSelect];
            pray_ongoing_alarm = praySettings.pray_ongoing_alarm[prayTimeSelect];
            editMode = PrayEditMenu_OffsetEdit; // go to geser
            menuSelectLastTime = millis();
            lastTimeAtur = millis();
            optionSelect = 0;
          }
        }
      }
    }

    int msgSelect = 0;
    bool msgEditing = false;
    void draw_msgedit(int t, int ox=0, int oy=0) {
      static const char* msgLabelsFull[] = {
        "Pesan Panjang 1",
        "Pesan Panjang 2",
        "Pesan Pendek 1",
        "Pesan Pendek 2",
        "Pesan Pendek 3",
        "Pesan Pendek 4",
      };
      static const char* msgLabelsMini[] = {
        "Panjang 1",
        "Panjang 2",
        "Pendek 1",
        "Pendek 2",
        "Pendek 3",
        "Pendek 4",
      };
      static const char* msgShortTags[] = {
        "MG1:", "MG2:", "S1:", "S2:", "S3:", "S4:"
      };

      if (!msgEditing) {
        if (editorMiniMode) {
          font_load(&font_kouzu3x5);
          font_text(msgLabelsMini[msgSelect], 1, 2, color_menuname);
          font_load(&font_kouzu4x5);
        } else {
          font_load(&font_kouzu5x6);
          font_text(msgLabelsFull[msgSelect], 1, 1, color_menuname);
          font_load(&font_kouzuNx6);
        }

        const char* preview = (msgSelect < 2)
          ? matrixSettings.im->message[msgSelect].message
          : matrixSettings.sm->message[msgSelect - 2].message;

        int maxW = editorMiniMode ? 30 : 126;
        int w = font_width(preview);
        int xPos = 1;
        if (w > maxW) {
          int elapsed = max(0, int(millis() - lastTimeAtur) - 700);
          xPos = 1 - ((elapsed * 18 / 1000) % (w + 16));
        }
        font_text(preview, xPos, 9, color_selected);

        if (buttonPress == BUTTON_UP) {
          lastTimeAtur = millis();
          if (msgSelect > 0) {
            msgSelect--;
          } else {
            screenMode = ScreenMode_MenuList;
            menuSelectAnim = menuSelect * 256 + 128;
          }
        }
        if (buttonPress == BUTTON_DW) {
          lastTimeAtur = millis();
          if (msgSelect < 5) msgSelect++;
        }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          if (msgSelect < 2) {
            int maxLen = (msgSelect == 0) ? (sizeof(matrixSettings.im->message[0].message) - 1) : (LONG_MSG2_SIZE - 1);
            startTextEdit(matrixSettings.im->message[msgSelect].message, maxLen, false);
          } else {
            startTextEdit(matrixSettings.sm->message[msgSelect - 2].message,
                          sizeof(matrixSettings.sm->message[msgSelect - 2].message) - 1, false);
          }
          msgEditing = true;
        }
        return;
      }

      bool submitted = false;
      const char* tag = editorMiniMode ? "" : msgShortTags[msgSelect];
      if (updateAndDrawTextEditor(tag, submitted)) {
        if (submitted) {
          if (msgSelect < 2) {
            matrixSettings.instanceMessages_save();
          } else {
            matrixSettings.shortMessages_save();
          }
          matrixSettings.commit();
        }
        msgEditing = false;
        lastTimeAtur = millis();
      }
    }
    
    BrightSchedules brightSchedBackup;
    int bSchedRow = 0;      // 0 = Master Aktif, 1..4 = Slot 1..4, 5 = Simpan?, 6 = Batal?, 7 = Tersimpan
    int bSchedField = 0;    // Within slot: 0 = Hour, 1 = Min, 2 = Brightness, 3 = Slot Active
    bool bSchedModify = false;

    void brightSchedInit() {
      brightSchedBackup = brightSchedules;
      bSchedRow = 0;
      bSchedField = 0;
      bSchedModify = false;
      lastTimeAtur = millis();
    }

    void draw_brightsched(int t, int ox = 0, int oy = 0) {
      char buff[32];

      // Row 5: Simpan?
      if (bSchedRow == 5) {
        font_load(&font_kouzuNx6);
        font_text("Simpan?", 1, 1, color_menuname);
        font_text("Iya",  2, 9, optionSelect == 0 ? color_highlight : color_deselect);
        font_text("Tak", 18, 9, optionSelect == 1 ? color_highlight : color_deselect);

        if (buttonPress == BUTTON_UP) { optionSelect = 0; lastTimeAtur = millis(); }
        if (buttonPress == BUTTON_DW) { optionSelect = 1; lastTimeAtur = millis(); }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          if (optionSelect == 0) {
            brightnessled = matrixSettings.ls->led_bright; // Restore active brightness after preview
            matrixSettings.brightSchedules_save();
            matrixSettings.commit();
            bSchedRow = 7;
          } else {
            bSchedRow = 4;
            bSchedField = 3;
          }
        }
        if (millis() - lastTimeAtur > 5000) { bSchedRow = 4; bSchedField = 3; }
        return;
      }

      // Row 6: Batal?
      if (bSchedRow == 6) {
        font_load(&font_kouzuNx6);
        font_text("Batal?", 1, 1, color_menuname);
        font_text("Iya",  2, 9, optionSelect == 0 ? color_highlight : color_deselect);
        font_text("Tak", 18, 9, optionSelect == 1 ? color_highlight : color_deselect);

        if (buttonPress == BUTTON_UP) { optionSelect = 0; lastTimeAtur = millis(); }
        if (buttonPress == BUTTON_DW) { optionSelect = 1; lastTimeAtur = millis(); }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          if (optionSelect == 0) {
            brightSchedules = brightSchedBackup;
            brightnessled = matrixSettings.ls->led_bright;
            screenMode = ScreenMode_MenuList;
            menuSelectAnim = menuSelect * 256 + 128;
          } else {
            bSchedRow = 0;
          }
        }
        if (millis() - lastTimeAtur > 5000) { bSchedRow = 0; }
        return;
      }

      // Row 7: Tersimpan
      if (bSchedRow == 7) {
        font_load(&font_kouzuNx6);
        font_text("Ter-", 1, 1, color_menuname);
        font_text("simpan", 1, 8, color_menuname);
        font_load(&icon_checklist);
        font_draw(32 + max(min((int)((8 * (millis() - lastTimeAtur)) / 1000), 5), 0), 21, 0, color_selected);
        if (millis() - lastTimeAtur > 2000) {
          screenMode = ScreenMode_MenuList;
          menuSelectAnim = menuSelect * 256 + 128;
        }
        return;
      }

      // Row 0: Master Enable ("Jadwal:")
      if (bSchedRow == 0) {
        font_load(&font_kouzuNx6);
        font_text("Jadwal:", 1, 1, color_menuname);
        font_text(brightSchedules.enabled ? "Aktif" : "Mati", 1, 9,
                  bSchedModify ? color_selected : color_highlight);

        if (buttonPress == BUTTON_UP) {
          lastTimeAtur = millis();
          if (bSchedModify) brightSchedules.enabled = true;
          else { bSchedRow = 6; optionSelect = 1; }
        }
        if (buttonPress == BUTTON_DW) {
          lastTimeAtur = millis();
          if (bSchedModify) brightSchedules.enabled = false;
          else { bSchedRow = 1; bSchedField = 0; }
        }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          bSchedModify = !bSchedModify;
        }
        return;
      }

      // Rows 1..4: Slot 1..4
      int idx = bSchedRow - 1;
      BrightSchedule& s = brightSchedules.slot[idx];

      // Top line: "J1 05:30" (highlighted on HH or MM when field 0 or 1)
      font_load(&font_kouzu3x5);
      sprintf(buff, "J%d %02d:%02d", idx + 1, s.hour, s.minute);
      font_text(buff, 1, 2, color_deselect);
      if (bSchedField == 0) {
        sprintf(buff, "   %02d", s.hour);
        font_text(buff, 1, 2, bSchedModify ? color_selected : color_highlight);
      } else if (bSchedField == 1) {
        sprintf(buff, "      %02d", s.minute);
        font_text(buff, 1, 2, bSchedModify ? color_selected : color_highlight);
      }

      // Bottom line: Brightness ("255") on left, Slot status ("On"/"Off") on right
      sprintf(buff, "%3d", s.brightness);
      font_text(buff, 1, 9, bSchedField == 2 ? (bSchedModify ? color_selected : color_highlight) : color_deselect);

      const char* stStr = s.active ? "On" : "Off";
      font_text(stStr, 31 - font_width(stStr), 9,
                bSchedField == 3 ? (bSchedModify ? color_selected : color_highlight) : color_deselect);

      // Live brightness preview while editing brightness field
      if (bSchedField == 2 && bSchedModify) {
        brightnessled = s.brightness;
      } else {
        brightnessled = matrixSettings.ls->led_bright;
      }

      if (buttonPress == BUTTON_UP) {
        lastTimeAtur = millis();
        if (bSchedModify) {
          switch (bSchedField) {
            case 0: s.hour = (s.hour + 1) % 24; break;
            case 1:
              if (s.minute == 59) {
                s.minute = 0;
                s.hour = (s.hour + 1) % 24;
              } else {
                s.minute++;
              }
              break;
            case 2: s.brightness = (s.brightness < 255) ? (s.brightness + 1) : 255; break;
            case 3: s.active = true; break;
          }
        } else {
          if (bSchedField > 0) bSchedField--;
          else if (bSchedRow > 1) { bSchedRow--; bSchedField = 3; }
          else { bSchedRow = 0; }
        }
      }
      if (buttonPress == BUTTON_DW) {
        lastTimeAtur = millis();
        if (bSchedModify) {
          switch (bSchedField) {
            case 0: s.hour = (s.hour + 23) % 24; break;
            case 1:
              if (s.minute == 0) {
                s.minute = 59;
                s.hour = (s.hour + 23) % 24;
              } else {
                s.minute--;
              }
              break;
            case 2: s.brightness = (s.brightness > 0) ? (s.brightness - 1) : 0; break;
            case 3: s.active = false; break;
          }
        } else {
          if (bSchedField < 3) bSchedField++;
          else if (bSchedRow < 4) { bSchedRow++; bSchedField = 0; }
          else { bSchedRow = 5; optionSelect = 1; }
        }
      }
      if (buttonPress == BUTTON_OK) {
        lastTimeAtur = millis();
        bSchedModify = !bSchedModify;
        if (!bSchedModify) {
          brightnessled = matrixSettings.ls->led_bright;
        }
      }
    }

    LightPowerSettings lpBackup;
    char lpTextBackup[32];
    int lpStep = 0;       // 0=Status, 1=Start HH:MM, 2=Duration HH:MM, 3=Text, 4=Simpan?, 5=Batal?, 6=Tersimpan
    int lpField = 0;      // 0=Hour, 1=Minute
    bool lpModify = false;
    bool lpEditingText = false;

    void lightPowerInit() {
      lpBackup = lightPower;
      lpStep = 0;
      lpField = 0;
      lpModify = false;
      lpEditingText = false;
      lastTimeAtur = millis();
    }

    void draw_lightpower(int t, int ox = 0, int oy = 0) {
      char buff[36];

      // Step 3b: Full Carousel Text Editor for banner text
      if (lpEditingText) {
        bool submitted = false;
        const char* tag = editorMiniMode ? "" : "TXT:";
        if (updateAndDrawTextEditor(tag, submitted)) {
          if (!submitted) {
            memcpy(lightPower.text, lpTextBackup, sizeof(lightPower.text));
          }
          lpEditingText = false;
          lastTimeAtur = millis();
        }
        return;
      }

      // Step 4: Simpan?
      if (lpStep == 4) {
        font_load(&font_kouzuNx6);
        font_text("Simpan?", 1, 1, color_menuname);
        font_text("Iya",  2, 9, optionSelect == 0 ? color_highlight : color_deselect);
        font_text("Tak", 18, 9, optionSelect == 1 ? color_highlight : color_deselect);

        if (buttonPress == BUTTON_UP) { optionSelect = 0; lastTimeAtur = millis(); }
        if (buttonPress == BUTTON_DW) { optionSelect = 1; lastTimeAtur = millis(); }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          if (optionSelect == 0) {
            matrixSettings.lightPower_save(); // Persist struct to EEPROM/FS
            matrixSettings.commit();
            lpStep = 6;
          } else {
            lpStep = 3;
          }
        }
        if (millis() - lastTimeAtur > 5000) { lpStep = 3; }
        return;
      }

      // Step 5: Batal?
      if (lpStep == 5) {
        font_load(&font_kouzuNx6);
        font_text("Batal?", 1, 1, color_menuname);
        font_text("Iya",  2, 9, optionSelect == 0 ? color_highlight : color_deselect);
        font_text("Tak", 18, 9, optionSelect == 1 ? color_highlight : color_deselect);

        if (buttonPress == BUTTON_UP) { optionSelect = 0; lastTimeAtur = millis(); }
        if (buttonPress == BUTTON_DW) { optionSelect = 1; lastTimeAtur = millis(); }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          if (optionSelect == 0) {
            lightPower = lpBackup;
            screenMode = ScreenMode_MenuList;
            menuSelectAnim = menuSelect * 256 + 128;
          } else {
            lpStep = 0;
          }
        }
        if (millis() - lastTimeAtur > 5000) { lpStep = 0; }
        return;
      }

      // Step 6: Tersimpan
      if (lpStep == 6) {
        font_load(&font_kouzuNx6);
        font_text("Ter-", 1, 1, color_menuname);
        font_text("simpan", 1, 8, color_menuname);
        font_load(&icon_checklist);
        font_draw(32 + max(min((int)((8 * (millis() - lastTimeAtur)) / 1000), 5), 0), 21, 0, color_selected);
        if (millis() - lastTimeAtur > 2000) {
          screenMode = ScreenMode_MenuList;
          menuSelectAnim = menuSelect * 256 + 128;
        }
        return;
      }

      // Step 0: Enable / Disable ("Tenang:")
      if (lpStep == 0) {
        font_load(&font_kouzuNx6);
        font_text("Tenang:", 1, 1, color_menuname);
        font_text(lightPower.enabled ? "Aktif" : "Mati", 1, 9,
                  lpModify ? color_selected : color_highlight);

        if (buttonPress == BUTTON_UP) {
          lastTimeAtur = millis();
          if (lpModify) lightPower.enabled = true;
          else { lpStep = 5; optionSelect = 1; }
        }
        if (buttonPress == BUTTON_DW) {
          lastTimeAtur = millis();
          if (lpModify) lightPower.enabled = false;
          else { lpStep = 1; lpField = 0; }
        }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          lpModify = !lpModify;
        }
        return;
      }

      // Step 1: Start Time ("Mulai:" -> HH:MM)
      if (lpStep == 1) {
        font_load(&font_kouzuNx6);
        font_text("Mulai:", 1, 1, color_menuname);

        font_load(&font_kouzu3x5);
        sprintf(buff, "%02d:%02d", lightPower.startHour, lightPower.startMinute);
        font_text(buff, 1, 9, color_deselect);
        sprintf(buff, lpField == 0 ? "%02d " : "   ", lightPower.startHour);
        sprintf(buff, lpField == 1 ? "%s%02d" : "%s  ", buff, lightPower.startMinute);
        font_text(buff, 1, 9, lpModify ? color_selected : color_highlight);

        if (buttonPress == BUTTON_UP) {
          lastTimeAtur = millis();
          if (lpModify) {
            if (lpField == 0) lightPower.startHour = (lightPower.startHour + 1) % 24;
            else {
              if (lightPower.startMinute == 59) {
                lightPower.startMinute = 0;
                lightPower.startHour = (lightPower.startHour + 1) % 24;
              } else {
                lightPower.startMinute++;
              }
            }
          } else {
            if (lpField > 0) lpField--;
            else lpStep = 0;
          }
        }
        if (buttonPress == BUTTON_DW) {
          lastTimeAtur = millis();
          if (lpModify) {
            if (lpField == 0) lightPower.startHour = (lightPower.startHour + 23) % 24;
            else {
              if (lightPower.startMinute == 0) {
                lightPower.startMinute = 59;
                lightPower.startHour = (lightPower.startHour + 23) % 24;
              } else {
                lightPower.startMinute--;
              }
            }
          } else {
            if (lpField < 1) lpField++;
            else { lpStep = 2; lpField = 0; }
          }
        }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          lpModify = !lpModify;
        }
        return;
      }

      // Step 2: Duration in Hours:Minutes ("Durasi:" -> HH:MM, up to 23:59)
      if (lpStep == 2) {
        int durH = lightPower.durationMinutes / 60;
        int durM = lightPower.durationMinutes % 60;

        font_load(&font_kouzuNx6);
        font_text("Durasi:", 1, 1, color_menuname);

        font_load(&font_kouzu3x5);
        sprintf(buff, "%02d:%02d", durH, durM);
        font_text(buff, 1, 9, color_deselect);
        sprintf(buff, lpField == 0 ? "%02d " : "   ", durH);
        sprintf(buff, lpField == 1 ? "%s%02d" : "%s  ", buff, durM);
        font_text(buff, 1, 9, lpModify ? color_selected : color_highlight);

        if (buttonPress == BUTTON_UP) {
          lastTimeAtur = millis();
          if (lpModify) {
            int step = (lpField == 0) ? 60 : 1;
            int next = (int)lightPower.durationMinutes + step;
            lightPower.durationMinutes = (next > 1439) ? 1439 : next;
          } else {
            if (lpField > 0) lpField--;
            else { lpStep = 1; lpField = 1; }
          }
        }
        if (buttonPress == BUTTON_DW) {
          lastTimeAtur = millis();
          if (lpModify) {
            int step = (lpField == 0) ? 60 : 1;
            int next = (int)lightPower.durationMinutes - step;
            lightPower.durationMinutes = (next < 0) ? 0 : next;
          } else {
            if (lpField < 1) lpField++;
            else { lpStep = 3; }
          }
        }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          lpModify = !lpModify;
        }
        return;
      }

      // Step 3: Custom Banner Text Preview & Carousel Launch ("Teks:")
      if (lpStep == 3) {
        font_load(&font_kouzuNx6);
        font_text("Teks:", 1, 1, color_menuname);

        int w = font_width(lightPower.text);
        int xPos = 1;
        if (w > 30) {
          int elapsed = max(0, int(millis() - lastTimeAtur) - 700);
          xPos = 1 - ((elapsed * 18 / 1000) % (w + 16));
        }
        font_text(lightPower.text, xPos, 9, color_highlight);

        if (buttonPress == BUTTON_UP) {
          lastTimeAtur = millis();
          lpStep = 2;
          lpField = 1;
        }
        if (buttonPress == BUTTON_DW) {
          lastTimeAtur = millis();
          lpStep = 4;
          optionSelect = 1;
        }
        if (buttonPress == BUTTON_OK) {
          lastTimeAtur = millis();
          memcpy(lpTextBackup, lightPower.text, sizeof(lpTextBackup));
          startTextEdit(lightPower.text, sizeof(lightPower.text) - 1, false);
          lpEditingText = true;
        }
      }
    }

    enum LedEditMenus {
      LedEditMenu_OverallEdit,
      LedEditMenu_ValueEdit,
      LedEditMenu_PlaneDimAEdit,
      LedEditMenu_PlaneDimBEdit,
      LedEditMenu_PwmBitsEdit,
      LedEditMenu_BcmBitsEdit,
      LedEditMenu_PeriodEdit,
      LedEditMenu_VSyncEdit,
      LedEditMenu_SaveDialog,
      LedEditMenu_CancelDialog,
      LedEditMenu_SaveSuccess,
      LedEditMenu_EnterEdit,
    };
    uint8_t ledEditValues[8];
    void draw_lededit(int t, int ox=0, int oy=0){
      // 1. All: 255 // Overall Led Brightness
      // 2. Val: 255 // Overall Pixel Value (data-wise)
      // 3. DimA: 15 // Dim Panel A bitshift
      // 4. DimB: 15 // Dim Panel B bitshift
      // 5. BcmLv: 8 // BCM Levels
      // 6. BitD: 16 // Bit depth Levels
      // 7. Prd: 255 // Period
      // 8. Vsync: 0 // Vsync, 0: unlocked fps, 1-8: n display refresh per frame update 
      char buff[40];
      const char *ledEditNames[] = {  "All:", "Val:", "DimA:", "DimB:", "BcmLv:", "BitD:", "Prd:", "Vsync:" };
      uint8_t ledEditLimits[]    = {     255,    255,      16,      16,        8,      16,    255,        8 };
      uint8_t ledEditMinval[]    = {       0,      0,       0,       0,        0,       1,      1,        0 };
      
      
      switch(editMode){
        case LedEditMenu_SaveDialog: { // Simpan ?
          // Simpan?
          // Iya Tak
          font_load(&font_kouzuNx6);
          font_text("Simpan?",1,1,color_menuname);
          font_text("Iya", 2,9,optionSelect==0?color_highlight:color_deselect);
          font_text("Tak",18,9,optionSelect==1?color_highlight:color_deselect);

          if ( buttonPress == BUTTON_UP ){ optionSelect = 0; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_DW ){ optionSelect = 1; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_OK ){
            lastTimeAtur = millis();
            if (optionSelect == 0){ // save settings
              saveDisplayConfig(matrixSettings.ls);
              matrixSettings.ledSettings_save();
              matrixSettings.commit();
              editMode = LedEditMenu_SaveSuccess; // go to Tersimpan
            }else{
              editMode = LedEditMenu_VSyncEdit; // go to Tenang
              optionSelect = 0;
            }
          }
          if ( millis() - lastTimeAtur > 5000 ){
            editMode = LedEditMenu_VSyncEdit; 
            optionSelect = 0;
          }
          break;
        }
        case LedEditMenu_CancelDialog: { // Batal ?
          // Batal?
          // Iya Tak
          font_load(&font_kouzuNx6);
          font_text("Batal?",1,1,color_menuname);
          font_text("Iya", 2,9,optionSelect==0?color_highlight:color_deselect);
          font_text("Tak",18,9,optionSelect==1?color_highlight:color_deselect);

          if ( buttonPress == BUTTON_UP ){ 
            optionSelect = 0; lastTimeAtur = millis(); 
          }
          if ( buttonPress == BUTTON_DW ){ 
            optionSelect = 1; lastTimeAtur = millis(); 
          }
          if ( buttonPress == BUTTON_OK ){
            if(optionSelect){
              editMode = 0;
              optionSelect = 0;
            }else{
              loadDisplayConfig(matrixSettings.ls);
              screenMode = ScreenMode_MenuList; 
              menuSelectAnim = menuSelect*256+128;
            }
            lastTimeAtur = millis();
          }
          if ( millis() - lastTimeAtur > 5000 ){ editMode = 0; }
          break;
        }
        case LedEditMenu_SaveSuccess: { // Tersimpan
          font_load(&font_kouzuNx6);
          font_text("Ter-",1,1,color_menuname);
          font_text("simpan",1,8,color_menuname);
          font_load(&icon_checklist);
          font_draw(32+max(min((int)((8*(millis()-lastTimeAtur))/1000),5),0),21,0,color_selected);
          if(millis() - lastTimeAtur > 2000){ // back to menu
            screenMode = ScreenMode_MenuList;
            menuSelectAnim = menuSelect*256+128;
          }
          break;
        }
        case LedEditMenu_EnterEdit:{
          Serial.println("entering edit");
          ledEditValues[0] = brightnessled;
          ledEditValues[1] = brightnessval;
          ledEditValues[2] = planedimA;
          ledEditValues[3] = planedimB;
          ledEditValues[4] = bitextend;
          ledEditValues[5] = bitlimit+1;
          ledEditValues[6] = delayval/64;
          ledEditValues[7] = vsync;
          editMode = 0;
          break;
        }
        default:{
          if(editMode < LedEditMenu_PeriodEdit){
            draw_particles(millis());
            char tt = (millis()%10240)/40;
            for(char y=0;y<8;y++)
              for(char x=0;x<32;x++){
                float k = (sint((x+y-tt)*4)+1.f)/2.f; k *= k; k *= k;
                int l = display.getPixel(x,y)+k*4.f;
                pixel(ox+x,oy+y,min(l,255),255);
              }

            for(int y=0; y<8; y++){
              for(int x=0; x<32; x++){
                pixel(ox+x,oy+y+8,hueRG(x+y*32,frames*2));
              }
            }
            font_load(&font_kouzuNx6);
            const char* text_antialias_enable = "Anti Alias Enabled";
            const char* text_antialias_unable = "Anti Alias Unabled";
            float x = 7*sin((float)(millis()%31416)/5000);
            float y = 7*cos((float)(millis()%31416)/5000);
            font_drawfunc(&pixelvignet);
            font_text(text_antialias_enable,32+40-font_width(text_antialias_enable)/2+(float)x,1,255);
            font_text(text_antialias_unable,32+40-font_width(text_antialias_unable)/2+(int  )x,9,255);
            font_text("+",128-12+x,5+y,255);
            font_drawfunc(&pixel);
          }else{
            for(int y=0; y<16; y++){
              for(int x=0; x<128; x+=16)
                pixel(ox+(frames&15)+  x,oy+y,hueRG(16*y+15,(x+(frames&15))*8));
            }
            font_load(&font_kouzuNx5);
            sprintf(buff,"%d fps", framespersec);
            font_text(buff,32-font_width(buff),11,color_menuname);
          }
          font_load(&font_kouzuNx6);
          font_text(ledEditNames[editMode],1,1,color_menuname);
          sprintf(buff,"%d", ledEditValues[editMode]);
          font_text(buff,32-font_width(buff),1,editModeModify?color_selected:color_highlight);
          if (buttonPress == BUTTON_UP)
            if(!editModeModify)
              if(editMode>0) editMode--; else {
                editMode = LedEditMenu_CancelDialog;
                lastTimeAtur = millis();
                optionSelect = 1;
              }
            else
              if(ledEditValues[editMode]<ledEditLimits[editMode]) ledEditValues[editMode]++;
          if (buttonPress == BUTTON_DW)
            if(!editModeModify)
              if(editMode<LedEditMenu_VSyncEdit) editMode++; else {
                editMode = LedEditMenu_SaveDialog;
                lastTimeAtur = millis();
                optionSelect = 1;
              }
            else
              if(ledEditValues[editMode]>ledEditMinval[editMode]) ledEditValues[editMode]--;
          if (buttonPress == BUTTON_OK)
            editModeModify = !editModeModify;
        }
      }
      brightnessled  = ledEditValues[0];
      brightnessval  = ledEditValues[1];
      planedimA      = ledEditValues[2];
      planedimB      = ledEditValues[3];
      bitextend      = ledEditValues[4];
      bitlimit       = ledEditValues[5]-1;
      delayval       = ledEditValues[6]*64;
      vsync          = ledEditValues[7];
    } // brightness menu edit

    CarouselTextEditor carouselEditor;
    bool editorMiniMode = false; // Set in drawUI: editorMiniMode = mini;

    enum WiFiSubModes {
      WiFiMode_Scanning,
      WiFiMode_List,
      WiFiMode_EditSSID,
      WiFiMode_EditPass,
      WiFiMode_Connecting,
      WiFiMode_Result
    };

    int wifiSubMode = WiFiMode_Scanning;
    int wifiListIdx = 0;
    int wifiNetCount = 0;
    uint32_t wifiStateMillis = 0;

    char wifiSsidBuf[33] = "";
    char wifiPassBuf[65] = "";
    char* textEditBuf = nullptr;
    int textEditMaxLen = 32;
    int textCursor = 0;
    int ribbonIdx = 0;

    static constexpr int RIBBON_TOKENS = 9;
    static constexpr int RIBBON_TOTAL  = RIBBON_TOKENS + 95; // 104 items

    void wifiMenuInit() {
      WiFi.scanDelete();
      WiFi.mode(WIFI_AP_STA);
      WiFi.scanNetworks(true); // Async non-blocking scan
      wifiSubMode = WiFiMode_Scanning;
      wifiListIdx = 1;
      wifiNetCount = 0;
      wifiStateMillis = millis();
    }

    void startTextEdit(char* buf, int maxLen, bool clearFirst) {
      carouselEditor.begin(buf, maxLen, clearFirst);
    }

    // Monospace 25x2 editor using font_kouzu4x5 (5px cell width, 1px left offset)
    bool updateAndDrawTextEditor(const char* label, bool& outSubmitted) {
      return carouselEditor.updateAndDraw(
        label, outSubmitted, editorMiniMode,
        color_menuname, color_deselect, color_selected, color_selectd2,
        lastTimeAtur
      );
    }

    void beginWiFiConnect() {
      debug_wifi_sta_connect = true;
      rtc.keep_sta_connected = true;
      WiFi.mode(WIFI_AP_STA);
      WiFi.begin(wifiSsidBuf, wifiPassBuf);
      wifiSubMode = WiFiMode_Connecting;
      wifiStateMillis = millis();
    }

    // Variable-width UI screens using font_kouzuNx6 directly
    void draw_wifimenu(int t, int ox = 0, int oy = 0) {
      char buff[48];
      font_load(&font_kouzuNx6);

      switch (wifiSubMode) {
        case WiFiMode_Scanning: {
          int res = WiFi.scanComplete();
          int dots = (millis() / 300) % 4;
          snprintf(buff, sizeof(buff), "Scan WiFi%.*s", dots, "...");
          font_text(buff, 1, 1, color_menuname);
          font_text("Tunggu sebentar", 1, 9, color_deselect);

          if (res >= 0) {
            wifiNetCount = res;
            wifiListIdx = (wifiNetCount > 0) ? 3 : 1;
            wifiSubMode = WiFiMode_List;
          } else if (buttonPress == BUTTON_OK) {
            WiFi.scanDelete();
            screenMode = ScreenMode_MenuList;
            menuSelectAnim = menuSelect * 256 + 128;
          }
          break;
        }

        case WiFiMode_List: {
          int totalItems = 3 + wifiNetCount;
          if (wifiListIdx >= totalItems) wifiListIdx = totalItems - 1;
          if (wifiListIdx < 0) wifiListIdx = 0;

          if (WiFi.status() == WL_CONNECTED) {
            snprintf(buff, sizeof(buff), "OK: %s", WiFi.localIP().toString().c_str());
          } else {
            snprintf(buff, sizeof(buff), "WiFi (%d ditemukan)", wifiNetCount);
          }
          font_text(buff, 1, 1, color_menuname);

          font_text(">", 0, 9, color_highlight);
          if (wifiListIdx == 0) {
            font_text("< Kembali", 5, 9, color_selected);
          } else if (wifiListIdx == 1) {
            font_text("+ Input SSID Manual", 5, 9, color_selected);
          } else if (wifiListIdx == 2) {
            font_text("~ Scan Ulang", 5, 9, color_selected);
          } else {
            int apIdx = wifiListIdx - 3;
            bool isOpen = (WiFi.encryptionType(apIdx) == ENC_TYPE_NONE);
            snprintf(buff, sizeof(buff), "%s%s (%ddB)",
                     isOpen ? "" : "*",
                     WiFi.SSID(apIdx).c_str(),
                     WiFi.RSSI(apIdx));
            // Smooth horizontal scroll if SSID + RSSI exceeds remaining 123px
            int w = font_width(buff);
            int xPos = 5;
            if (w > 123) {
              int elapsed = max(0, int(millis() - lastTimeAtur) - 800);
              xPos = 5 - ((elapsed * 18 / 1000) % (w + 16));
            }
            font_text(buff, xPos, 9, color_selected);
            display.fillRect(0, 8, 5, 8, display.color888(0, 0, 0));
            font_text(">", 0, 9, color_highlight);
          }

          if (buttonPress == BUTTON_UP) {
            lastTimeAtur = millis();
            wifiListIdx = (wifiListIdx - 1 + totalItems) % totalItems;
          }
          if (buttonPress == BUTTON_DW) {
            lastTimeAtur = millis();
            wifiListIdx = (wifiListIdx + 1) % totalItems;
          }
          if (buttonPress == BUTTON_OK) {
            lastTimeAtur = millis();
            if (wifiListIdx == 0) {
              WiFi.scanDelete();
              screenMode = ScreenMode_MenuList;
              menuSelectAnim = menuSelect * 256 + 128;
            } else if (wifiListIdx == 1) {
              strncpy(wifiSsidBuf, WiFi.SSID().c_str(), 32);
              wifiSsidBuf[32] = '\0';
              startTextEdit(wifiSsidBuf, 32, false);
              wifiSubMode = WiFiMode_EditSSID;
            } else if (wifiListIdx == 2) {
              wifiMenuInit();
            } else {
              int apIdx = wifiListIdx - 3;
              strncpy(wifiSsidBuf, WiFi.SSID(apIdx).c_str(), 32);
              wifiSsidBuf[32] = '\0';
              if (WiFi.encryptionType(apIdx) == ENC_TYPE_NONE) {
                wifiPassBuf[0] = '\0';
                beginWiFiConnect();
              } else {
                startTextEdit(wifiPassBuf, 64, true);
                wifiSubMode = WiFiMode_EditPass;
              }
            }
          }
          break;
        }

        case WiFiMode_EditSSID: {
          bool submitted = false;
          const char* tag = editorMiniMode ? "" : "SSID:";
          if (updateAndDrawTextEditor(tag, submitted)) {
            if (submitted && strlen(wifiSsidBuf) > 0) {
              startTextEdit(wifiPassBuf, 64, true);
              wifiSubMode = WiFiMode_EditPass;
            } else {
              wifiSubMode = WiFiMode_List;
            }
          }
          break;
        }

        case WiFiMode_EditPass: {
          bool submitted = false;
          const char* tag = editorMiniMode ? "" : "PASS:";
          if (updateAndDrawTextEditor(tag, submitted)) {
            if (submitted) beginWiFiConnect();
            else wifiSubMode = WiFiMode_List;
          }
          break;
        }

        case WiFiMode_Connecting: {
          uint32_t elapsed = (millis() - wifiStateMillis) / 1000;
          snprintf(buff, sizeof(buff), "Hubung (%lus)...", (unsigned long)elapsed);
          font_text(buff, 1, 1, color_menuname);
          font_text(wifiSsidBuf, 1, 9, color_selected);

          if (WiFi.status() == WL_CONNECTED) {
            wifiSubMode = WiFiMode_Result;
            wifiStateMillis = millis();
          } else if (elapsed >= 15 || buttonPress == BUTTON_OK) {
            wifiSubMode = WiFiMode_Result;
            wifiStateMillis = millis();
          }
          break;
        }

        case WiFiMode_Result: {
          if (WiFi.status() == WL_CONNECTED) {
            font_text("WiFi Terhubung!", 1, 1, color_selected);
            font_text(WiFi.localIP().toString().c_str(), 1, 9, color_menuname);
          } else {
            font_text("Gagal Terhubung", 1, 1, color_highlight);
            font_text("Tekan OK kembali", 1, 9, color_deselect);
          }

          if (buttonPress == BUTTON_OK || (millis() - wifiStateMillis > 4000)) {
            wifiSubMode = WiFiMode_List;
          }
          break;
        }
      }
    }

    enum AboutMenus {
      AboutMenu_Back,
      AboutMenu_AllMenus,
      AboutMenu_Settings,
      AboutMenu_Demo_1,
      AboutMenu_Demo_2,
      AboutMenu_Demo_3,
      AboutMenu_Demo_4,
      AboutMenu_Reset,
      AboutMenu_Restart,
    };
    int aboutMenu_arg0;
    void draw_about(int t, int ox=0, int oy=0){
      static const char *aboutMenuNames[] = {
        "Back",
        "About me",
        "Debug menus",
        "Screen tests",
        "Device status",
        "Memory status",
        "Clock sources",
        "Reset settings",
        "Restart",
      };
      // 1. Demo: 255 
      draw_particles(millis());

      char buff[40];
      switch(editMode){
        case AboutMenu_Back: {
          screenMode = ScreenMode_MenuList;
        }
        break;
        case AboutMenu_AllMenus: {
          font_load(&font_kouzuNx6);
          font_text(aboutMenuNames[optionSelect],1,1,color_menuname);
          if ( buttonPress == BUTTON_UP ){ 
            optionSelect -= optionSelect>0; 
            lastTimeAtur = millis(); 
          }
          if ( buttonPress == BUTTON_DW ){ 
            optionSelect += optionSelect < 8; 
            lastTimeAtur = millis(); 
          }
          if ( buttonPress == BUTTON_OK ){
            editMode = optionSelect;
            char a[] = { 0, 0, 1, 0, 0, 0, 0, 1, 0 }; // Index 7 (Reset) defaults to 1 ("Tak")
            optionSelect = a[optionSelect];
            aboutMenu_arg0 = 0;
            lastTimeAtur = millis(); 
          }
        }
        break;
        case AboutMenu_Settings: {
          char buff[32];
          const char* settingsmenus[] = {
            "Back",
            "Dual Buffer:",
            "Mini mode:",
            "Show FPS:",
            "Color mode:",
            "OTA Enable:",
            "Display stream:",
            "NTP sync:",
            "WiFi connect:",
          };
          bool* settingsbools[] = {
            &debug_dual_buffer,
            &debug_mini_mode,
            &debug_show_fps,
            &debug_color_mode,
            &debug_ota_enable,
            &debug_display_stream,
            &debug_ntp_sync,
            &debug_wifi_sta_connect,
          };

          // State 9: Simpan? dialog (aboutMenu_arg0: 0 = Iya, 1 = Tak)
          if (optionSelect == 9) {
            font_load(&font_kouzuNx6);
            font_text("Simpan?", 1, 1, color_menuname);
            font_text("Iya",  2, 9, aboutMenu_arg0 == 0 ? color_highlight : color_deselect);
            font_text("Tak", 18, 9, aboutMenu_arg0 == 1 ? color_highlight : color_deselect);

            if (buttonPress == BUTTON_UP) { aboutMenu_arg0 = 0; lastTimeAtur = millis(); }
            if (buttonPress == BUTTON_DW) { aboutMenu_arg0 = 1; lastTimeAtur = millis(); }
            if (buttonPress == BUTTON_OK) {
              lastTimeAtur = millis();
              if (aboutMenu_arg0 == 0) {
                saveDebugConfig(matrixSettings.ds);
                matrixSettings.debugSettings_save();
                matrixSettings.commit();
                optionSelect = 10; // Tersimpan
              } else {
                optionSelect = 8;
                aboutMenu_arg0 = 0;
              }
            }
            if (millis() - lastTimeAtur > 5000) {
              optionSelect = 8;
              aboutMenu_arg0 = 0;
            }
            break;
          }

          // State 10: Tersimpan confirmation
          if (optionSelect == 10) {
            font_load(&font_kouzuNx6);
            font_text("Ter-", 1, 1, color_menuname);
            font_text("simpan", 1, 8, color_menuname);
            font_load(&icon_checklist);
            font_draw(32 + max(min((int)((8 * (millis() - lastTimeAtur)) / 1000), 5), 0), 21, 0, color_selected);
            if (millis() - lastTimeAtur > 2000) {
              editMode = AboutMenu_AllMenus;
              optionSelect = AboutMenu_Settings;
            }
            break;
          }

          if (optionSelect > 8) optionSelect = 0;
          font_load(&font_kouzuNx6);
          font_text(settingsmenus[optionSelect], 1, 1, color_menuname);
          font_load(&font_kouzu3x5);
          if (optionSelect > 0) {
            sprintf(buff, "%s", *settingsbools[optionSelect - 1] ? "true" : "false");
            font_text(buff, 31 - font_width(buff), 9, aboutMenu_arg0 ? color_selected : color_highlight);
          }
          if (optionSelect == 1) { // dualbuffer
            font_load(&font_kouzuNx6);
            font_text("Free Block/Heap:", 64 + 1, 1, color_menuname);
            font_load(&font_kouzu3x5);
            sprintf(buff, "%u", ESP.getMaxFreeBlockSize());
            font_text(buff, 64 + 31 - font_width(buff), 9, color_selected);
            font_text("/", 64 + 32, 9, color_selectd2);
            sprintf(buff, "%u", ESP.getFreeHeap());
            font_text(buff, 96 + 31 - font_width(buff), 9, color_selected);
          }
          if (buttonPress == BUTTON_UP) {
            if (aboutMenu_arg0 && optionSelect > 0)
              *settingsbools[optionSelect - 1] = true;
            else
              optionSelect -= optionSelect > 0;
            lastTimeAtur = millis();
          }
          if (buttonPress == BUTTON_DW) {
            if (aboutMenu_arg0 && optionSelect > 0) {
              *settingsbools[optionSelect - 1] = false;
            } else if (optionSelect < 8) {
              optionSelect++;
            } else {
              // Reached end of debug menus -> enter Simpan? prompt defaulting to "Tak"
              optionSelect = 9;
              aboutMenu_arg0 = 1;
            }
            lastTimeAtur = millis();
          }
          if (buttonPress == BUTTON_OK) {
            if (optionSelect > 0) {
              aboutMenu_arg0 ^= 1;
            } else {
              editMode = AboutMenu_AllMenus;
              optionSelect = AboutMenu_Settings;
              lastTimeAtur = millis();
            }
          }
        }
        break;
        case AboutMenu_Demo_1: { // Demos Mono
          switch(optionSelect){
            case 0x00: {
              for(int y=0; y<16; y++){
                for(int x=0; x<128; x++){
                  pixel(x,y,hueRG(15+y*16,frames+x));
                }
              }
            }
            break;
            case 0x01: {
              for(int x=0; x<128; x++){
                int t = (1-sint(frames+x))*.5f*255.f;
                for(int y=0; y<16; y++){
                  pixel(x,y,hueRG(t,y*(512/16)+512/32));
                }
              }
            }
            break;
            case 0x02: drawDemo3(frames); break;
            case 0x03: drawDemo3(-frames); break;
            case 0x04: drawDemo0(frames); break;
            case 0x05: drawDemo0(-frames); break;
            case 0x06: drawDemo1(frames); break;
            case 0x07: drawDemo1(-frames); break;
            case 0x08: drawDemo0(0); break;
            case 0x09: drawDemo2(0); break;
          }
          if ( buttonPress == BUTTON_UP ){ optionSelect -= optionSelect> 0; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_DW ){ optionSelect += optionSelect< 8; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_OK ){
            editMode = AboutMenu_AllMenus;
            optionSelect = AboutMenu_Demo_1;
            lastTimeAtur = millis(); 
          }
        }
        break;
        case AboutMenu_Demo_2: { // Device status
          char buff[16];
          uint32_t up = millis64()/1000;
          if((millis()%1000)<500)
            sprintf(buff,"%03d:%02d:%02d",((up/60)/60),(up/60)%60,up%60);
          else
            sprintf(buff,"%03d %02d %02d",((up/60)/60),(up/60)%60,up%60);
          font_load(&font_kouzuNx6);
          font_text("Uptime:",1,1,color_menuname);
          font_load(&font_kouzuNx5);
          font_text(buff,32-font_width(buff),9,color_selected);
          if ( buttonPress == BUTTON_UP ){ optionSelect -= optionSelect> 0; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_DW ){ optionSelect += optionSelect<32; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_OK ){
            editMode = AboutMenu_AllMenus;
            optionSelect = AboutMenu_Demo_2;
            lastTimeAtur = millis(); 
          }
        }
        break;
        case AboutMenu_Demo_3: { // Memory status
          char buff[16];
          const char* statusmenus[] = {
            "Free Heap:", "Used Heap:", "Total Heap:", "Min Free:", "Free Block:", "Fragments:"
          };
          font_load(&font_kouzuNx6);
          font_text(statusmenus[optionSelect],1,1,color_menuname);

          switch(optionSelect){
            case 0: sprintf(buff,"%d",ESP.getFreeHeap()); break;
            case 1: sprintf(buff,"%d",freeHeapStart-ESP.getFreeHeap()); break;
            case 2: sprintf(buff,"%d",freeHeapStart); break;
            case 3: sprintf(buff,"%d",freeHeapMin); break;
            case 4: sprintf(buff,"%d",ESP.getMaxFreeBlockSize()); break;
            case 5: sprintf(buff,"%d %%",ESP.getHeapFragmentation()); break;
            
          }
          font_load(&font_kouzu3x5);
          font_text(buff,31-font_width(buff),9,color_selected);
          font_text(optionSelect<5?"bytes":"",32,9,color_selectd2);
          if ( buttonPress == BUTTON_UP ){ optionSelect -= optionSelect> 0; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_DW ){ optionSelect += optionSelect< 5; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_OK ){
            editMode = AboutMenu_AllMenus;
            optionSelect = AboutMenu_Demo_3;
            lastTimeAtur = millis(); 
          }
        }
        break;
        case AboutMenu_Demo_4: { // List of available time systems
          time_t now;
          int nowmillis;
          struct tm nowinfo;
          for(int i = 0; i < 3; i++){
            font_load(&font_kouzuNx6);
            switch(i){
              case 0:
                font_text("C:",2+i*42,5,rtc.time_ntp_synced||rtc.time_rtc_synced?color_selected:color_deselect);
                now = rtc.getUnixTimeFromCPU();
                nowmillis = rtc.getMillisFromCPU();;
                break;
              case 1:
                font_text("I:",2+i*42,5,rtc.time_ntp_synced?color_selected:color_deselect);
                now = rtc.getUnixTimeFromInternalRTC();
                nowmillis = rtc.getMillisFromInternalRTC();
                break;
              case 2:
                font_text("E:",2+i*42,5,rtc.time_rtc_synced?color_selected:color_deselect);
                now = rtc.getUnixTimeFromExternalRTC();
                nowmillis = rtc.getMillisFromExternalRTC();
                break;
              break;
            }
            nowinfo = *localtime(&now);
            drawDatePlain ( 9+i*42, 1,nowinfo,255);
            drawSmallClock(10+i*42, 9,nowinfo,255,nowmillis);
          }
          if ( buttonPress == BUTTON_UP ){ optionSelect -= optionSelect> 0; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_DW ){ optionSelect += optionSelect< 0; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_OK ){
            editMode = AboutMenu_AllMenus;
            optionSelect = AboutMenu_Demo_4;
            lastTimeAtur = millis(); 
          }
        }
        break;
        case AboutMenu_Reset: {
          font_load(&font_kouzuNx6);
          font_text("Reset?", 1, 1, color_menuname);
          font_text("Iya",  2, 9, optionSelect == 0 ? color_highlight : color_deselect);
          font_text("Tak", 18, 9, optionSelect == 1 ? color_highlight : color_deselect);

          if ( buttonPress == BUTTON_UP ){ optionSelect = 0; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_DW ){ optionSelect = 1; lastTimeAtur = millis(); }
          if ( buttonPress == BUTTON_OK ){
            lastTimeAtur = millis();
            if (optionSelect == 0){
              matrixSettings.reset_all();
              loadDisplayConfig(matrixSettings.ls);
              ESP.restart();
            } else {
              editMode = AboutMenu_AllMenus;
              optionSelect = AboutMenu_Reset;
            }
          }
          if ( millis() - lastTimeAtur > 5000 ){
            editMode = AboutMenu_AllMenus;
            optionSelect = AboutMenu_Reset;
          }
        }
        break;
        case AboutMenu_Restart: { // List of available time systems
          ESP.restart();
        }
        break;
      }
    } // brightness menu edit

  public:

    enum ScreenModes {
      ScreenMode_MainScreen,
      ScreenMode_EnterDialog,
      ScreenMode_MenuList,
      ScreenMode_EditMenu,
    };
    // screen state stuffs
    int lastTimeAtur;
    void drawUI(int t, int ox=0, int oy=0, bool mini=true) {
      color_highlight = (millis()%300<150?color_selected:color_selectd2);
      editorMiniMode = mini;
      font_drawfunc(&pixel);
      switch ( screenMode ){
        case ScreenMode_MainScreen : {
          if(mini)
            draw_mini(t, ox);
          else
            draw_main(t);
          if ( buttonPress == BUTTON_OK ){
            lastTimeAtur = millis();
            screenMode = ScreenMode_EnterDialog;
            optionSelect = 1; 
          }
          break;
        }
        case ScreenMode_EnterDialog : {
          draw_atur(t, ox);
          if ( millis() - lastTimeAtur > 5000 ){ screenMode = ScreenMode_MainScreen; }
          break;
        }
        case ScreenMode_MenuList : {
          draw_menu(millis()-lastTimeAtur, ox);
          if ( millis() - lastTimeAtur > 30000 ){ screenMode = ScreenMode_MainScreen; }
          break;
        }
        case ScreenMode_EditMenu: {
          switch ( menuSelect ){
            case EditMenu_Return:{
              screenMode = ScreenMode_MainScreen;
              break;
            }
            case EditMenu_DateEdit:{
              draw_dateedit(t, ox);
              break;
            }
            case EditMenu_PrayEdit:{
              draw_prayedit(t, ox);
              break;
            }
            case EditMenu_Messages:{
              draw_msgedit(t, ox);
              break;
            }
            case EditMenu_Settings:{
              draw_lededit(t, ox);
              break;
            }
            case EditMenu_BrightSched: {
              draw_brightsched(t, ox);
              break;
            }
            case EditMenu_LightPower: {
              draw_lightpower(t, ox);
              break;
            }
            case EditMenu_WiFi:{
              draw_wifimenu(t, ox);
              break;
            }
            case EditMenu_About:{
              draw_about(t, ox);
              break;
            }
            default: {
              screenMode = ScreenMode_MainScreen;
            }
          }
        }
      }
      frames++;
      frameslast;
      framespersec;
      framelastmilis;
      if(millis()-framelastmilis>1000){
        framelastmilis = millis();
        framespersec = frames - frameslast;
        frameslast += framespersec;
      }
    }
} UI_mini;

uint32_t frames, frameslast, framescountlast, flusheslast, planescountlast;
void monitor_fps(){
  int diff = millis() - lastMillis2;
  if( diff > 1000 ){
    lastMillis2 += 1000;
    char str_ups[8]; // Canvas Update Per Second
    char str_rps[8]; // Frame Refresh Per Second
    char str_pps[8]; // Plane Refresh Per Second
    char str_tps[8]; // Display Transfer Per Second
    char str_hep[8]; // Memory heap
    sprintf(str_ups,"%d", framesrefr-frameslast);
    sprintf(str_rps,"%d", framescount-framescountlast);
    sprintf(str_pps,"%d", planescount-planescountlast);
    sprintf(str_tps,"%d", flushesPerFrame-flusheslast);
    sprintf(str_tps,"%d", flushesPerFrame-flusheslast);
    sprintf(str_hep,"%d", ESP.getFreeHeap());
    Serial.printf("%5s, %5s, %5s, %5s, %5s\n", str_ups, str_rps, str_pps, str_tps, str_hep);
    frameslast = frames;
    planescountlast = planescount;
    framescountlast = framescount;
    flusheslast = flushesPerFrame;
  }
  frames++;
}

// END RTC STUFFS
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////