#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

constexpr std::size_t MAX_CSI_SIZE = 612;

struct CSISample
{
    int64_t timestamp; // Unix seconds at capture
    std::array<int8_t, MAX_CSI_SIZE> iqData;
    uint16_t buffLength;
    bool invalidFirstWord;
    uint8_t channel;
    int8_t rssi;
};
