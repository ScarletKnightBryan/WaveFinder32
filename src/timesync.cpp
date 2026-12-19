#include "timesync.hpp"

#include <ctime>
#include "esp_netif_sntp.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

void initializeSNTP()
{
    esp_sntp_config_t config =
        ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");

    ESP_ERROR_CHECK(esp_netif_sntp_init(&config));
}

void verifyTimeSync()
{
    ESP_LOGI("SNTP", "Waiting for time synchronization...");

    esp_err_t result = esp_netif_sntp_sync_wait(
        pdMS_TO_TICKS(10000)
    );

    if (result == ESP_OK) {
        time_t now;
        time(&now);

        struct tm utcTime;
        gmtime_r(&now, &utcTime);

        char timestamp[32];
        strftime(timestamp, sizeof(timestamp),
                 "%Y-%m-%d %H:%M:%S", &utcTime);

        ESP_LOGI("SNTP", "Time synchronized: %s UTC", timestamp);
    } else {
        ESP_LOGW("SNTP", "Time synchronization unsuccessful: %s",
                 esp_err_to_name(result));
    }
}
