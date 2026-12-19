#include "csicapture.hpp"
#include "sensormanager.hpp"
#include "timesync.hpp"
#include "wifi.hpp"
#include "esp_log.h"

extern "C" void app_main(void)
{
    initializeWifi();

    // The callback and receiver outlive app_main.
    static SensorManager sensors(5);
    ESP_ERROR_CHECK(sensors.start());
    initializeCSI(sensors);
    initializeSNTP();

    if (connectAndWaitForIp()) {
        verifyTimeSync();
    } else {
        ESP_LOGW("WIFI", "Timed out waiting for IP. Time sync unverified.");
    }
}
