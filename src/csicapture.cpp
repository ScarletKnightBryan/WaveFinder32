#include "csicapture.hpp"

#include <cstring>
#include <ctime>
#include "esp_log.h"
#include "esp_wifi.h"
#include "sensormanager.hpp"

namespace {
void csiCallback(void* ctx, wifi_csi_info_t* data)
{
    if (!data || !data->buf || data->len > MAX_CSI_SIZE) {
        return;
    }

    const unsigned offset = data->first_word_invalid ? 4 : 0;
    if (data->len < offset + 2 || data->len % 2 != 0) {
        return;
    }

    // The driver owns the frame only for the duration of this callback.
    CSISample sample{};
    sample.timestamp = std::time(nullptr);
    sample.buffLength = data->len;
    sample.invalidFirstWord = data->first_word_invalid;
    sample.channel = data->rx_ctrl.channel;
    sample.rssi = data->rx_ctrl.rssi;
    std::memcpy(sample.iqData.data(), data->buf, data->len);
    static_cast<SensorManager*>(ctx)->enqueue(sample);
}
} // namespace

void initializeCSI(SensorManager& manager)
{
    wifi_csi_config_t csi_config = wifi_csi_config_t();

    csi_config.lltf_en = true;
    csi_config.htltf_en = true;
    csi_config.stbc_htltf2_en = true;
    csi_config.ltf_merge_en = true;
    csi_config.channel_filter_en = true;
    csi_config.manu_scale = false;
    csi_config.shift = 0;
    csi_config.dump_ack_en = false;

    ESP_ERROR_CHECK(esp_wifi_set_csi_config(&csi_config));
    ESP_ERROR_CHECK(esp_wifi_set_csi_rx_cb(csiCallback, &manager));
    ESP_ERROR_CHECK(esp_wifi_set_csi(true));

    ESP_LOGI("CSI", "CSI initialized successfully.");
}
