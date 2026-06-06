/**
 * @file BluetoothTask.hpp
 * @brief 蓝牙命令任务声明。
 */
#pragma once

extern "C"
{
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
}

#include "../drivers/UartDriver.hpp"
#include "ControlMessage.hpp"
#include "ControlProtocol.hpp"

namespace Tasks
{
class BluetoothTask
{
public:
    BluetoothTask(Drivers::UartDriver *uart, QueueHandle_t commandQueue);

    static void Run(void *parameter);

private:
    Drivers::UartDriver *Uart;
    QueueHandle_t CommandQueue;
};

inline BluetoothTask::BluetoothTask(Drivers::UartDriver *uart, QueueHandle_t commandQueue)
    : Uart(uart),
      CommandQueue(commandQueue)
{
}

inline void BluetoothTask::Run(void *parameter)
{
    BluetoothTask *task = static_cast<BluetoothTask *>(parameter);
    std::uint8_t data = 0U;
    ControlMessage message = {};
    static const std::uint8_t kWelcomeMessage[] =
        "W/S/A/D MOVE  T TAIL  X STAND\r\n";

    if (task == nullptr || task->Uart == nullptr)
    {
        vTaskDelete(nullptr);
    }

    task->Uart->Write(kWelcomeMessage, sizeof(kWelcomeMessage) - 1U);

    while (1)
    {
        if (task->Uart->ReadByte(&data) && ControlProtocol::TryParseBluetoothByte(data, message))
        {
            xQueueSend(task->CommandQueue, &message, 0U);
        }

        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}
}
