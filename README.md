# ESP_2027
ESP github voor ESP opdrachten


How do you obtain the currently executing task handle?

taskhandle_t task;
printf (task);

or

task = uxTaskGetStackHighWaterMark(nullptr);
printf (task);

or

taskhandle_t taskh = xtaskgetcurrenttahandle();

How do you give up the CPU to another task?
vTasksusped(X)


