/**
 * @file VoiceTask.hpp
 * @brief 语音命令任务声明。
 */
#pragma once

extern "C"
{
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
}

#include "../drivers/UartDriver.hpp"
#include "../app/PetSystem.hpp"
#include "ControlMessage.hpp"
#include "ControlProtocol.hpp"

namespace Tasks
{
    class VoiceTask
    {
    public:
        VoiceTask(Drivers::UartDriver *uart, QueueHandle_t commandQueue, PetSystem *petSystem);

        static void Run(void *parameter);

    private:
        Drivers::UartDriver *Uart;
        QueueHandle_t CommandQueue;
        PetSystem *System;
    };

    inline VoiceTask::VoiceTask(Drivers::UartDriver *uart, QueueHandle_t commandQueue, PetSystem *petSystem)
        : Uart(uart),
          CommandQueue(commandQueue),
          System(petSystem)
    {
    }

    inline void VoiceTask::Run(void *parameter)
    {
        VoiceTask *task = static_cast<VoiceTask *>(parameter);
        std::uint8_t data = 0U;
        ControlMessage message = {};

        if (task == nullptr || task->Uart == nullptr || task->System == nullptr)
        {
            vTaskDelete(nullptr);
        }

        while (1)
        {
            while (task->Uart->ReadByte(&data))
            {
                bool matched = false;
                matched = ControlProtocol::TryParseVoiceByte(data, message);

                task->System->SetLastVoiceByte(data, matched);
                if (matched)
                {
                    xQueueSend(task->CommandQueue, &message, 0U);
                }
            }

            const Drivers::UartDriver::DebugStats stats = Drivers::UartDriver::GetDebugStats(USART1);
            task->System->SetVoiceDebugStats(stats.ReceivedBytes, stats.FfBytes, stats.DroppedBytes, stats.ErrorFlags);

            vTaskDelay(pdMS_TO_TICKS(10U));
        }
    }
}
