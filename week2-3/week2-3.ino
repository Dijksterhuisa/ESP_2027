// Hydraulic Press + timestamps
#include <WiFi.h>
#include <time.h>
#include "secret.h"
#include "esp_sntp.h"


// Hardware definition
#define GPIO_LED 14
#define GPIO_BUTTONL 26
#define GPIO_BUTTONR 25    

// global vars

const char* ntpServer = "nl.pool.ntp.org";
static QueueHandle_t queue;
static QueueHandle_t audit_queue;
static const int reset_press = -998;  

//
// TASK Button Debouncing:
//
static void debounce_task(void *argp) {
  unsigned button_gpio = *(unsigned *)argp;
  uint32_t level, state = 0;
  uint32_t mask = 0x7FFFFFFF;
  int event, last = -999;

  for (;;) {
    level = !digitalRead(button_gpio);
    state = (state << 1) | level;
    if ((state & mask) == mask)
      event = button_gpio;  // Press
    else
      event = -button_gpio;  // Release

    if (event != last) {
      if (xQueueSendToBack(queue, &event, 0) == pdPASS) {
        last = event;
      } else if (event < 0) {
        // Queue full, and we need to send a
        // button release event. Send a reset_press
        // event.
        do {
          xQueueReset(queue);  // Empty queue
        } while (xQueueSendToBack(queue, &reset_press, 0) != pdPASS);
        printf("RESET\n");
        last = event;
      }
    }
    taskYIELD();
  }
}

//
// TASK Hydraulic Press (LED)
//
static void press_task(void *argp) {
  static const uint32_t enable = (1 << GPIO_BUTTONL)
                                 | (1 << GPIO_BUTTONR);
  BaseType_t s;
  int event;
  uint32_t state = 0;
  bool press_active = false;

  // Make sure press is OFF
  digitalWrite(GPIO_LED, LOW);

  for (;;) {
    delay(10);
    s = xQueueReceive(
      queue,
      &event,
      portMAX_DELAY);
    assert(s == pdPASS);

    if (event == reset_press) {
      digitalWrite(GPIO_LED, LOW);
      state = 0;
      printf("RESET!!\n");
      continue;
    }

    if (event >= 0) {
      // Button press
      state |= 1 << event;
    } else {
      // Button release
      state &= ~(1 << -event);
    }

    if (state == enable) {
      // Activate press when both
      // Left and Right buttons are
      // pressed.
      digitalWrite(GPIO_LED, HIGH);

      if (!press_active) {
        time_t now;
        time(&now);
        if (xQueueSendToBack(audit_queue, &now, 0) == pdPASS) {
          printf("Timestamp toegevoegd aan audit_queue!\n");
          printf("Aantal timestamps: %u\n", (unsigned)uxQueueMessagesWaiting(audit_queue));
        }
        else {
          time_t oldest_aka_prullebak;
          xQueueReceive(audit_queue, &oldest_aka_prullebak, 0);
          xQueueSendToBack(audit_queue, &now, 0);
          printf("Timestamp toegevoegd aan audit_queue!\n");
          printf("Aantal timestamps: %u\n", (unsigned)uxQueueMessagesWaiting(audit_queue));
        }
        press_active = true;
      }
      

      
    } else {
      // Deactivate press
      digitalWrite(GPIO_LED, LOW);
      press_active = false;
    }
  }
}

//
//FUNCTION Connect to NTP Server 
//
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

//
// FUNCTION Connect to WIFI
//
void WiFi_connect(){
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    printf(".");
  }
  printf(" WIFI CONNECTED\r\n");
}


//
// Initialization:
//
void setup() {
  int app_cpu = xPortGetCoreID();
  static int left = GPIO_BUTTONL;
  static int right = GPIO_BUTTONR;
  TaskHandle_t h;
  BaseType_t rc;

  delay(2000);  // Allow USB to connect
  Serial.begin(115200);

  WiFi_connect();
  delay(2000);
  SNTP_connect();
  
  queue = xQueueCreate(10, sizeof(int));
  assert(queue);
  audit_queue = xQueueCreate(10, sizeof(time_t));
  assert(audit_queue);

  pinMode(GPIO_LED, OUTPUT);
  pinMode(GPIO_BUTTONL, INPUT_PULLUP);
  pinMode(GPIO_BUTTONR, INPUT_PULLUP);

  rc = xTaskCreatePinnedToCore(
    debounce_task,
    "debounceL",
    2048,    // Stack size
    &left,   // Left button gpio
    1,       // Priority
    &h,      // Task handle
    app_cpu  // CPU
  );
  assert(rc == pdPASS);
  assert(h);

  rc = xTaskCreatePinnedToCore(
    debounce_task,
    "debounceR",
    2048,    // Stack size
    &right,  // Right button gpio
    1,       // Priority
    &h,      // Task handle
    app_cpu  // CPU
  );
  assert(rc == pdPASS);
  assert(h);

  rc = xTaskCreatePinnedToCore(
    press_task,
    "led",
    2048,     // Stack size
    nullptr,  // Not used
    1,        // Priority
    &h,       // Task handle
    app_cpu   // CPU
  );
  assert(rc == pdPASS);
  assert(h);
  printf("ESP32 initilized\r\n");
}

// Not used:
void loop() {
}