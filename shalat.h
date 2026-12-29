////////////////////////////////////////////////////////////////////////////////////////////////////
// JADWAL WAKTU SHALAT
////////////////////////////////////////////////////////////////////////////////////////////////////

const char* prayTimesNameFull_normal[] = { "Imsak", "Shubuh", "Syuruq",  "Dhuha", "Dzuhur", "Ashar", "Maghrib",  "Isya'", };
const char* prayTimesNameFull_jumat[] = { "Imsak", "Shubuh", "Syuruq",  "Dhuha", "Jum'at", "Ashar", "Maghrib",  "Isya'", };
const char* prayTimesNameShort_normal[] = { "Imsak", "Subuh", "Syruq", "Dhuha", "Zuhur", "Ashar", "Magrb", "Isya'", };
const char* prayTimesNameShort_jumat[] = { "Imsak", "Subuh", "Syruq", "Dhuha", "Jumat", "Ashar", "Magrb", "Isya'", };
const char** prayTimesNameFull = prayTimesNameFull_normal;
const char** prayTimesNameShort = prayTimesNameShort_normal;

int get_salah_time_raw(int mm, int dd, int tt){
  int w = pgm_read_word(jadwal_shalat[mm]+dd*8+(tt%8));
  return ((((w>>12)&15)*600+((w>>8)&15)*60+((w>>4)&15)*10+(w&15)))*60;
}

int get_salah_time(int mm, int dd, int tt){
  int w = get_salah_time_raw(mm, dd, tt);
  return w + praySettings.pray_time_offset[tt%8];
}

int remainder(int dividend, int divisor) {
    int remainder = dividend % divisor;
    if (remainder < 0) {
        remainder += divisor;
    }
    return remainder;
}


static volatile int32_t salah_idx;
static volatile int32_t salah_time;
static volatile int32_t salah_next;

void update_salah_time(){
  if((timeinfo.tm_wday == 5) && (millis()%6000<3000)){
    prayTimesNameFull = prayTimesNameFull_jumat;
    prayTimesNameShort = prayTimesNameShort_jumat;
  }else{
    prayTimesNameFull = prayTimesNameFull_normal;
    prayTimesNameShort = prayTimesNameShort_normal;
  }
  int dd = timeinfo.tm_mday-1;
  int mm = timeinfo.tm_mon;
  int salah_min_sec = 60*60*24;
  int salah_min_idx = -1;
  for (int k=0; k<8; k++){
    int time_salah = get_salah_time(mm,dd,k);
    int time_salah_diff = remainder(now_time-time_salah, 60*60*24);
    if( time_salah_diff  < salah_min_sec ){
      salah_min_idx = k;
      salah_min_sec = time_salah_diff;
    }
  }
  salah_idx = salah_min_idx;
  salah_time = get_salah_time(mm,dd,salah_idx);
  salah_next = get_salah_time(mm,dd,salah_idx+1);
}