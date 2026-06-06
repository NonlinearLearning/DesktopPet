/**
 * @file ActionTask.hpp
 * @brief 动作任务声明。
 */
#pragma once

extern "C"
{
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
}

#include "../app/PetSystem.hpp"
#include "ControlMessage.hpp"

namespace Tasks
{
    class ActionTask
    {
    public:
        ActionTask(PetSystem *petSystem, QueueHandle_t commandQueue);

        static void Run(void *parameter);

    private:
        PetSystem *System;
        QueueHandle_t CommandQueue;
    };

    inline ActionTask::ActionTask(PetSystem *petSystem, QueueHandle_t commandQueue)
        : System(petSystem),
          CommandQueue(commandQueue)
    {
    }

    inline void ActionTask::Run(void *parameter)
    {
        ActionTask *task = static_cast<ActionTask *>(parameter);
        TickType_t wakeTime = xTaskGetTickCount();
        ControlMessage message = {};

        if (task == nullptr || task->System == nullptr)
        {
            vTaskDelete(nullptr);
        }

        while (1)
        {
            while (xQueueReceive(task->CommandQueue, &message, 0U) == pdPASS)
            {
                task->System->Dispatch(message);
            }

            task->System->Tick(20U);

            vTaskDelayUntil(&wakeTime, pdMS_TO_TICKS(20U));
        }
    }
}
