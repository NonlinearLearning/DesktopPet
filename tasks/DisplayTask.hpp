/**
 * @file DisplayTask.hpp
 * @brief OLED 显示任务声明。
 */
#pragma once

extern "C" {
#include "FreeRTOS.h"
#include "task.h"
#include "../drivers/OLED_Data.h"
}

#include "../app/PetSystem.hpp"
#include "../drivers/OledDriver.hpp"

namespace Tasks
{
    inline const std::uint8_t *ResolveFaceBitmap(PetExpression expression)
    {
        switch (expression) {
        case PetExpression::Sleep:
            return Face_sleep;
        case PetExpression::Alert:
            return Face_stare;
        case PetExpression::Happy:
            return Face_happy;
        case PetExpression::Mania:
            return Face_mania;
        case PetExpression::VeryHappy:
            return Face_very_happy;
        case PetExpression::Eyes:
            return Face_eyes;
        case PetExpression::Hello:
            return Face_hello;
        default:
            return Face_happy;
        }
    }

    class DisplayTask
    {
    public:
        DisplayTask(Drivers::OledDriver *oled, PetSystem *petSystem);

        static void Run(void *parameter);

    private:
        Drivers::OledDriver *Oled;
        PetSystem *System;
    };

    inline DisplayTask::DisplayTask(Drivers::OledDriver *oled, PetSystem *petSystem)
        : Oled(oled),
          System(petSystem)
    {
    }

    inline void DisplayTask::Run(void *parameter)
    {
        DisplayTask *task = static_cast<DisplayTask *>(parameter);

        if (task == nullptr || task->Oled == nullptr || task->System == nullptr) {
            vTaskDelete(nullptr);
        }
        task->Oled->Initialize();

        while (1) {
            const PetSnapshot snapshot = task->System->Read();
            const std::uint8_t *faceBitmap = ResolveFaceBitmap(snapshot.Expression);

            task->Oled->Clear();
            task->Oled->DrawBitmap(0U, 0U, Drivers::OledDriver::Width, Drivers::OledDriver::Height, faceBitmap);

            if (snapshot.BatteryOverlayEnabled) {
                task->Oled->DrawText(0U, 0U, "P:");
                if (snapshot.Charging) {
                    task->Oled->DrawText(12U, 0U, "CHG");
                } else {
                    task->Oled->DrawUnsigned(12U, 0U, snapshot.BatteryLevel, 3U);
                }
            }

            task->Oled->Update();
            vTaskDelay(pdMS_TO_TICKS(100U));
        }
    }
}
