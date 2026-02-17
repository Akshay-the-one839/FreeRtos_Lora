#include "button_task.h"
#include "gpio_init.h"
#include "storage.h"
#include "state_manager.h"
#include "esp_log.h"
#include "driver/gpio.h"

static const char *TAG = "BUTTON_TASK";

static void led_flash_sequence(int count, int on_ms, int off_ms) {
    for (int i = 0; i < count; i++) {
        gpio_set_level(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(on_ms));
        gpio_set_level(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(off_ms));
    }
}

static void check_button(void) {
    if (gpio_get_level(TRIGGER_PIN) == 0) {
        vTaskDelay(pdMS_TO_TICKS(50));
        
        if (gpio_get_level(TRIGGER_PIN) == 0) {
            ESP_LOGI(TAG, "Button pressed");
            
            led_flash_sequence(10, 500, 500);
            
            if (gpio_get_level(TRIGGER_PIN) == 0) {
                gpio_set_level(LED_PIN, 1);
                vTaskDelay(pdMS_TO_TICKS(2000));
                gpio_set_level(LED_PIN, 0);
                vTaskDelay(pdMS_TO_TICKS(1000));
                gpio_set_level(LED_PIN, 1);
                vTaskDelay(pdMS_TO_TICKS(2000));
                gpio_set_level(LED_PIN, 0);
                vTaskDelay(pdMS_TO_TICKS(1000));
                
                ESP_LOGI(TAG, "Button held - erasing config");
                storage_erase_parameters();
                
                ESP_LOGI(TAG, "Restarting...");
                vTaskDelay(pdMS_TO_TICKS(1000));
                esp_restart();
            }
            
            ESP_LOGI(TAG, "Configuration mode - manual config needed");
            gpio_set_level(LED_PIN, 1);
        }
    }
}

void button_task(void *pvParameters) {
    ESP_LOGI(TAG, "Button task started");
    
    while (1) {
        check_button();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
