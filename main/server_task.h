#ifndef SERVER_TASK_H
#define SERVER_TASK_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

extern SemaphoreHandle_t g_http_mutex;

void server_task(void *pvParameters);
int compare_id(const char *slave_id);
void update_server(void);
void read_server(const char *slave_id);

#endif
