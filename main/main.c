#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/gpio.h"

#include "system_init.h"
#include "state_manager.h"
#include "storage.h"
#include "gpio_init.h"
#include "lora_task.h"
#include "wifi_task.h"
#include "server_task.h"
#include "button_task.h"

static const char *TAG = "MAIN";

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    ESP_LOGE(TAG, "STACK OVERFLOW in task: %s", pcTaskName);
    abort();
}

static void check_internet_connectivity(void) {
    ESP_LOGI(TAG, "Checking internet connectivity...");
    
    vTaskDelay(pdMS_TO_TICKS(3000));
    
    if (state_try_lock(pdMS_TO_TICKS(5000))) {
        if (strlen(g_state.slave_id1) > 0) {
            state_unlock();
            
            int code = compare_id(g_state.slave_id1);
            
            if (state_try_lock(pdMS_TO_TICKS(5000))) {
                if (code == 200) {
                    g_state.internet_ready = true;
                    ESP_LOGI(TAG, "Internet check: OK");
                } else {
                    g_state.internet_ready = false;
                    ESP_LOGW(TAG, "Internet check: FAILED");
                }
                state_unlock();
            }
        } else {
            state_unlock();
            ESP_LOGW(TAG, "No slave ID configured");
        }
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "ESP32 LoRa Valve Control System - ESP-IDF v5.x");
    ESP_LOGI(TAG, "System initializing...");
    
    system_init_all();
    
    if (state_try_lock(pdMS_TO_TICKS(5000))) {
        storage_load_parameters(g_state.device_id, g_state.token_id,
                               g_state.slave_id1, g_state.slave_id2,
                               g_state.slave_id3);
        state_unlock();
    }
    
    g_aux_event_semaphore = xSemaphoreCreateBinary();
    if (g_aux_event_semaphore == NULL) {
        ESP_LOGE(TAG, "Failed to create AUX event semaphore");
        abort();
    }
    
    gpio_install_isr_service(0);
    gpio_isr_handler_add(AUX_PIN, lora_isr_handler, NULL);
    
    ESP_LOGI(TAG, "Creating FreeRTOS tasks...");
    
    xTaskCreatePinnedToCore(
        button_task,
        "ButtonTask",
        4096,
        NULL,
        1,
        NULL,
        0
    );
    
    xTaskCreatePinnedToCore(
        lora_rx_task,
        "LoRaRxTask",
        4096,
        NULL,
        3,
        NULL,
        1
    );
    
    xTaskCreatePinnedToCore(
        lora_tx_task,
        "LoRaTxTask",
        4096,
        NULL,
        2,
        NULL,
        1
    );
    
    xTaskCreatePinnedToCore(
        wifi_task,
        "WiFiTask",
        8192,
        NULL,
        2,
        NULL,
        0
    );
    
    xTaskCreatePinnedToCore(
        server_task,
        "ServerTask",
        8192,
        NULL,
        2,
        NULL,
        0
    );
    
    ESP_LOGI(TAG, "All tasks created");
    
    vTaskDelay(pdMS_TO_TICKS(5000));
    check_internet_connectivity();
    
    ESP_LOGI(TAG, "System running");
    
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
