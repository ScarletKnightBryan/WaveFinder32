#include "motiondetector.hpp"

#include <cmath>

MotionResult MotionDetector::process(const CSISample& sample)
{
    constexpr float threshold = 5.0f;
    constexpr unsigned confirmationFrames = 3;
    const std::size_t offset = sample.invalidFirstWord ? 4 : 0;
    if (sample.buffLength < offset + 2 || sample.buffLength > MAX_CSI_SIZE ||
        sample.buffLength % 2 != 0) {
        return {};
    }

    const std::size_t count = (sample.buffLength - offset) / 2;
    const bool ready = channel_ == sample.channel && pairCount_ == count;
    float change = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const int imaginary = sample.iqData[offset + 2 * i];
        const int real = sample.iqData[offset + 2 * i + 1];
        const float magnitude = std::sqrt(real * real + imaginary * imaginary);
        if (ready) {
            change += std::abs(magnitude - previous_[i]);
        }
        previous_[i] = magnitude;
    }

    pairCount_ = count;
    channel_ = sample.channel;
    const float score = change / count;
    bool triggered = false;
    if (score <= threshold) {
        consecutive_ = 0;
    } else if (consecutive_ < confirmationFrames) {
        triggered = ++consecutive_ == confirmationFrames;
    }
    return {ready, score, triggered};
}
