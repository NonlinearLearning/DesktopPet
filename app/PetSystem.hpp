/**
 * @file PetSystem.hpp
 * @brief 统一桌宠系统，负责协调动作、表情与运行态快照。
 */
#pragma once

#include "PetSnapshot.hpp"
#include "../tasks/PetMotionController.hpp"

class PetSystem
{
public:
    static constexpr std::uint8_t PendingCapacity = 8U;

    PetSystem();

    bool AttachMotionController(Tasks::PetMotionController *motionController);
    void Initialize(Tasks::PetCommand startupCommand, bool continuousMotion);

    PetSnapshot Read() const;
    void Dispatch(const Tasks::ControlMessage &message);
    void Tick(std::uint16_t elapsedMilliseconds);

    void SetBatteryLevel(std::uint16_t batteryRaw, std::uint16_t batteryLevel, bool charging);
    void SetLastVoiceByte(std::uint8_t data, bool matched);
    void SetVoiceDebugStats(std::uint16_t receivedBytes,
                            std::uint16_t ffBytes,
                            std::uint16_t droppedBytes,
                            std::uint8_t errorFlags);
    bool IsBusy() const;

private:
    struct PendingAction
    {
        Tasks::ControlMessage Message;
        std::uint8_t RepeatCount;
    };

    static Tasks::PetExpression ExpressionForCommand(Tasks::PetCommand command);
    static bool IsActionAffectingMessage(const Tasks::ControlMessage &message);
    static bool CanMergeAction(const PendingAction &pending, const Tasks::ControlMessage &message);

    void ApplyImmediate(const Tasks::ControlMessage &message);
    bool EnqueuePendingAction(const Tasks::ControlMessage &message);
    bool DequeuePendingAction(Tasks::ControlMessage &message);
    void UpdateQueueDebugState();

    PetSnapshot Snapshot;
    Tasks::PetMotionController *MotionController;
    PendingAction PendingQueue[PendingCapacity];
    std::uint8_t PendingCount;
    std::uint16_t PendingEnqueueErrors;
};

inline PetSystem::PetSystem()
    : Snapshot{},
      MotionController(nullptr),
      PendingQueue{},
      PendingCount(0U),
      PendingEnqueueErrors(0U)
{
    Snapshot.ActiveCommand = Tasks::PetCommand::Stand;
    Snapshot.Expression = Tasks::PetExpression::Eyes;
    Snapshot.MoveDelayMilliseconds = 200U;
    Snapshot.SwingDelayMilliseconds = 6U;
    Snapshot.BatteryRaw = 0U;
    Snapshot.BatteryLevel = 0U;
    Snapshot.VoiceReceivedBytes = 0U;
    Snapshot.VoiceFfBytes = 0U;
    Snapshot.VoiceDroppedBytes = 0U;
    Snapshot.PendingEnqueueErrors = 0U;
    Snapshot.LastVoiceByte = 0U;
    Snapshot.VoiceErrorFlags = 0U;
    Snapshot.PendingActionCount = 0U;
    for (std::uint8_t index = 0U; index < PetSnapshot::VoiceHistoryLength; ++index) {
        Snapshot.VoiceHistory[index] = 0U;
    }
    Snapshot.TailEnabled = false;
    Snapshot.AllLedEnabled = false;
    Snapshot.BreathingLedEnabled = false;
    Snapshot.BatteryOverlayEnabled = true;
    Snapshot.Charging = false;
    Snapshot.ContinuousMotion = false;
    Snapshot.LastVoiceMatched = false;
    Snapshot.SystemBusy = false;
}

inline bool PetSystem::AttachMotionController(Tasks::PetMotionController *motionController)
{
    MotionController = motionController;
    return MotionController != nullptr;
}

inline Tasks::PetExpression PetSystem::ExpressionForCommand(Tasks::PetCommand command)
{
    switch (command) {
    case Tasks::PetCommand::RelaxedGetDown:
        return Tasks::PetExpression::Sleep;
    case Tasks::PetCommand::Sit:
    case Tasks::PetCommand::GetDown:
        return Tasks::PetExpression::Alert;
    case Tasks::PetCommand::Stand:
        return Tasks::PetExpression::Eyes;
    case Tasks::PetCommand::Forward:
    case Tasks::PetCommand::Backward:
    case Tasks::PetCommand::TurnLeft:
    case Tasks::PetCommand::TurnRight:
    case Tasks::PetCommand::JumpForward:
    case Tasks::PetCommand::JumpBackward:
        return Tasks::PetExpression::Happy;
    case Tasks::PetCommand::Swing:
        return Tasks::PetExpression::VeryHappy;
    case Tasks::PetCommand::Hello:
    case Tasks::PetCommand::Stretch:
    case Tasks::PetCommand::LegStretch:
        return Tasks::PetExpression::Hello;
    default:
        return Tasks::PetExpression::Eyes;
    }
}

inline bool PetSystem::IsActionAffectingMessage(const Tasks::ControlMessage &message)
{
    switch (message.Kind) {
    case Tasks::ControlMessageKind::SetAction:
    case Tasks::ControlMessageKind::ToggleTail:
    case Tasks::ControlMessageKind::AdjustMoveSpeed:
    case Tasks::ControlMessageKind::AdjustSwingSpeed:
        return true;
    default:
        return false;
    }
}

inline bool PetSystem::CanMergeAction(const PendingAction &pending, const Tasks::ControlMessage &message)
{
    return pending.Message.Kind == message.Kind && pending.Message.Action == message.Action &&
           pending.Message.Value == message.Value && pending.Message.Flag == message.Flag &&
           pending.Message.ContinuousMotion == message.ContinuousMotion;
}

inline void PetSystem::Initialize(Tasks::PetCommand startupCommand, bool continuousMotion)
{
    taskENTER_CRITICAL();
    Snapshot.ActiveCommand = startupCommand;
    Snapshot.Expression = ExpressionForCommand(startupCommand);
    Snapshot.ContinuousMotion = continuousMotion;
    Snapshot.PendingActionCount = 0U;
    Snapshot.PendingEnqueueErrors = 0U;
    Snapshot.SystemBusy = false;
    taskEXIT_CRITICAL();

    PendingCount = 0U;
    PendingEnqueueErrors = 0U;

    if (MotionController != nullptr) {
        MotionController->Initialize();
        MotionController->SetCommand(startupCommand);
    }
}

inline PetSnapshot PetSystem::Read() const
{
    taskENTER_CRITICAL();
    PetSnapshot copy = Snapshot;
    taskEXIT_CRITICAL();
    return copy;
}

inline void PetSystem::ApplyImmediate(const Tasks::ControlMessage &message)
{
    taskENTER_CRITICAL();

    switch (message.Kind) {
    case Tasks::ControlMessageKind::SetAction:
        Snapshot.ActiveCommand = message.Action;
        Snapshot.Expression = ExpressionForCommand(message.Action);
        Snapshot.ContinuousMotion = message.ContinuousMotion;
        taskEXIT_CRITICAL();
        if (MotionController != nullptr) {
            MotionController->SetCommand(message.Action);
        }
        return;

    case Tasks::ControlMessageKind::ToggleTail:
        Snapshot.TailEnabled = !Snapshot.TailEnabled;
        Snapshot.Expression = Tasks::PetExpression::Alert;
        break;

    case Tasks::ControlMessageKind::AdjustMoveSpeed:
        if (Snapshot.MoveDelayMilliseconds > 100U) {
            Snapshot.MoveDelayMilliseconds = static_cast<std::uint16_t>(Snapshot.MoveDelayMilliseconds - 20U);
            Snapshot.Expression =
                (Snapshot.MoveDelayMilliseconds <= 100U) ? Tasks::PetExpression::Mania : Tasks::PetExpression::Happy;
        } else {
            Snapshot.MoveDelayMilliseconds = 200U;
            Snapshot.Expression = Tasks::PetExpression::Happy;
        }
        break;

    case Tasks::ControlMessageKind::AdjustSwingSpeed:
        if (Snapshot.SwingDelayMilliseconds > 3U) {
            Snapshot.SwingDelayMilliseconds = static_cast<std::uint16_t>(Snapshot.SwingDelayMilliseconds - 1U);
            Snapshot.Expression = (Snapshot.SwingDelayMilliseconds <= 3U)
                                      ? Tasks::PetExpression::Mania
                                      : Tasks::PetExpression::VeryHappy;
        } else {
            Snapshot.SwingDelayMilliseconds = 9U;
            Snapshot.Expression = Tasks::PetExpression::VeryHappy;
        }
        break;

    case Tasks::ControlMessageKind::SetAllLedEnabled:
        Snapshot.AllLedEnabled = message.Flag;
        break;

    case Tasks::ControlMessageKind::SetBreathingLedEnabled:
        Snapshot.BreathingLedEnabled = message.Flag;
        break;

    case Tasks::ControlMessageKind::ToggleBatteryOverlay:
        Snapshot.BatteryOverlayEnabled = !Snapshot.BatteryOverlayEnabled;
        break;

    }

    taskEXIT_CRITICAL();
}

inline bool PetSystem::EnqueuePendingAction(const Tasks::ControlMessage &message)
{
    if (PendingCount > 0U && CanMergeAction(PendingQueue[PendingCount - 1U], message)) {
        if (PendingQueue[PendingCount - 1U].RepeatCount < 255U) {
            PendingQueue[PendingCount - 1U].RepeatCount += 1U;
        }
        return true;
    }

    if (PendingCount >= PendingCapacity) {
        return false;
    }

    PendingQueue[PendingCount].Message = message;
    PendingQueue[PendingCount].RepeatCount = 1U;
    PendingCount += 1U;
    return true;
}

inline bool PetSystem::DequeuePendingAction(Tasks::ControlMessage &message)
{
    if (PendingCount == 0U) {
        return false;
    }

    message = PendingQueue[0U].Message;
    if (PendingQueue[0U].RepeatCount > 1U) {
        PendingQueue[0U].RepeatCount -= 1U;
        return true;
    }

    for (std::uint8_t index = 1U; index < PendingCount; ++index) {
        PendingQueue[index - 1U] = PendingQueue[index];
    }
    PendingCount -= 1U;
    return true;
}

inline void PetSystem::UpdateQueueDebugState()
{
    taskENTER_CRITICAL();
    Snapshot.PendingActionCount = PendingCount;
    Snapshot.PendingEnqueueErrors = PendingEnqueueErrors;
    Snapshot.SystemBusy = (MotionController != nullptr && MotionController->IsBusy()) || PendingCount > 0U;
    taskEXIT_CRITICAL();
}

inline void PetSystem::Dispatch(const Tasks::ControlMessage &message)
{
    if (IsActionAffectingMessage(message)) {
        if (IsBusy() || PendingCount > 0U) {
            if (!EnqueuePendingAction(message)) {
                PendingEnqueueErrors += 1U;
            }
        } else {
            ApplyImmediate(message);
        }
    } else {
        ApplyImmediate(message);
    }

    UpdateQueueDebugState();
}

inline void PetSystem::Tick(std::uint16_t elapsedMilliseconds)
{
    if (MotionController == nullptr) {
        UpdateQueueDebugState();
        return;
    }

    const PetSnapshot snapshot = Read();
    if (MotionController->Update(snapshot, elapsedMilliseconds)) {
        taskENTER_CRITICAL();
        Snapshot.ActiveCommand = MotionController->GetCurrentCommand();
        Snapshot.Expression = ExpressionForCommand(Snapshot.ActiveCommand);
        taskEXIT_CRITICAL();
    }

    if (!MotionController->IsBusy()) {
        Tasks::ControlMessage pendingMessage = {};
        if (DequeuePendingAction(pendingMessage)) {
            ApplyImmediate(pendingMessage);
        }
    }

    UpdateQueueDebugState();
}

inline void PetSystem::SetBatteryLevel(std::uint16_t batteryRaw, std::uint16_t batteryLevel, bool charging)
{
    taskENTER_CRITICAL();
    Snapshot.BatteryRaw = batteryRaw;
    Snapshot.BatteryLevel = batteryLevel;
    Snapshot.Charging = charging;
    taskEXIT_CRITICAL();
}

inline void PetSystem::SetLastVoiceByte(std::uint8_t data, bool matched)
{
    taskENTER_CRITICAL();
    for (std::uint8_t index = 0U; index + 1U < PetSnapshot::VoiceHistoryLength; ++index) {
        Snapshot.VoiceHistory[index] = Snapshot.VoiceHistory[index + 1U];
    }
    Snapshot.VoiceHistory[PetSnapshot::VoiceHistoryLength - 1U] = data;
    Snapshot.LastVoiceByte = data;
    Snapshot.LastVoiceMatched = matched;
    taskEXIT_CRITICAL();
}

inline void PetSystem::SetVoiceDebugStats(std::uint16_t receivedBytes,
                                          std::uint16_t ffBytes,
                                          std::uint16_t droppedBytes,
                                          std::uint8_t errorFlags)
{
    taskENTER_CRITICAL();
    Snapshot.VoiceReceivedBytes = receivedBytes;
    Snapshot.VoiceFfBytes = ffBytes;
    Snapshot.VoiceDroppedBytes = droppedBytes;
    Snapshot.VoiceErrorFlags = errorFlags;
    taskEXIT_CRITICAL();
}

inline bool PetSystem::IsBusy() const
{
    return MotionController != nullptr && MotionController->IsBusy();
}
