#ifndef WIFI_TASK_H
#define WIFI_TASK_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

extern EventGroupHandle_t g_wifi_event_group;

void wifi_task(void *pvParameters);
void wifi_init_sta(void);

#endif
