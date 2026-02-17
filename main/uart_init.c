#include "uart_init.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "UART_INIT";

SemaphoreHandle_t g_uart_mutex = NULL;

void uart_init_lora(void) {
    g_uart_mutex = xSemaphoreCreateMutex();
    if (g_uart_mutex == NULL) {
        ESP_LOGE(TAG, "Failed to create UART mutex");
        abort();
    }
    
    uart_config_t uart_config = {
        .baud_rate = LORA_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    ESP_ERROR_CHECK(uart_driver_install(LORA_UART_NUM, UART_BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(LORA_UART_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(LORA_UART_NUM, LORA_TX_PIN, LORA_RX_PIN, 
                                  UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    
    ESP_LOGI(TAG, "UART initialized: TX=%d, RX=%d, BAUD=%d", 
             LORA_TX_PIN, LORA_RX_PIN, LORA_BAUD);
}

int uart_read_lora(char *buffer, size_t max_len, TickType_t timeout) {
    if (xSemaphoreTake(g_uart_mutex, timeout) != pdTRUE) {
        return -1;
    }
    
    int len = uart_read_bytes(LORA_UART_NUM, (uint8_t *)buffer, max_len, timeout);
    
    xSemaphoreGive(g_uart_mutex);
    return len;
}

void uart_write_lora(const char *data, size_t len) {
    if (xSemaphoreTake(g_uart_mutex, pdMS_TO_TICKS(5000)) == pdTRUE) {
        uart_write_bytes(LORA_UART_NUM, data, len);
        xSemaphoreGive(g_uart_mutex);
    }
}
