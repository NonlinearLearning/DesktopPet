/**
 * @file LedDriver.hpp
 * @brief 双路 LED PWM 驱动。
 */
#pragma once

#include <cstdint>

#include "PwmDriver.hpp"

namespace Drivers
{
class LedDriver
{
public:
    struct Config
    {
        PwmDriver *Pwm;
        PwmDriver::Channel LeftChannel;
        PwmDriver::Channel RightChannel;
        std::uint16_t MaximumPulse;
    };

    LedDriver();

    bool Attach(const Config &config);
    void Update(bool enabled, bool breathingEnabled);

private:
    PwmDriver *Pwm;
    PwmDriver::Channel LeftChannel;
    PwmDriver::Channel RightChannel;
    std::uint16_t MaximumPulse;
    std::uint16_t Pulse;
    std::uint16_t WaitTicks;
    bool Rising;
    bool IsAttached;
};

inline LedDriver::LedDriver()
    : Pwm(nullptr),
      LeftChannel(PwmDriver::Channel3),
      RightChannel(PwmDriver::Channel4),
      MaximumPulse(20000U),
      Pulse(0U),
      WaitTicks(0U),
      Rising(true),
      IsAttached(false)
{
}

inline bool LedDriver::Attach(const Config &config)
{
    if (config.Pwm == nullptr || config.MaximumPulse == 0U)
    {
        return false;
    }

    Pwm = config.Pwm;
    LeftChannel = config.LeftChannel;
    RightChannel = config.RightChannel;
    MaximumPulse = config.MaximumPulse;
    Pulse = 0U;
    WaitTicks = 0U;
    Rising = true;
    IsAttached = true;
    return true;
}

inline void LedDriver::Update(bool enabled, bool breathingEnabled)
{
    if (!IsAttached)
    {
        return;
    }

    if (!enabled)
    {
        Pulse = 0U;
    }
    else if (!breathingEnabled)
    {
        Pulse = MaximumPulse;
    }
    else if (WaitTicks > 0U)
    {
        --WaitTicks;
    }
    else if (Rising)
    {
        Pulse = static_cast<std::uint16_t>(Pulse + 100U);
        if (Pulse >= MaximumPulse)
        {
            Pulse = MaximumPulse;
            Rising = false;
        }
    }
    else if (Pulse > 100U)
    {
        Pulse = static_cast<std::uint16_t>(Pulse - 100U);
    }
    else
    {
        Pulse = 0U;
        Rising = true;
        WaitTicks = 20U;
    }

    Pwm->SetPulse(LeftChannel, Pulse);
    Pwm->SetPulse(RightChannel, Pulse);
}
}
