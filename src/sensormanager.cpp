#include "sensormanager.hpp"

#include <ctime>
#include "esp_log.h"
#include "freertos/task.h"

SensorManager::SensorManager(unsigned queueSize)
    : queue_(xQueueCreate(queueSize, sizeof(CSISample)))
{
}

esp_err_t SensorManager::start()
{
    if (!queue_) return ESP_ERR_NO_MEM;
    if (receiver_) return ESP_ERR_INVALID_STATE;
    return xTaskCreate(receiverTaskTrampoline, "Receiver", 4096, this, 1, &receiver_)
        == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

bool SensorManager::enqueue(const CSISample& sample)
{
    if (queue_ && xQueueSend(queue_, &sample, 0) == pdPASS) {
        return true;
    }
    ++drops_;
    return false;
}

void SensorManager::receiverTaskTrampoline(void* context)
{
    static_cast<SensorManager*>(context)->runReceiver();
}

void SensorManager::runReceiver()
{
    CSISample sample{};
    while (true) {
        if (xQueueReceive(queue_, &sample, portMAX_DELAY) != pdPASS) {
            continue;
        }

        const auto result = detector_.process(sample);
        if (result.ready) {
            ESP_LOGI("CSI", "Score: %.2f, RSSI: %d, channel: %d, bytes: %d, drops: %u",
                     result.score, sample.rssi, sample.channel, sample.buffLength, drops_.load());
        }
        if (result.triggered) {
            const time_t captured = sample.timestamp;
            struct tm utc{};
            gmtime_r(&captured, &utc);
            char timestamp[32];
            strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &utc);
            ESP_LOGI("CSI", "[%s UTC] Potential motion detected!", timestamp);
        }
    }
}
