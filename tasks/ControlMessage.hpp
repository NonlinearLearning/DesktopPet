/**
 * @file ControlMessage.hpp
 * @brief 控制消息协议。
 */
#pragma once

#include <cstdint>

namespace Tasks
{
enum class PetCommand : std::uint8_t
{
    RelaxedGetDown = 0,
    Sit,
    Stand,
    GetDown,
    Forward,
    Backward,
    TurnLeft,
    TurnRight,
    Swing,
    JumpForward,
    JumpBackward,
    Hello,
    Stretch,
    LegStretch
};

enum class PetExpression : std::uint8_t
{
    Sleep = 0,
    Alert,
    Happy,
    Mania,
    VeryHappy,
    Eyes,
    Hello
};

enum class ControlMessageKind : std::uint8_t
{
    SetAction = 0,
    ToggleTail,
    AdjustMoveSpeed,
    AdjustSwingSpeed,
    SetAllLedEnabled,
    SetBreathingLedEnabled,
    ToggleBatteryOverlay
};

struct ControlMessage
{
    ControlMessageKind Kind;
    PetCommand Action;
    std::uint16_t Value;
    bool Flag;
    bool ContinuousMotion;

    static ControlMessage ActionMessage(PetCommand action, bool continuousMotion = false)
    {
        ControlMessage message = {};
        message.Kind = ControlMessageKind::SetAction;
        message.Action = action;
        message.ContinuousMotion = continuousMotion;
        return message;
    }

    static ControlMessage FlagMessage(ControlMessageKind kind, bool flag)
    {
        ControlMessage message = {};
        message.Kind = kind;
        message.Flag = flag;
        return message;
    }

    static ControlMessage ToggleTailMessage()
    {
        ControlMessage message = {};
        message.Kind = ControlMessageKind::ToggleTail;
        return message;
    }

    static ControlMessage ValueMessage(ControlMessageKind kind, std::uint16_t value)
    {
        ControlMessage message = {};
        message.Kind = kind;
        message.Value = value;
        return message;
    }

    static ControlMessage ToggleBatteryMessage()
    {
        ControlMessage message = {};
        message.Kind = ControlMessageKind::ToggleBatteryOverlay;
        return message;
    }
};
}
