/**
 * @file MotionTestTask.hpp
 * @brief 通过命令队列注入动作消息的测试任务。
 */
#pragma once

#include <cstddef>

extern "C"
{
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
}

#include "ControlMessage.hpp"

namespace Tasks
{
class MotionTestTask
{
public:
    explicit MotionTestTask(QueueHandle_t commandQueue);

    static void Run(void *parameter);

private:
    QueueHandle_t CommandQueue;
};

inline MotionTestTask::MotionTestTask(QueueHandle_t commandQueue)
    : CommandQueue(commandQueue)
{
}

inline void MotionTestTask::Run(void *parameter)
{
    MotionTestTask *task = static_cast<MotionTestTask *>(parameter);

    if (task == nullptr || task->CommandQueue == nullptr)
    {
        vTaskDelete(nullptr);
    }

    static const ControlMessage kScript[] = {
        ControlMessage::ActionMessage(PetCommand::RelaxedGetDown, false),
        ControlMessage::ActionMessage(PetCommand::Sit, false),
        ControlMessage::ActionMessage(PetCommand::Stand, false),
        ControlMessage::ActionMessage(PetCommand::GetDown, false),
        ControlMessage::ActionMessage(PetCommand::Forward, false),
        ControlMessage::ActionMessage(PetCommand::Forward, false),
        ControlMessage::ActionMessage(PetCommand::Forward, false),
        ControlMessage::ActionMessage(PetCommand::Backward, false),
        ControlMessage::ActionMessage(PetCommand::TurnLeft, false),
        ControlMessage::ActionMessage(PetCommand::TurnLeft, false),
        ControlMessage::ActionMessage(PetCommand::TurnRight, false),
        ControlMessage::ActionMessage(PetCommand::Swing, false),
        ControlMessage::ToggleTailMessage(),
        ControlMessage::ToggleTailMessage(),
        ControlMessage::ActionMessage(PetCommand::JumpForward, false),
        ControlMessage::ActionMessage(PetCommand::JumpBackward, false),
        ControlMessage::ActionMessage(PetCommand::Hello, false),
        ControlMessage::ActionMessage(PetCommand::Hello, false),
        ControlMessage::ActionMessage(PetCommand::Hello, false),
        ControlMessage::ActionMessage(PetCommand::Hello, false),
        ControlMessage::ActionMessage(PetCommand::Stretch, false),
        ControlMessage::ActionMessage(PetCommand::LegStretch, false),
    };

    vTaskDelay(pdMS_TO_TICKS(1000U));

    while (1)
    {
        for (std::size_t index = 0U; index < (sizeof(kScript) / sizeof(kScript[0])); ++index)
        {
            xQueueSend(task->CommandQueue, &kScript[index], portMAX_DELAY);
            vTaskDelay(pdMS_TO_TICKS(40U));
        }

        vTaskDelay(pdMS_TO_TICKS(5000U));
    }
}
}
