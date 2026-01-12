#include "wlan.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include <cstring>


static const char* TAG = "WLAN";

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {

        case WIFI_EVENT_STA_START:
            ESP_LOGW(TAG, "EVENT: WIFI_EVENT_STA_START");
            break;

        case WIFI_EVENT_STA_CONNECTED:
            ESP_LOGW(TAG, "EVENT: WIFI_EVENT_STA_CONNECTED");
            break;

        case WIFI_EVENT_STA_DISCONNECTED: {
            wifi_event_sta_disconnected_t* d =
                (wifi_event_sta_disconnected_t*)event_data;

            ESP_LOGE(TAG, "EVENT: WIFI_EVENT_STA_DISCONNECTED");
            ESP_LOGE(TAG, "Reason: %d", d->reason);
            ESP_LOGW(TAG, "Reconnecting...");
            esp_wifi_connect();
            break;
        }

        default:
            ESP_LOGI(TAG, "EVENT: WIFI_EVENT_%ld", event_id);
            break;
        }
    }

    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*)event_data;
        ESP_LOGW(TAG, "EVENT: IP_EVENT_STA_GOT_IP");
        ESP_LOGW(TAG, "IP: " IPSTR, IP2STR(&event->ip_info.ip));
    }
}

void wifi_init()
{
    ESP_LOGI(TAG, "Initializing NVS...");
    nvs_flash_init();

    ESP_LOGI(TAG, "Initializing netif...");
    esp_netif_init();

    ESP_LOGI(TAG, "Creating event loop...");
    esp_event_loop_create_default();

    ESP_LOGI(TAG, "Registering WiFi event handlers...");
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL);

    ESP_LOGI(TAG, "Creating default STA...");
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_LOGI(TAG, "Initializing WiFi driver...");
    esp_wifi_init(&cfg);

    ESP_LOGI(TAG, "WiFi init complete");
}

void wifi_connect()
{
    ESP_LOGI(TAG, "Configuring WiFi...");

    wifi_config_t wifi_config = {};
    strcpy((char*)wifi_config.sta.ssid, "DEIN_SSID");
    strcpy((char*)wifi_config.sta.password, "DEIN_PASS");

    ESP_LOGI(TAG, "Setting WiFi mode STA...");
    esp_wifi_set_mode(WIFI_MODE_STA);

    ESP_LOGI(TAG, "Applying WiFi config...");
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);

    ESP_LOGI(TAG, "Starting WiFi...");
    esp_wifi_start();

    ESP_LOGI(TAG, "Connecting...");
    esp_wifi_connect();
}
