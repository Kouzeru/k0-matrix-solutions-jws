class TimeMath {
  public:
    static time_t add_seconds(time_t raw_time, int seconds) {
      return raw_time + seconds;
    }
    
    static time_t add_minutes(time_t raw_time, int minutes) {
      return raw_time + 60*minutes;
    }
    
    static time_t add_hours(time_t raw_time, int hours) {
      return raw_time + 60*60*hours;
    }
    
    static time_t add_days(time_t raw_time, int days) {
      return raw_time + 60*60*24*days;
    }
    
    static time_t add_months(time_t raw_time, int months) {
      struct tm time_info = *localtime(&raw_time);
      time_info.tm_mon += months;

      // Adjust the year and month if the month overflows
      while (time_info.tm_mon > 11) {
        time_info.tm_mon -= 12;
        time_info.tm_year++;
      }
      while (time_info.tm_mon < 0) {
        time_info.tm_mon += 12;
        time_info.tm_year--;
      }

      // Ensure the day is valid for the new month
      static const int days_in_month[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
      int max_day = days_in_month[time_info.tm_mon];
      // Handle leap year for February
      if (time_info.tm_mon == 1 && ((time_info.tm_year + 1900) % 4 == 0 && ((time_info.tm_year + 1900) % 100 != 0 || (time_info.tm_year + 1900) % 400 == 0))) {
        max_day = 29;
      }
      if (time_info.tm_mday > max_day) {
        time_info.tm_mday = max_day;
      }

      return mktime(&time_info);
    }

    static time_t add_years(time_t raw_time, int years) {
      struct tm time_info = *localtime(&raw_time);
      time_info.tm_year += years;

      // Ensure the day is valid for the new year (handling leap year)
      if (time_info.tm_mon == 1 && time_info.tm_mday == 29) {
        // Check if the new year is a leap year
        if (!((time_info.tm_year + 1900) % 4 == 0 && ((time_info.tm_year + 1900) % 100 != 0 || (time_info.tm_year + 1900) % 400 == 0))) {
          time_info.tm_mday = 28; // Not a leap year, set to 28th February
        }
      }
      
      return mktime(&time_info);
    }
};