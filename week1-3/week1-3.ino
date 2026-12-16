#include <WiFi.h>
#include <time.h>
#include "secret.h"
#include "esp_sntp.h"

// constants
const char* ntpServer = "nl.pool.ntp.org";

// global vars
const int glob_buf_size = (64 * sizeof(char));
char *glob_time_buf;

// connect with NTP server
void SNTP_connect(){
  const time_t old_past = 1577836800; // 2020-01-01T00:00:00Z printf("\r\nConnect to SNTP server\n");
  // init time protocol sync
  sntp_setoperatingmode (SNTP_OPMODE_POLL); 
  sntp_setservername(0, "pool.ntp.org");
  sntp_init();
  setenv("TZ", "CET-1CEST-2, M3.5.0/02:00:00, M10.5.0/03:00:00", 1);
  tzset();

  bool connected = false;
  while (not connected ) {
    delay(500);
    time_t now;
    if (time(&now) < old_past ) { // if there is no connection with NTP server than local time returns Unix epoch (1970 date)
      printf(".");
    }
    else {
      printf(" SNTP CONNECTED\r\n");
      connected = true;
    }
  }
}

// get current time
void getLocalTime(char * time_buf, int time_buf_size) {
  time_t now;
  struct tm timeinfo;
  time(&now);
  localtime_r(&now, &timeinfo);
  strftime(time_buf, time_buf_size, "%c", &timeinfo);
  return;
}

void WiFi_connect(){
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    printf(".");
  }
  printf(" WIFI CONNECTED\r\n");
}

void setup(){
  glob_time_buf = (char*)malloc(glob_buf_size);
  assert( glob_time_buf != NULL);
  WiFi_connect();
  SNTP_connect();
}

void loop(){
   getLocalTime(glob_time_buf, glob_buf_size);
   printf("Huidige tijd: %s ~Aron & Daniel\r\n", glob_time_buf);
   delay(3000);
}