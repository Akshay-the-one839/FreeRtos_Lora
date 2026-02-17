#include "server_task.h"
#include "state_manager.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "SERVER_TASK";
static const char *HOST = "http://qbitronics.com";

SemaphoreHandle_t g_http_mutex = NULL;

static char http_response_buffer[2048];
static int http_response_len = 0;

static esp_err_t http_event_handler(esp_http_client_event_t *evt) {
    switch(evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (http_response_len + evt->data_len < sizeof(http_response_buffer)) {
                memcpy(http_response_buffer + http_response_len, evt->data, evt->data_len);
                http_response_len += evt->data_len;
                http_response_buffer[http_response_len] = '\0';
            }
            break;
        default:
            break;
    }
    return ESP_OK;
}

int compare_id(const char *slave_id) {
    int result = -1;
    char url[512];
    
    if (strlen(slave_id) == 0) {
        return -1;
    }
    
    if (!state_try_lock(pdMS_TO_TICKS(5000))) {
        ESP_LOGW(TAG, "State mutex timeout in compare_id");
        return -1;
    }
    
    g_state.val++;
    const char *volcom = "";
    
    switch(g_state.val) {
        case 1: volcom = "comparev1.php?"; break;
        case 2: volcom = "comparev2.php?"; break;
        case 3: volcom = "comparev3.php?"; break;
        case 4: volcom = "comparev4.php?"; break;
        case 5: volcom = "comparev5.php?"; break;
        case 6: volcom = "comparev6.php?"; break;
        case 7: volcom = "comparev7.php?"; break;
        case 8: 
            volcom = "comparev8.php?"; 
            g_state.val = 0;
            break;
        default:
            g_state.val = 0;
            volcom = "comparev1.php?";
            break;
    }
    
    snprintf(url, sizeof(url), "%s/Lorawan24/motorlora/%sdeviceid=%s&tokenid=%s&sid=%s",
             HOST, volcom, g_state.device_id, g_state.token_id, slave_id);
    
    state_unlock();
    
    if (xSemaphoreTake(g_http_mutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
        ESP_LOGW(TAG, "HTTP mutex timeout");
        return -1;
    }
    
    // Reset response buffer before use to prevent appending to previous data
    http_response_len = 0;
    http_response_buffer[0] = '\0';

    esp_http_client_config_t config = {
        .url = url,
        .event_handler = http_event_handler,
        .timeout_ms = 5000,
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);
    
    if (err == ESP_OK) {
        result = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTP GET Status = %d", result);
    } else {
        ESP_LOGE(TAG, "HTTP GET failed: %s", esp_err_to_name(err));
    }
    
    esp_http_client_cleanup(client);
    xSemaphoreGive(g_http_mutex);
    
    return result;
}

void update_server(void) {
    char url[1024];
    char local_sid[8];
    char local_device_id[MAX_ID_LEN];
    char local_token_id[MAX_ID_LEN];
    char local_slave_id1[MAX_ID_LEN];
    char local_slave_id2[MAX_ID_LEN];
    char local_vack[8][8];
    
    if (!state_try_lock(pdMS_TO_TICKS(5000))) {
        return;
    }
    
    strncpy(local_sid, g_state.SID, sizeof(local_sid));
    strncpy(local_device_id, g_state.device_id, sizeof(local_device_id));
    strncpy(local_token_id, g_state.token_id, sizeof(local_token_id));
    strncpy(local_slave_id1, g_state.slave_id1, sizeof(local_slave_id1));
    strncpy(local_slave_id2, g_state.slave_id2, sizeof(local_slave_id2));
    
    strncpy(local_vack[0], g_state.vack1, sizeof(local_vack[0]));
    strncpy(local_vack[1], g_state.vack2, sizeof(local_vack[1]));
    strncpy(local_vack[2], g_state.vack3, sizeof(local_vack[2]));
    strncpy(local_vack[3], g_state.vack4, sizeof(local_vack[3]));
    strncpy(local_vack[4], g_state.vack5, sizeof(local_vack[4]));
    strncpy(local_vack[5], g_state.vack6, sizeof(local_vack[5]));
    strncpy(local_vack[6], g_state.vack7, sizeof(local_vack[6]));
    strncpy(local_vack[7], g_state.vack8, sizeof(local_vack[7]));
    
    state_unlock();
    
    const char *target_slave = NULL;
    if (strcmp(local_sid, "A") == 0) {
        target_slave = local_slave_id1;
    } else if (strcmp(local_sid, "B") == 0) {
        target_slave = local_slave_id2;
    } else {
        return;
    }
    
    snprintf(url, sizeof(url), 
             "%s/Lorawan24/motorlora/v_update.php?deviceid=%s&tokenid=%s&sid=%s&allvalve=1&ack1=%s&ack2=%s&ack3=%s&ack4=%s&ack5=%s&ack6=%s&ack7=%s&ack8=%s",
             HOST, local_device_id, local_token_id, target_slave,
             local_vack[0], local_vack[1], local_vack[2], local_vack[3],
             local_vack[4], local_vack[5], local_vack[6], local_vack[7]);
    
    if (xSemaphoreTake(g_http_mutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
        return;
    }
    
    esp_http_client_config_t config = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 5000,
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);
    
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "Server update response: %d", status);
    } else {
        ESP_LOGE(TAG, "Server update failed: %s", esp_err_to_name(err));
    }
    
    esp_http_client_cleanup(client);
    xSemaphoreGive(g_http_mutex);
}

void read_server(const char *slave_id) {
    char url[512];
    char local_device_id[MAX_ID_LEN];
    char local_token_id[MAX_ID_LEN];
    char local_slave_id1[MAX_ID_LEN];
    char local_slave_id2[MAX_ID_LEN];
    char local_slave_id3[MAX_ID_LEN];
    
    if (strlen(slave_id) == 0) {
        return;
    }
    
    if (!state_try_lock(pdMS_TO_TICKS(5000))) {
        return;
    }
    
    if (!g_state.internet_ready) {
        state_unlock();
        return;
    }
    
    strncpy(local_device_id, g_state.device_id, sizeof(local_device_id));
    strncpy(local_token_id, g_state.token_id, sizeof(local_token_id));
    strncpy(local_slave_id1, g_state.slave_id1, sizeof(local_slave_id1));
    strncpy(local_slave_id2, g_state.slave_id2, sizeof(local_slave_id2));
    strncpy(local_slave_id3, g_state.slave_id3, sizeof(local_slave_id3));
    ESP_LOGI("SERVER", "Using device_id = [%s]", local_device_id);
ESP_LOGI("SERVER", "Using token_id  = [%s]", local_token_id);
ESP_LOGI("SERVER", "Using slave_id  = [%s]", slave_id);

    state_unlock();
    
    snprintf(url, sizeof(url), 
             "%s/Lorawan24/motorlora/readvalve8.php?deviceid=%s&tokenid=%s&sid=%s",
             HOST, local_device_id, local_token_id, slave_id);
    
    if (xSemaphoreTake(g_http_mutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
        return;
    }
    
    http_response_len = 0;
    memset(http_response_buffer, 0, sizeof(http_response_buffer));
    
    esp_http_client_config_t config = {
        .url = url,
        .event_handler = http_event_handler,
        .timeout_ms = 5000,
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);
    
    if (err != ESP_OK) {
        esp_http_client_cleanup(client);
        xSemaphoreGive(g_http_mutex);
        ESP_LOGE(TAG, "HTTP GET failed");
        return;
    }
    
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    xSemaphoreGive(g_http_mutex);
    
    if (status != 200) {
        ESP_LOGE(TAG, "HTTP status: %d", status);
        return;
    }
    
    ESP_LOGI(TAG, "Server response: %s", http_response_buffer);
    
    char *start = strstr(http_response_buffer, "#*");
    char *end = strrchr(http_response_buffer, '*');
    
    if (start == NULL || end == NULL || end <= start) {
        ESP_LOGW(TAG, "No valid command frame");
        return;
    }
    
    start += 2;
    int cmd_len = end - start;
    if (cmd_len <= 0 || cmd_len >= 400) {
        ESP_LOGW(TAG, "Invalid command length");
        return;
    }
    
    char server_cmd[400];
    memcpy(server_cmd, start, cmd_len);
    server_cmd[cmd_len] = '\0';
    
    ESP_LOGI(TAG, "Extracted command: %s", server_cmd);
    
    char lora_cmd[512];
    strcpy(lora_cmd, "$M*");
    
    if (strcmp(slave_id, local_slave_id1) == 0) {
        strcat(lora_cmd, "A*");
    } else if (strcmp(slave_id, local_slave_id2) == 0) {
        strcat(lora_cmd, "B*");
    } else if (strcmp(slave_id, local_slave_id3) == 0) {
        strcat(lora_cmd, "C*");
    } else {
        return;
    }
    
    strcat(lora_cmd, server_cmd);
    strcat(lora_cmd, "#");
    
    if (xSemaphoreTake(g_cmd_mutex, pdMS_TO_TICKS(5000)) == pdTRUE) {
        strncpy(g_state.pending_cmd, lora_cmd, sizeof(g_state.pending_cmd) - 1);
        g_state.pending_cmd[sizeof(g_state.pending_cmd) - 1] = '\0';
        xSemaphoreGive(g_cmd_mutex);
        
        ESP_LOGI(TAG, "LoRa command queued: %s", lora_cmd);
    }
}

void server_task(void *pvParameters) {
    char local_slave1[MAX_ID_LEN];
    char local_slave2[MAX_ID_LEN];
    
    ESP_LOGI(TAG, "Server task started");
    
    g_http_mutex = xSemaphoreCreateMutex();
    if (g_http_mutex == NULL) {
        ESP_LOGE(TAG, "Failed to create HTTP mutex");
        vTaskDelete(NULL);
        return;
    }
    
    vTaskDelay(pdMS_TO_TICKS(5000));
    
    while (1) {
        bool internet_ok = false;
        bool update_pending = false;
        
        if (state_try_lock(pdMS_TO_TICKS(1000))) {
            internet_ok = g_state.internet_ready;
            update_pending = g_state.server_update_pending;
            
            if (update_pending) {
                g_state.server_update_pending = false;
            }
            
            strncpy(local_slave1, g_state.slave_id1, sizeof(local_slave1));
            strncpy(local_slave2, g_state.slave_id2, sizeof(local_slave2));
            
            state_unlock();
        }
        
       bool ids_ready = false;

if (state_try_lock(pdMS_TO_TICKS(1000))) {
    ids_ready =
        strlen(g_state.device_id) > 0 &&
        strlen(g_state.token_id)  > 0 &&
        strlen(g_state.slave_id1) > 0;
    state_unlock();
}

if (!internet_ok || !ids_ready) {
    ESP_LOGW(TAG, "Waiting for internet / IDs...");
    vTaskDelay(pdMS_TO_TICKS(5000));
    continue;
}

        if (update_pending) {
            update_server();
        }
        
        if (strlen(local_slave1) > 0) {
            ESP_LOGI(TAG, "Polling slave 1: %s", local_slave1);
            read_server(local_slave1);
            vTaskDelay(pdMS_TO_TICKS(1500));

        }
        
        if (strlen(local_slave2) > 0) {
            ESP_LOGI(TAG, "Polling slave 2: %s", local_slave2);
            read_server(local_slave2);
            vTaskDelay(pdMS_TO_TICKS(1500));

        }
        
       vTaskDelay(pdMS_TO_TICKS(3000));

    }
}
