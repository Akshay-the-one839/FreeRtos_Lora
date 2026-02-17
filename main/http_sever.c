#include "esp_http_server.h"
#include "esp_log.h"
#include "storage.h"
#include "state_manager.h"

static const char *TAG = "HTTP";

/* ---------- ROOT PAGE ---------- */
static esp_err_t root_get(httpd_req_t *req)
{
    const char *page =
        "<html><body>"
        "<h2>SMART SOS WiFi Setup</h2>"
        "<form action='/save' method='post'>"
        "SSID:<br><input name='ssid'><br>"
        "Password:<br><input name='pass' type='password'><br><br>"
        "<input type='submit' value='Save'>"
        "</form></body></html>";

    httpd_resp_send(req, page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

/* ---------- SAVE HANDLER ---------- */
static esp_err_t save_post(httpd_req_t *req)
{
    char buf[200];
    int len = httpd_req_recv(req, buf, sizeof(buf) - 1);
    buf[len] = 0;

    char ssid[32] = {0};
    char pass[64] = {0};

    sscanf(buf, "ssid=%31[^&]&pass=%63s", ssid, pass);

    ESP_LOGI(TAG, "Saved SSID=%s PASS=%s", ssid, pass);

    storage_save_wifi(ssid, pass);

    state_lock();
    g_state.server_update_pending = true;
    state_unlock();

    httpd_resp_sendstr(req,
        "<html><body>"
        "<h3>Saved successfully!</h3>"
        "<p>Device will restart and connect.</p>"
        "</body></html>");

    return ESP_OK;
}

/* ---------- REDIRECT ---------- */
static esp_err_t redirect_handler(httpd_req_t *req)
{
    httpd_resp_set_status(req, "302 Temporary Redirect");
    httpd_resp_set_hdr(req, "Location", "/");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

httpd_handle_t start_http_server(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    httpd_start(&server, &config);

    httpd_register_uri_handler(server, &(httpd_uri_t){
        .uri = "/",
        .method = HTTP_GET,
        .handler = root_get
    });

    httpd_register_uri_handler(server, &(httpd_uri_t){
        .uri = "/save",
        .method = HTTP_POST,
        .handler = save_post
    });

    httpd_register_uri_handler(server, &(httpd_uri_t){
        .uri = "/*",
        .method = HTTP_GET,
        .handler = redirect_handler
    });

    ESP_LOGI(TAG, "HTTP server running @ 192.168.4.1");
    return server;
}
