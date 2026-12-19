#include "wifi.hpp"

#include <cassert>
#include <cstring>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"
#include "login.hpp"

namespace {
static EventGroupHandle_t wifiEventGroup = nullptr;
static constexpr EventBits_t WIFI_CONNECTED_BIT = BIT0;

void wifiEventHandler(void*, esp_event_base_t event_base,
                      int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_CONNECTED) {

        ESP_LOGI("WIFI", "WiFi connected successfully.");

    } else if (event_base == WIFI_EVENT &&
               event_id == WIFI_EVENT_STA_DISCONNECTED) {

        if (wifiEventGroup != nullptr) {
            xEventGroupClearBits(wifiEventGroup, WIFI_CONNECTED_BIT);
        }

        esp_err_t result = esp_wifi_connect();
        ESP_LOGI("WIFI", "WiFi disconnected.");

        if (result == ESP_OK) {
            ESP_LOGI("WIFI", "Connection attempt started.");
        } else {
            ESP_LOGE("WIFI", "Connection attempt failed: %s",
                     esp_err_to_name(result));
        }

    } else if (event_base == IP_EVENT &&
               event_id == IP_EVENT_STA_GOT_IP) {

        ESP_LOGI("WIFI", "ESP32 obtained an IP address!");

        auto* event = static_cast<ip_event_got_ip_t*>(event_data);

        ESP_LOGI("WIFI", "IP Address: " IPSTR,
                 IP2STR(&event->ip_info.ip));

        if (wifiEventGroup != nullptr) {
            xEventGroupSetBits(wifiEventGroup, WIFI_CONNECTED_BIT);
        }
    }
}
} // namespace

void initializeWifi()
{
    ESP_LOGI("WIFI", "Starting WiFi process...");

    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifiEventGroup = xEventGroupCreate();
    assert(wifiEventGroup != nullptr);

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID,
        wifiEventHandler, nullptr));

    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP,
        wifiEventHandler, nullptr));

    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    esp_netif_t* netif = esp_netif_create_default_wifi_sta();

    assert(netif != nullptr);

    ESP_ERROR_CHECK(esp_wifi_init(&config));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    wifi_config_t wifi_config = {};

    std::strcpy(reinterpret_cast<char*>(wifi_config.sta.ssid),
                WIFI_SSID);

    std::strcpy(reinterpret_cast<char*>(wifi_config.sta.password),
                WIFI_PASSWORD);

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

bool connectAndWaitForIp()
{
    ESP_ERROR_CHECK(esp_wifi_connect());

    ESP_LOGI("WIFI", "Waiting for IP address...");

    EventBits_t bits = xEventGroupWaitBits(
        wifiEventGroup,
        WIFI_CONNECTED_BIT,
        pdFALSE,
        pdTRUE,
        pdMS_TO_TICKS(30000)
    );
    return (bits & WIFI_CONNECTED_BIT) != 0;
}
