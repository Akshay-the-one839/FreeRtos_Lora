#ifndef LORA_TASK_H
#define LORA_TASK_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

extern SemaphoreHandle_t g_aux_event_semaphore;

void lora_rx_task(void *pvParameters);
void lora_tx_task(void *pvParameters);
void lora_isr_handler(void *arg);

#endif
