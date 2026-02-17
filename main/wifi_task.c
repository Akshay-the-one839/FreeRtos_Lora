#include "wifi_task.h"
#include "state_manager.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include <string.h>
#include <ctype.h>
#include "esp_http_server.h"
#include "storage.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "lwip/ip_addr.h"

static const char *TAG = "WIFI_TASK";

/* DNS SERVER */
extern void start_dns_server(void);

/* AP DETAILS */
#define AP_SSID "SMART SOS"
#define AP_PASS "password"

#define MAXIMUM_RETRY 5

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

EventGroupHandle_t g_wifi_event_group;
static httpd_handle_t server = NULL;

/* ============================================================
 * EVENT HANDLER
 * ============================================================ */
static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT) {

        switch (event_id) {

        case WIFI_EVENT_STA_START:
            ESP_LOGI("WIFI", "WiFi started, connecting...");
            esp_wifi_connect();
            break;

        case WIFI_EVENT_STA_DISCONNECTED:
            ESP_LOGW("WIFI", "WiFi disconnected, retrying...");
            esp_wifi_connect();   // 🔥 THIS IS THE KEY
            break;

        default:
            break;
        }
    }

    else if (event_base == IP_EVENT &&
             event_id == IP_EVENT_STA_GOT_IP) {

        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI("WIFI", "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));

        // Mark internet ready
        state_try_lock(portMAX_DELAY);
        g_state.internet_ready = true;
        state_unlock();
    }
}


/* ============================================================
 * HTML PAGES
 * ============================================================ */

// Common CSS styles
static const char *common_css = 
    "<style>"
    "body{font-family:Arial,sans-serif;margin:0;padding:20px;background:#f5f5f5;}"
    "h2,h3{color:#333;margin-bottom:20px;}"
    "input[type='text']{width:100%;padding:12px;margin:8px 0;border:1px solid #ddd;border-radius:4px;box-sizing:border-box;font-size:16px;}"
    "button,input[type='submit']{width:100%;padding:15px;margin:10px 0;background:#2196F3;color:white;border:none;border-radius:4px;font-size:16px;cursor:pointer;}"
    "button:hover,input[type='submit']:hover{background:#1976D2;}"
    ".container{max-width:600px;margin:0 auto;background:white;padding:20px;border-radius:8px;box-sizing:border-box;}"
    ".label{font-weight:bold;margin-top:10px;display:block;color:#555;}"
    ".network-list{list-style:none;padding:0;margin:20px 0;}"
    ".network-item{padding:15px;margin:5px 0;background:white;border:1px solid #ddd;border-radius:4px;cursor:pointer;display:flex;justify-content:space-between;align-items:center;}"
    ".network-item:hover{background:#f0f0f0;}"
    ".network-name{font-weight:bold;color:#333;}"
    ".signal{color:#666;font-size:12px;}"
    ".info-box{background:#e3f2fd;padding:15px;border-left:4px solid #2196F3;margin:20px 0;border-radius:4px;}"
    ".info-title{color:#d32f2f;font-weight:bold;font-size:18px;margin-bottom:10px;}"
    ".info-text{color:#555;line-height:1.6;margin:5px 0;}"
    "a{text-decoration:none;}"
    "</style>";

// Main Menu (Image 3)
static const char *main_menu_html =
"<!DOCTYPE html><html><head><meta charset='UTF-8'>"
"<meta name='viewport' content='width=device-width,initial-scale=1'>"
"<title>SMART SOS</title>%s</head><body>"
"<div class='container'>"
"<h2>WiFiManager</h2>"
"<h3>SMART SOS</h3>"
"<a href='/device_config'><button>Device Config</button></a>"
"<a href='/config'><button>Configure WiFi</button></a>"
"<a href='/info'><button>Info</button></a>"
"<a href='/exit'><button>Exit</button></a>"
"</div></body></html>";


// WiFi Configuration Page (Image 2 - Network List + SSID/Password)
static const char *wifi_scan_html_start = 
    "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Sign in to SMART SOS</title>"
    "%s"
    "<script>"
    "function selectNetwork(ssid){"
    "document.getElementById('ssid').value=ssid;"
    "document.getElementById('password').focus();"
    "}"
    "</script>"
    "</head><body>"
    "<div class='container'>"
    "<h2>Available Networks</h2>"
    "<ul class='network-list'>";

static const char *wifi_scan_html_end = 
    "</ul>"
    "<form action='/save_wifi' method='post'>"
    "<span class='label'>SSID</span>"
    "<input type='text' id='ssid' name='ssid' required>"
    "<span class='label'>Password</span>"
    "<input type='text' id='password' name='password'>"
    "<label style='display:block;margin:15px 0;'>"
    "<input type='checkbox' onclick='var p=document.getElementById(\"password\");p.type=this.checked?\"text\":\"password\"'> Show Password"
    "</label>"
    "<input type='submit' value='Connect'>"
    "<a href='/'><button type='button'>Back</button></a>"
    "</form>"
    "</div>"
    "</body></html>";

// Device Configuration Page (Image 1)
static const char *device_config_html = 
    "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Sign in to SMART SOS</title>"
    "%s"
    "</head><body>"
    "<div class='container'>"
    "<h2>SMART SOS CONFIG</h2>"
    "<form action='/save_device' method='post'>"
    "<span class='label'>Device ID</span>"
    "<input type='text' name='device_id'>"
    "<span class='label'>Token ID</span>"
    "<input type='text' name='token_id'>"
    "<span class='label'>Slave ID 1</span>"
    "<input type='text' name='slave_id1'>"
    "<span class='label'>Slave ID 2</span>"
    "<input type='text' name='slave_id2'>"
    "<span class='label'>Slave ID 3</span>"
    "<input type='text' name='slave_id3'>"
    "<input type='submit' value='Save'>"
    "<a href='/'><button type='button'>Refresh</button></a>"
    "</form>"
    "<div class='info-box'>"
    "<div class='info-title'>New Qbitronics</div>"
    "<div class='info-text'>#1156-A,Behind Sungam<br>Sindamani Bus Stop,<br>Trichy Main Road,<br>Ramanathapuram (Po),<br>Coimbatore-641045</div>"
    "<div class='info-text'><b>Office:</b> +0422-3593306,<br>+91-9629659111</div>"
    "<div class='info-text'><b>E-mail:</b> inquire@qbitronics.com</div>"
    "<div class='info-text'><b>Web:</b>www.qbitronics.com</div>"
    "</div>"
    "</div>"
    "</body></html>";

// Info Page
static const char *info_html = 
    "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Sign in to SMART SOS</title>"
    "%s"
    "</head><body>"
    "<div class='container'>"
    "<h2>Device Information</h2>"
    "<div class='info-box'>"
    "<div class='info-text'><b>Device:</b> SMART SOS</div>"
    "<div class='info-text'><b>AP SSID:</b> SMART SOS</div>"
    "<div class='info-text'><b>IP Address:</b> 192.168.4.1</div>"
    "</div>"
    "<div class='info-box'>"
    "<div class='info-title'>New Qbitronics</div>"
    "<div class='info-text'>#1156-A,Behind Sungam<br>Sindamani Bus Stop,<br>Trichy Main Road,<br>Ramanathapuram (Po),<br>Coimbatore-641045</div>"
    "<div class='info-text'><b>Office:</b> +0422-3593306,<br>+91-9629659111</div>"
    "<div class='info-text'><b>E-mail:</b> inquire@qbitronics.com</div>"
    "<div class='info-text'><b>Web:</b>www.qbitronics.com</div>"
    "</div>"
    "<a href='/'><button>Back</button></a>"
    "</div>"
    "</body></html>";

/* ============================================================
 * URL DECODE
 * ============================================================ */
static void url_decode(char *dst, const char *src)
{
    char a, b;
    while (*src) {
        if ((*src == '%') &&
            ((a = src[1]) && (b = src[2])) &&
            isxdigit(a) && isxdigit(b)) {

            a = (a >= 'A') ? (a & 0xdf) - 'A' + 10 : a - '0';
            b = (b >= 'A') ? (b & 0xdf) - 'A' + 10 : b - '0';
            *dst++ = 16 * a + b;
            src += 3;
        } else if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = 0;
}

/* ============================================================
 * HTTP HANDLERS
 * ============================================================ */

// Root handler - Main Menu
static esp_err_t root_get(httpd_req_t *req)
{
    // Send HTML in chunks to avoid buffer overflow
    httpd_resp_set_type(req, "text/html");
    
    char *response = (char *)malloc(6144);
    if (response == NULL) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    
    snprintf(response, 6144, main_menu_html, common_css);
    httpd_resp_send(req, response, HTTPD_RESP_USE_STRLEN);
    free(response);
    
    return ESP_OK;
}

// Config handler - Shows network scan and SSID/password entry
static esp_err_t config_get(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    
    char *response = (char *)malloc(10240);
    if (response == NULL) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    
    int len = 0;
    
    // Start HTML
    len = snprintf(response, 10240, wifi_scan_html_start, common_css);
    
    // Scan for networks
    wifi_scan_config_t scan_config = {0};
    esp_wifi_scan_start(&scan_config, true);
    
    uint16_t ap_count = 0;
    esp_wifi_scan_get_ap_num(&ap_count);
    
    if (ap_count > 0) {
        wifi_ap_record_t *ap_list = (wifi_ap_record_t *)malloc(sizeof(wifi_ap_record_t) * ap_count);
        if (ap_list) {
            esp_wifi_scan_get_ap_records(&ap_count, ap_list);
            
            for (int i = 0; i < ap_count && i < 15; i++) {
                char network_item[256];
                const char *lock_icon = (ap_list[i].authmode != WIFI_AUTH_OPEN) ? "🔒" : "";
                int signal_strength = ap_list[i].rssi;
                const char *signal = (signal_strength > -60) ? "▂▄▆█" : 
                                   (signal_strength > -70) ? "▂▄▆" :
                                   (signal_strength > -80) ? "▂▄" : "▂";
                
                snprintf(network_item, sizeof(network_item),
                    "<li class='network-item' onclick='selectNetwork(\"%s\")'>"
                    "<span class='network-name'>%s</span>"
                    "<span>%s %s</span>"
                    "</li>",
                    (char *)ap_list[i].ssid, (char *)ap_list[i].ssid, lock_icon, signal);
                
                if (len + strlen(network_item) < 10240 - 1000) {
                    strncat(response + len, network_item, 10240 - len - 1);
                    len = strlen(response);
                }
            }
            free(ap_list);
        }
    }
    
    // End HTML
    if (len + strlen(wifi_scan_html_end) < 10240) {
        strncat(response + len, wifi_scan_html_end, 10240 - len - 1);
    }
    
    httpd_resp_send(req, response, HTTPD_RESP_USE_STRLEN);
    free(response);
    
    return ESP_OK;
}

// Device Config handler
static esp_err_t device_config_get(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    
    char *response = (char *)malloc(6144);
    if (response == NULL) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    
    snprintf(response, 6144, device_config_html, common_css);
    httpd_resp_send(req, response, HTTPD_RESP_USE_STRLEN);
    free(response);
    
    return ESP_OK;
}

// Info handler
static esp_err_t info_get(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    
    char *response = (char *)malloc(6144);
    if (response == NULL) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    
    snprintf(response, 6144, info_html, common_css);
    httpd_resp_send(req, response, HTTPD_RESP_USE_STRLEN);
    free(response);
    
    return ESP_OK;
}

// Exit handler
static esp_err_t exit_get(httpd_req_t *req)
{
    httpd_resp_send(req, "<html><body><h2>Exiting WiFi Manager...</h2><script>window.close();</script></body></html>", 
                    HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// Update handler
static esp_err_t update_get(httpd_req_t *req)
{
    httpd_resp_send(req, "<html><body><h2>Update feature coming soon...</h2><a href='/'>Back</a></body></html>", 
                    HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// Save WiFi credentials
static esp_err_t save_wifi_post(httpd_req_t *req)
{
    char buf[512];
    int len = httpd_req_recv(req, buf, sizeof(buf) - 1);
    if (len <= 0) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to receive data");
        return ESP_FAIL;
    }
    buf[len] = 0;

    char ssid[33] = {0}, pass[64] = {0};

    char *token = strtok(buf, "&");
    while (token) {
        char *eq = strchr(token, '=');
        if (eq) {
            *eq = 0;
            char val[64];
            url_decode(val, eq + 1);

            if (!strcmp(token, "ssid")) strcpy(ssid, val);
            else if (!strcmp(token, "password")) strcpy(pass, val);
        }
        token = strtok(NULL, "&");
    }

    // Save WiFi config
    wifi_config_t cfg = {0};
    strcpy((char *)cfg.sta.ssid, ssid);
    strcpy((char *)cfg.sta.password, pass);

    esp_wifi_set_storage(WIFI_STORAGE_FLASH);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &cfg);

    httpd_resp_send(req, "<html><body><h2>WiFi Saved!</h2><p>Device will restart and connect to the network...</p></body></html>", 
                    HTTPD_RESP_USE_STRLEN);
    
    vTaskDelay(pdMS_TO_TICKS(2000));
    esp_restart();
    return ESP_OK;
}

// Save device configuration
static esp_err_t save_device_post(httpd_req_t *req)
{
    char buf[512];
    int len = httpd_req_recv(req, buf, sizeof(buf) - 1);
    if (len <= 0) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Receive error");
        return ESP_FAIL;
    }
    buf[len] = 0;

    char dev[20]={0}, tok[20]={0}, s1[20]={0}, s2[20]={0}, s3[20]={0};

    char *token = strtok(buf, "&");
    while (token) {
        char *eq = strchr(token, '=');
        if (eq) {
            *eq = 0;
            char val[64];
            url_decode(val, eq + 1);

            if (!strcmp(token, "device_id")) strcpy(dev, val);
            else if (!strcmp(token, "token_id")) strcpy(tok, val);
            else if (!strcmp(token, "slave_id1")) strcpy(s1, val);
            else if (!strcmp(token, "slave_id2")) strcpy(s2, val);
            else if (!strcmp(token, "slave_id3")) strcpy(s3, val);
        }
        token = strtok(NULL, "&");
    }

    storage_save_parameters(dev, tok, s1, s2, s3);

    httpd_resp_send(req,
        "<html><body>"
        "<h2>Saved Successfully</h2>"
        "<a href='/'><button>Back to Menu</button></a>"
        "</body></html>",
        HTTPD_RESP_USE_STRLEN);

    return ESP_OK;
}

/* ============================================================
 * CAPTIVE PORTAL REDIRECT (KEY PART)
 * ============================================================ */
static esp_err_t captive_redirect(httpd_req_t *req)
{
    httpd_resp_set_status(req, "302 Temporary Redirect");
    httpd_resp_set_hdr(req, "Location", "/");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

// Wildcard handler for any unmatched URI
static esp_err_t wildcard_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "Redirecting unknown URI: %s", req->uri);
    return captive_redirect(req);
}

/* ============================================================
 * WEB SERVER
 * ============================================================ */
static void start_webserver(void)
{
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.max_uri_handlers = 16;
    cfg.stack_size = 8192;  // Increased from default 4096
    cfg.max_resp_headers = 16;
    cfg.lru_purge_enable = true;
    
    httpd_start(&server, &cfg);

    // Main pages
    httpd_uri_t root = {"/", HTTP_GET, root_get, NULL};
    httpd_uri_t config = {"/config", HTTP_GET, config_get, NULL};
    httpd_uri_t device_config = {"/device_config", HTTP_GET, device_config_get, NULL};
    httpd_uri_t info = {"/info", HTTP_GET, info_get, NULL};
    httpd_uri_t exit_page = {"/exit", HTTP_GET, exit_get, NULL};
    httpd_uri_t update = {"/update", HTTP_GET, update_get, NULL};
    
    // POST handlers
    httpd_uri_t save_wifi = {"/save_wifi", HTTP_POST, save_wifi_post, NULL};
    httpd_uri_t save_device = {"/save_device", HTTP_POST, save_device_post, NULL};

    // Captive portal URLs
    httpd_uri_t gen204 = {"/generate_204", HTTP_GET, captive_redirect, NULL};
    httpd_uri_t gen204_alt = {"/generate204", HTTP_GET, captive_redirect, NULL};
    httpd_uri_t hotspot = {"/hotspot-detect.html", HTTP_GET, captive_redirect, NULL};

    httpd_register_uri_handler(server, &root);
    httpd_register_uri_handler(server, &config);
    httpd_register_uri_handler(server, &device_config);
    httpd_register_uri_handler(server, &info);
    httpd_register_uri_handler(server, &exit_page);
    httpd_register_uri_handler(server, &update);
    httpd_register_uri_handler(server, &save_wifi);
    httpd_register_uri_handler(server, &save_device);
    httpd_register_uri_handler(server, &gen204);
    httpd_register_uri_handler(server, &gen204_alt);
    httpd_register_uri_handler(server, &hotspot);
    
    // Register wildcard handler last to catch all unmatched URIs
    httpd_uri_t wildcard = {"/*", HTTP_GET, wildcard_handler, NULL};
    httpd_register_uri_handler(server, &wildcard);

    ESP_LOGI(TAG, "Captive portal ready at 192.168.4.1");
}

/* ============================================================
 * WIFI INIT
 * ============================================================ */
void wifi_init_sta(void)
{
    g_wifi_event_group = xEventGroupCreate();

    esp_netif_init();
    esp_event_loop_create_default();

    esp_netif_create_default_wifi_sta();
    esp_netif_t *ap_netif = esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL);

    wifi_config_t saved = {0};
    esp_wifi_get_config(WIFI_IF_STA, &saved);
    bool need_setup = false;
    if (state_try_lock(pdMS_TO_TICKS(1000))) {
        need_setup = g_state.require_setup;
        state_unlock();
    }

    if (strlen((char *)saved.sta.ssid) && !need_setup) {
        ESP_LOGI(TAG, "Found saved WiFi credentials, connecting to: %s", saved.sta.ssid);
        esp_wifi_set_mode(WIFI_MODE_STA);
        esp_wifi_start();
        return;
    }

    if (need_setup && strlen((char *)saved.sta.ssid)) {
        ESP_LOGI(TAG, "Saved WiFi present but device needs setup — starting AP+STA for web setup: %s", AP_SSID);
    } else {
        ESP_LOGI(TAG, "No saved credentials or setup required, starting AP mode: %s", AP_SSID);
    }

    esp_wifi_set_mode(WIFI_MODE_APSTA);

    wifi_config_t ap = {0};
    strcpy((char *)ap.ap.ssid, AP_SSID);
    strcpy((char *)ap.ap.password, AP_PASS);
    ap.ap.max_connection = 4;
    ap.ap.authmode = WIFI_AUTH_WPA_WPA2_PSK;

    esp_wifi_set_config(WIFI_IF_AP, &ap);
    esp_wifi_start();

    // Set AP IP to 192.168.4.1
    esp_netif_ip_info_t ip;
    IP4_ADDR(&ip.ip, 192, 168, 4, 1);
    IP4_ADDR(&ip.gw, 192, 168, 4, 1);
    IP4_ADDR(&ip.netmask, 255, 255, 255, 0);
    esp_netif_dhcps_stop(ap_netif);
    esp_netif_set_ip_info(ap_netif, &ip);
    esp_netif_dhcps_start(ap_netif);

    start_dns_server();
    start_webserver();
}

/* ============================================================
 * TASK
 * ============================================================ */
void wifi_task(void *pvParameters)
{
    wifi_init_sta();

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}