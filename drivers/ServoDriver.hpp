/**
 * @file ServoDriver.hpp
 * @brief 舵机驱动的实现。
 */
#pragma once

#include <cstdint>

#include "PwmDriver.hpp"

namespace Drivers
{
class ServoDriver
{
public:
    struct Config
    {
        PwmDriver *pwm;
        PwmDriver::Channel channel;
        std::uint16_t minPulse;
        std::uint16_t maxPulse;
        float minAngle;
        float maxAngle;
        bool reverse;
    };

    ServoDriver();

    bool Attach(const Config &config);
    void SetAngle(float angle);
    void SetPulse(std::uint16_t pulse);

private:
    PwmDriver *Pwm;
    PwmDriver::Channel Channel;
    std::uint16_t MinPulse;
    std::uint16_t MaxPulse;
    float MinAngle;
    float MaxAngle;
    bool IsReversed;
    bool IsAttached;
};

inline ServoDriver::ServoDriver()
    : Pwm(nullptr),
      Channel(PwmDriver::Channel1),
      MinPulse(0U),
      MaxPulse(0U),
      MinAngle(0.0F),
      MaxAngle(180.0F),
      IsReversed(false),
      IsAttached(false)
{
}

inline bool ServoDriver::Attach(const Config &config)
{
    if (config.pwm == nullptr || config.minPulse >= config.maxPulse || config.minAngle >= config.maxAngle)
    {
        return false;
    }

    Pwm = config.pwm;
    Channel = config.channel;
    MinPulse = config.minPulse;
    MaxPulse = config.maxPulse;
    MinAngle = config.minAngle;
    MaxAngle = config.maxAngle;
    IsReversed = config.reverse;
    IsAttached = true;
    return true;
}

inline void ServoDriver::SetAngle(float angle)
{
    if (!IsAttached)
    {
        return;
    }

    if (angle < MinAngle)
    {
        angle = MinAngle;
    }

    if (angle > MaxAngle)
    {
        angle = MaxAngle;
    }

    if (IsReversed)
    {
        angle = MaxAngle - (angle - MinAngle);
    }

    float ratio = (angle - MinAngle) / (MaxAngle - MinAngle);
    float pulse = static_cast<float>(MinPulse) + (static_cast<float>(MaxPulse - MinPulse) * ratio);
    SetPulse(static_cast<std::uint16_t>(pulse));
}

inline void ServoDriver::SetPulse(std::uint16_t pulse)
{
    if (!IsAttached)
    {
        return;
    }

    if (pulse < MinPulse)
    {
        pulse = MinPulse;
    }

    if (pulse > MaxPulse)
    {
        pulse = MaxPulse;
    }

    Pwm->SetPulse(Channel, pulse);
}
}
