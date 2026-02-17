#include "system_init.h"
#include "storage.h"
#include "state_manager.h"
#include "gpio_init.h"
#include "uart_init.h"
#include "esp_log.h"

static const char *TAG = "SYS_INIT";

void system_init_all(void)
{
    ESP_LOGI(TAG, "System init start");

    storage_init();
    state_manager_init();

    // ✅ LOAD STORED CONFIG
    char dev[20] = {0}, tok[20] = {0}, s1[20] = {0}, s2[20] = {0}, s3[20] = {0};
    if (storage_load_parameters(dev, tok, s1, s2, s3)) {
        ESP_LOGI(TAG, "Device config loaded");
        state_try_lock(portMAX_DELAY);
        strncpy(g_state.device_id, dev, sizeof(g_state.device_id)-1);
        strncpy(g_state.token_id, tok, sizeof(g_state.token_id)-1);
        strncpy(g_state.slave_id1, s1, sizeof(g_state.slave_id1)-1);
        strncpy(g_state.slave_id2, s2, sizeof(g_state.slave_id2)-1);
        strncpy(g_state.slave_id3, s3, sizeof(g_state.slave_id3)-1);
        // If slave_id1 is empty, require setup via AP/web UI
        if (strlen(g_state.slave_id1) == 0) {
            g_state.require_setup = true;
            ESP_LOGW(TAG, "No slave ID found: setup required via AP/web UI");
        } else {
            g_state.require_setup = false;
        }
        state_unlock();
    }

    gpio_init_all();
    uart_init_lora();

    ESP_LOGI(TAG, "System init done");
}
