#include "lora_task.h"
#include "uart_init.h"
#include "gpio_init.h"
#include "state_manager.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "LORA_TASK";

SemaphoreHandle_t g_aux_event_semaphore = NULL;

void IRAM_ATTR lora_isr_handler(void *arg) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(g_aux_event_semaphore, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static void process_lora_data(const char *data) {
    if (data[0] != '$') return;
    
    size_t len = strlen(data);
    if (len < 35) return;
    
    if (!state_try_lock(pdMS_TO_TICKS(5000))) {
        ESP_LOGW(TAG, "State mutex timeout");
        return;
    }
    
    strncpy(g_state.rec, data, sizeof(g_state.rec) - 1);
    g_state.rec[sizeof(g_state.rec) - 1] = '\0';
    
    g_state.SID[0] = data[1];
    g_state.SID[1] = '\0';
    
    g_state.vu1[0] = data[3];  g_state.vu1[1] = '\0';
    g_state.state1[0] = data[5]; g_state.state1[1] = '\0';
    
    g_state.vu2[0] = data[7];  g_state.vu2[1] = '\0';
    g_state.state2[0] = data[9]; g_state.state2[1] = '\0';
    
    g_state.vu3[0] = data[11];  g_state.vu3[1] = '\0';
    g_state.state3[0] = data[13]; g_state.state3[1] = '\0';
    
    g_state.vu4[0] = data[15];  g_state.vu4[1] = '\0';
    g_state.state4[0] = data[17]; g_state.state4[1] = '\0';
    
    g_state.vu5[0] = data[19];  g_state.vu5[1] = '\0';
    g_state.state5[0] = data[21]; g_state.state5[1] = '\0';
    
    g_state.vu6[0] = data[23];  g_state.vu6[1] = '\0';
    g_state.state6[0] = data[25]; g_state.state6[1] = '\0';
    
    g_state.vu7[0] = data[27];  g_state.vu7[1] = '\0';
    g_state.state7[0] = data[29]; g_state.state7[1] = '\0';
    
    g_state.vu8[0] = data[31];  g_state.vu8[1] = '\0';
    g_state.state8[0] = data[33]; g_state.state8[1] = '\0';
    
    if (strcmp(g_state.vu1, "1") == 0) {
        strcpy(g_state.vack1, (strcmp(g_state.state1, "1") == 0) ? "1" : "0");
    }
    if (strcmp(g_state.vu2, "2") == 0) {
        strcpy(g_state.vack2, (strcmp(g_state.state2, "1") == 0) ? "1" : "0");
    }
    if (strcmp(g_state.vu3, "3") == 0) {
        strcpy(g_state.vack3, (strcmp(g_state.state3, "1") == 0) ? "1" : "0");
    }
    if (strcmp(g_state.vu4, "4") == 0) {
        strcpy(g_state.vack4, (strcmp(g_state.state4, "1") == 0) ? "1" : "0");
    }
    if (strcmp(g_state.vu5, "5") == 0) {
        strcpy(g_state.vack5, (strcmp(g_state.state5, "1") == 0) ? "1" : "0");
    }
    if (strcmp(g_state.vu6, "6") == 0) {
        strcpy(g_state.vack6, (strcmp(g_state.state6, "1") == 0) ? "1" : "0");
    }
    if (strcmp(g_state.vu7, "7") == 0) {
        strcpy(g_state.vack7, (strcmp(g_state.state7, "1") == 0) ? "1" : "0");
    }
    if (strcmp(g_state.vu8, "8") == 0) {
        strcpy(g_state.vack8, (strcmp(g_state.state8, "1") == 0) ? "1" : "0");
    }
    
    g_state.server_update_pending = true;
    
    state_unlock();
    
    ESP_LOGI(TAG, "Processed: %s", data);
}

void lora_rx_task(void *pvParameters) {
    char uart_buffer[256];
    char receive_buffer[512];
    int buffer_pos = 0;
    bool receiving = false;
    
    ESP_LOGI(TAG, "LoRa RX task started");
    
    while (1) {
        if (xSemaphoreTake(g_aux_event_semaphore, portMAX_DELAY) == pdTRUE) {
            ESP_LOGI(TAG, "AUX interrupt triggered");
            
            vTaskDelay(pdMS_TO_TICKS(50));
            
            int len = uart_read_lora(uart_buffer, sizeof(uart_buffer) - 1, pdMS_TO_TICKS(100));
            
            if (len > 0) {
                uart_buffer[len] = '\0';
                
                for (int i = 0; i < len; i++) {
                    char c = uart_buffer[i];
                    
                    if (c == '$') {
                        buffer_pos = 0;
                        receiving = true;
                        receive_buffer[buffer_pos++] = c;
                    } else if (receiving) {
                        if (c == '\n' || c == '\r') {
                            if (buffer_pos > 0) {
                                receive_buffer[buffer_pos] = '\0';
                                process_lora_data(receive_buffer);
                                buffer_pos = 0;
                                receiving = false;
                            }
                        } else if (buffer_pos < sizeof(receive_buffer) - 1) {
                            receive_buffer[buffer_pos++] = c;
                        }
                    }
                }
            }
        }
    }
}

void lora_tx_task(void *pvParameters) {
    char tx_cmd[512];
    
    ESP_LOGI(TAG, "LoRa TX task started");
    
    while (1) {
        tx_cmd[0] = '\0';
        
        if (xSemaphoreTake(g_cmd_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            if (strlen(g_state.pending_cmd) > 0) {
                strncpy(tx_cmd, g_state.pending_cmd, sizeof(tx_cmd) - 1);
                tx_cmd[sizeof(tx_cmd) - 1] = '\0';
                g_state.pending_cmd[0] = '\0';
            }
            xSemaphoreGive(g_cmd_mutex);
        }
        
        if (strlen(tx_cmd) > 0) {
            ESP_LOGI(TAG, "Transmitting: %s", tx_cmd);
            
            gpio_isr_handler_remove(AUX_PIN);
            
            uart_write_lora(tx_cmd, strlen(tx_cmd));
            
            vTaskDelay(pdMS_TO_TICKS(100));
            
            gpio_isr_handler_add(AUX_PIN, lora_isr_handler, NULL);
        }
        
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
