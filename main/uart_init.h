#ifndef UART_INIT_H
#define UART_INIT_H

#include "driver/uart.h"
#include "freertos/semphr.h"

#define LORA_UART_NUM UART_NUM_2
#define LORA_TX_PIN   GPIO_NUM_17
#define LORA_RX_PIN   GPIO_NUM_16
#define LORA_BAUD     9600
#define UART_BUF_SIZE 1024

extern SemaphoreHandle_t g_uart_mutex;

void uart_init_lora(void);
int uart_read_lora(char *buffer, size_t max_len, TickType_t timeout);
void uart_write_lora(const char *data, size_t len);

#endif
