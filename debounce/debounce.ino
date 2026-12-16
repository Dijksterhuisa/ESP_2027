
//debounce.ino from scratch

// LED is active HIGH
#define GPIO_LED 14
#define GPIO_BUTTON 25

static QueueHandle_t queue;

//
// Button Debounce task
//
static void debounce_task(void *argp) {
  uint32_t level, state = 0, last = 0xFFFFFFFF;
  uint32_t mask = 0x7FFFFFFF;
  bool event;

  for (;;) {
    level = !!digitalRead(GPIO_BUTTON);
    state = (state << 1) | level;
    if ( (state & mask) == mask || (state & mask) == 0) {
      if (level != last) {
        event = !!level;
        if (xQueueSendToBack(queue,&event,1) == pdPASS) {
          last = level;
        }
      }
      taskYIELD();
    }
  }
}

//
// LED queue receiving task
//
static void led_task(void *argp) {
  BaseType_t s;
  bool event, led = false;

  // light LED at setup
  digitalWrite(GPIO_LED, led);

  for (;;) {
    s = xQueueReceive(queue,&event,portMAX_DELAY);
    assert(s == pdPASS);
    if (event) {
      // button press
      // toggle LED
      led ^= true;
      digitalWrite(GPIO_LED, led);
    }
  }
}

//
// init
//
void setup() {
  int app_cpu = xPortGetCoreID();
  TaskHandle_t h;
  BaseType_t rc;

  delay(2000);
  queue = xQueueCreate(40,sizeof(bool));
  assert(queue);

  pinMode(GPIO_LED, OUTPUT);
  pinMode(GPIO_BUTTON, INPUT_PULLUP);

  rc = xTaskCreatePinnedToCore(debounce_task, "debounce", 2048, nullptr, 1, &h, app_cpu);
  assert(rc == pdPASS);
  assert(h);
  rc = xTaskCreatePinnedToCore(led_task, "led", 2048, nullptr, 1, &h, app_cpu);
  assert(rc == pdPASS);
  assert(h);
}
//
// main loop
//
void loop() {
  vTaskDelete(nullptr);
}
