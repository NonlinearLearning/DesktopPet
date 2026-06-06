/**
 * @file ControlProtocol.hpp
 * @brief 蓝牙与语音命令字节解析。
 */
#pragma once

#include <cstdint>

#include "ControlMessage.hpp"

namespace Tasks
{
enum class ReferenceCommandCode : std::uint8_t
{
    RelaxedGetDown = 0x29,
    Sit = 0x30,
    Stand = 0x31,
    GetDown = 0x32,
    Forward = 0x33,
    Backward = 0x34,
    TurnLeft = 0x35,
    TurnRight = 0x36,
    Swing = 0x37,
    AdjustMoveSpeed = 0x38,
    AdjustSwingSpeed = 0x39,
    ToggleTail = 0x40,
    JumpForward = 0x41,
    JumpBackward = 0x42,
    Hello = 0x43,
    EnableAllLed = 0x44,
    DisableAllLed = 0x45,
    EnableBreathingLed = 0x46,
    DisableBreathingLed = 0x47,
    Stretch = 0x48,
    LegStretch = 0x49,
    ToggleBatteryOverlay = 0x50
};

class ControlProtocol
{
public:
    static bool TryParseBluetoothByte(std::uint8_t data, ControlMessage &message);
    static bool TryParseVoiceByte(std::uint8_t data, ControlMessage &message);

private:
    static bool TryParseReferenceCommand(std::uint8_t data, ControlMessage &message, bool sustainedMotion);
};

inline bool ControlProtocol::TryParseBluetoothByte(std::uint8_t data, ControlMessage &message)
{
    switch (data)
    {
    case 'w':
    case 'W':
        message = ControlMessage::ActionMessage(PetCommand::Forward, true);
        return true;
    case 's':
    case 'S':
        message = ControlMessage::ActionMessage(PetCommand::Backward, true);
        return true;
    case 'a':
    case 'A':
        message = ControlMessage::ActionMessage(PetCommand::TurnLeft, true);
        return true;
    case 'd':
    case 'D':
        message = ControlMessage::ActionMessage(PetCommand::TurnRight, true);
        return true;
    case 't':
    case 'T':
        message = ControlMessage::ToggleTailMessage();
        return true;
    case 'x':
    case 'X':
        message = ControlMessage::ActionMessage(PetCommand::Stand);
        return true;
    default:
        return TryParseReferenceCommand(data, message, true);
    }
}

inline bool ControlProtocol::TryParseVoiceByte(std::uint8_t data, ControlMessage &message)
{
    return TryParseReferenceCommand(data, message, false);
}

inline bool ControlProtocol::TryParseReferenceCommand(std::uint8_t data, ControlMessage &message, bool sustainedMotion)
{
    switch (static_cast<ReferenceCommandCode>(data))
    {
    case ReferenceCommandCode::RelaxedGetDown:
        message = ControlMessage::ActionMessage(PetCommand::RelaxedGetDown, false);
        return true;
    case ReferenceCommandCode::Sit:
        message = ControlMessage::ActionMessage(PetCommand::Sit, false);
        return true;
    case ReferenceCommandCode::Stand:
        message = ControlMessage::ActionMessage(PetCommand::Stand, false);
        return true;
    case ReferenceCommandCode::GetDown:
        message = ControlMessage::ActionMessage(PetCommand::GetDown, false);
        return true;
    case ReferenceCommandCode::Forward:
        message = ControlMessage::ActionMessage(PetCommand::Forward, sustainedMotion);
        return true;
    case ReferenceCommandCode::Backward:
        message = ControlMessage::ActionMessage(PetCommand::Backward, sustainedMotion);
        return true;
    case ReferenceCommandCode::TurnLeft:
        message = ControlMessage::ActionMessage(PetCommand::TurnLeft, sustainedMotion);
        return true;
    case ReferenceCommandCode::TurnRight:
        message = ControlMessage::ActionMessage(PetCommand::TurnRight, sustainedMotion);
        return true;
    case ReferenceCommandCode::Swing:
        message = ControlMessage::ActionMessage(PetCommand::Swing, false);
        return true;
    case ReferenceCommandCode::AdjustMoveSpeed:
        message = ControlMessage::ValueMessage(ControlMessageKind::AdjustMoveSpeed, 0U);
        return true;
    case ReferenceCommandCode::AdjustSwingSpeed:
        message = ControlMessage::ValueMessage(ControlMessageKind::AdjustSwingSpeed, 0U);
        return true;
    case ReferenceCommandCode::ToggleTail:
        message = ControlMessage::ToggleTailMessage();
        return true;
    case ReferenceCommandCode::JumpForward:
        message = ControlMessage::ActionMessage(PetCommand::JumpForward, false);
        return true;
    case ReferenceCommandCode::JumpBackward:
        message = ControlMessage::ActionMessage(PetCommand::JumpBackward, false);
        return true;
    case ReferenceCommandCode::Hello:
        message = ControlMessage::ActionMessage(PetCommand::Hello, false);
        return true;
    case ReferenceCommandCode::EnableAllLed:
        message = ControlMessage::FlagMessage(ControlMessageKind::SetAllLedEnabled, true);
        return true;
    case ReferenceCommandCode::DisableAllLed:
        message = ControlMessage::FlagMessage(ControlMessageKind::SetAllLedEnabled, false);
        return true;
    case ReferenceCommandCode::EnableBreathingLed:
        message = ControlMessage::FlagMessage(ControlMessageKind::SetBreathingLedEnabled, true);
        return true;
    case ReferenceCommandCode::DisableBreathingLed:
        message = ControlMessage::FlagMessage(ControlMessageKind::SetBreathingLedEnabled, false);
        return true;
    case ReferenceCommandCode::Stretch:
        message = ControlMessage::ActionMessage(PetCommand::Stretch, false);
        return true;
    case ReferenceCommandCode::LegStretch:
        message = ControlMessage::ActionMessage(PetCommand::LegStretch, false);
        return true;
    case ReferenceCommandCode::ToggleBatteryOverlay:
        message = ControlMessage::ToggleBatteryMessage();
        return true;
    default:
        return false;
    }
}
}
