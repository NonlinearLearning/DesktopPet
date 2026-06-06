/**
 * @file PetSnapshot.hpp
 * @brief 统一桌宠系统共享快照。
 */
#pragma once

#include <cstdint>

#include "../tasks/ControlMessage.hpp"

struct PetSnapshot
{
    static constexpr std::uint8_t VoiceHistoryLength = 4U;

    Tasks::PetCommand ActiveCommand;
    Tasks::PetExpression Expression;
    std::uint16_t MoveDelayMilliseconds;
    std::uint16_t SwingDelayMilliseconds;
    std::uint16_t BatteryRaw;
    std::uint16_t BatteryLevel;
    std::uint16_t VoiceReceivedBytes;
    std::uint16_t VoiceFfBytes;
    std::uint16_t VoiceDroppedBytes;
    std::uint16_t PendingEnqueueErrors;
    std::uint8_t LastVoiceByte;
    std::uint8_t VoiceErrorFlags;
    std::uint8_t PendingActionCount;
    std::uint8_t VoiceHistory[VoiceHistoryLength];
    bool TailEnabled;
    bool AllLedEnabled;
    bool BreathingLedEnabled;
    bool BatteryOverlayEnabled;
    bool Charging;
    bool ContinuousMotion;
    bool LastVoiceMatched;
    bool SystemBusy;
};
