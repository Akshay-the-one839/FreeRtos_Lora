#include "storage.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"

static const char *TAG = "STORAGE";

void storage_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
}

void storage_save_parameters(const char *device_id, const char *token_id,
                             const char *slave_id1, const char *slave_id2, 
                             const char *slave_id3)
{
    nvs_handle_t nvs;
    if (nvs_open("config", NVS_READWRITE, &nvs) != ESP_OK) return;

    if (device_id) nvs_set_str(nvs, "dev_id", device_id);
    if (token_id) nvs_set_str(nvs, "tok_id", token_id);
    if (slave_id1) nvs_set_str(nvs, "slv1", slave_id1);
    if (slave_id2) nvs_set_str(nvs, "slv2", slave_id2);
    if (slave_id3) nvs_set_str(nvs, "slv3", slave_id3);

    nvs_commit(nvs);
    nvs_close(nvs);
    ESP_LOGI(TAG, "Parameters saved");
}

bool storage_load_parameters(char *device_id, char *token_id,
                             char *slave_id1, char *slave_id2, 
                             char *slave_id3)
{
    nvs_handle_t nvs;
    if (nvs_open("config", NVS_READONLY, &nvs) != ESP_OK) return false;

    size_t len = 20;
    if (device_id) { device_id[0] = 0; nvs_get_str(nvs, "dev_id", device_id, &len); }
    len = 20;
    if (token_id) { token_id[0] = 0; nvs_get_str(nvs, "tok_id", token_id, &len); }
    len = 20;
    if (slave_id1) { slave_id1[0] = 0; nvs_get_str(nvs, "slv1", slave_id1, &len); }
    len = 20;
    if (slave_id2) { slave_id2[0] = 0; nvs_get_str(nvs, "slv2", slave_id2, &len); }
    len = 20;
    if (slave_id3) { slave_id3[0] = 0; nvs_get_str(nvs, "slv3", slave_id3, &len); }

    nvs_close(nvs);
    return true;
}

void storage_erase_parameters(void)
{
    nvs_handle_t nvs;
    if (nvs_open("config", NVS_READWRITE, &nvs) == ESP_OK) {
        nvs_erase_all(nvs);
        nvs_commit(nvs);
        nvs_close(nvs);
    }
    
    if (nvs_open("wifi", NVS_READWRITE, &nvs) == ESP_OK) {
        nvs_erase_all(nvs);
        nvs_commit(nvs);
        nvs_close(nvs);
    }
    ESP_LOGI(TAG, "All parameters erased");
}

void storage_save_wifi(const char *ssid, const char *pass)
{
    nvs_handle_t nvs;
    nvs_open("wifi", NVS_READWRITE, &nvs);

    nvs_set_str(nvs, "ssid", ssid);
    nvs_set_str(nvs, "pass", pass);
    nvs_commit(nvs);

    nvs_close(nvs);
}

bool storage_load_wifi(char *ssid, char *pass)
{
    nvs_handle_t nvs;
    if (nvs_open("wifi", NVS_READONLY, &nvs) != ESP_OK)
        return false;

    size_t len;

    len = 32;
    nvs_get_str(nvs, "ssid", ssid, &len);

    len = 64;
    nvs_get_str(nvs, "pass", pass, &len);

    nvs_close(nvs);
    return true;
}
