/**
 * @file StatusTask.hpp
 * @brief 电量与灯效任务声明。
 */
#pragma once

extern "C" {
#include "FreeRTOS.h"
#include "task.h"
}

#include "../app/PetSystem.hpp"
#include "../drivers/AdcDriver.hpp"
#include "../drivers/LedDriver.hpp"

namespace Tasks
{
    class StatusTask
    {
    public:
        StatusTask(Drivers::AdcDriver *adc, Drivers::LedDriver *led, PetSystem *petSystem);

        static void Run(void *parameter);

    private:
        Drivers::AdcDriver *Adc;
        Drivers::LedDriver *Led;
        PetSystem *System;

        static std::uint16_t ConvertBatteryLevel(std::uint16_t raw);
    };

    inline StatusTask::StatusTask(Drivers::AdcDriver *adc, Drivers::LedDriver *led, PetSystem *petSystem)
        : Adc(adc),
          Led(led),
          System(petSystem)
    {
    }

    inline std::uint16_t StatusTask::ConvertBatteryLevel(std::uint16_t raw)
    {
        const float scaled = (3.3F * 4.0F * static_cast<float>(raw) / 4096.0F) * 100.0F - 300.0F;
        if (scaled <= 0.0F) {
            return 0U;
        }

        return static_cast<std::uint16_t>(scaled);
    }

    inline void StatusTask::Run(void *parameter)
    {
        StatusTask *task          = static_cast<StatusTask *>(parameter);
        TickType_t wakeTime       = xTaskGetTickCount();
        std::uint32_t accumulator = 0U;
        std::uint8_t samples      = 0U;

        if (task == nullptr || task->Adc == nullptr || task->Led == nullptr || task->System == nullptr) {
            vTaskDelete(nullptr);
        }

        while (1) {
            const std::uint16_t raw = task->Adc->ReadRaw();
            const std::uint16_t level = ConvertBatteryLevel(raw);
            accumulator += level;
            ++samples;

            if (samples >= 100U) {
                const std::uint16_t average = static_cast<std::uint16_t>(accumulator / samples);
                const bool charging         = average >= 110U;
                task->System->SetBatteryLevel(raw, average, charging);
                accumulator = 0U;
                samples     = 0U;
            }

            const PetSnapshot snapshot = task->System->Read();
            task->Led->Update(snapshot.AllLedEnabled, snapshot.BreathingLedEnabled);

            vTaskDelayUntil(&wakeTime, pdMS_TO_TICKS(20U));
        }
    }
}
