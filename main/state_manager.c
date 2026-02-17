#include "state_manager.h"
#include <string.h>
#include "esp_log.h"

static const char *TAG = "STATE_MGR";

system_state_t g_state;
SemaphoreHandle_t g_state_mutex = NULL;
SemaphoreHandle_t g_cmd_mutex = NULL;

void state_manager_init(void) {
    memset(&g_state, 0, sizeof(system_state_t));
    
    g_state_mutex = xSemaphoreCreateMutex();
    if (g_state_mutex == NULL) {
        ESP_LOGE(TAG, "Failed to create state mutex");
        abort();
    }
    
    g_cmd_mutex = xSemaphoreCreateMutex();
    if (g_cmd_mutex == NULL) {
        ESP_LOGE(TAG, "Failed to create cmd mutex");
        abort();
    }
    
    g_state.val = 0;
    g_state.server_update_pending = false;
    g_state.wifi_connected = false;
    g_state.internet_ready = false;
    g_state.require_setup = false;
    
    strcpy(g_state.vack1, "0");
    strcpy(g_state.vack2, "0");
    strcpy(g_state.vack3, "0");
    strcpy(g_state.vack4, "0");
    strcpy(g_state.vack5, "0");
    strcpy(g_state.vack6, "0");
    strcpy(g_state.vack7, "0");
    strcpy(g_state.vack8, "0");
    
    ESP_LOGI(TAG, "State manager initialized");
}

void state_lock(void) {
    xSemaphoreTake(g_state_mutex, portMAX_DELAY);
}

void state_unlock(void) {
    xSemaphoreGive(g_state_mutex);
}

bool state_try_lock(TickType_t timeout) {
    return xSemaphoreTake(g_state_mutex, timeout) == pdTRUE;
}
