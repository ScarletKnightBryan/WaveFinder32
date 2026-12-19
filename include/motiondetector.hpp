#pragma once

#include "csisample.hpp"

struct MotionResult
{
    bool ready;
    float score;
    bool triggered;
};

class MotionDetector
{
public:
    MotionResult process(const CSISample& sample);

private:
    std::array<float, MAX_CSI_SIZE / 2> previous_{};
    std::size_t pairCount_ = 0;
    uint8_t channel_ = 0;
    unsigned consecutive_ = 0;
};
