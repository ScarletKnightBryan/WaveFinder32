#pragma once

#include <atomic>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "motiondetector.hpp"

class SensorManager
{
public:
    explicit SensorManager(unsigned queueSize);
    SensorManager(const SensorManager&) = delete;
    SensorManager& operator=(const SensorManager&) = delete;

    esp_err_t start();
    bool enqueue(const CSISample& sample);

private:
    static void receiverTaskTrampoline(void* context);
    void runReceiver();

    QueueHandle_t queue_;
    TaskHandle_t receiver_ = nullptr;
    std::atomic<unsigned> drops_{0};
    MotionDetector detector_;
};
