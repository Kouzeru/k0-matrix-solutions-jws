/////////////////////////////////////
// To Hijri conversion
/////////////////////////////////////
struct hijri_date{
  uint8_t day;
  uint8_t month;
  uint16_t year; 
};

struct hijri_date convertToHijri(time_t masehi){
  struct tm timeinfo = *localtime(&masehi);
  int hr = timeinfo.tm_mday;
  int bln = timeinfo.tm_mon+1;
  int thn = timeinfo.tm_year+1900;
  struct hijri_date hijri;
  /*
  * Author: FahmyDoank (Fahmi al-Amri)
  *  THIS SOURCE CODE IS FREE FOR USE IN
  *  THE NAME OF ALLAH SUBHANAHU WA TA'ALA
  */
  
  int zjd, zl, zn, zj, bulan, hari, tahun;
  if ((thn > 1582) || ((thn == 1582) && (bln > 10)) || ((thn == 1582) && (bln == 10) && (hr > 14))) {
    zjd=((1461 * (thn + 4800 + ((bln - 14) / 12))) / 4) + ((367 * (bln - 2 - 12 * (((bln - 14) / 12)))) / 12) - ((3 * (((thn + 4900 + ((bln - 14) / 12)) / 100))) / 4) + hr - 32075;
  } else {
    zjd= 367 * thn - ((7 * (thn + 5001 + ((bln - 9) / 7))) / 4) + ((275 * bln) / 9) + hr + 1729777;
  }

  zl=zjd - 1948440 + 10632;
  zn=((zl - 1) / 10631);
  zl=zl - 10631 * zn + 354;
  zj=(((10985 - zl) / 5316)) * (((50 * zl) / 17719)) + ((zl / 5670)) * (((43 * zl) / 15238));
  zl=zl-(((30 - zj) / 15)) * (((17719 * zj) / 50))-((zj / 16)) * (((15238 * zj) / 43)) + 29;
  bulan=((24 * zl) / 709);
  hari=zl-((709 * bulan) / 24);
  tahun=30 * zn + zj - 30;

  // output-nya
  hijri.day = hari;
  hijri.month = bulan;
  hijri.year = tahun;

  return hijri;
}