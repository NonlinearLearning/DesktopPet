/**
 * @file PwmDriver.hpp
 * @brief PWM 驱动的实现。
 */
#pragma once

#include <cstdint>

#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_tim.h"

namespace Drivers
{
class PwmDriver
{
public:
    enum Channel : std::uint8_t
    {
        Channel1 = 1,
        Channel2 = 2,
        Channel3 = 3,
        Channel4 = 4
    };

    struct OutputConfig
    {
        TIM_TypeDef *timer;
        std::uint32_t timerPeriph;
        GPIO_TypeDef *gpioPort;
        std::uint32_t gpioPeriph;
        std::uint16_t gpioPin;
        Channel channel;
        std::uint16_t period;
        std::uint16_t prescaler;
        std::uint16_t initialPulse;
    };

    PwmDriver();

    bool Initialize(const OutputConfig &config);
    void SetPulse(Channel channel, std::uint16_t pulse);
    std::uint16_t GetPeriod() const;

private:
    TIM_TypeDef *Timer;
    std::uint16_t Period;
    bool IsInitialized;
};

inline PwmDriver::PwmDriver()
    : Timer(nullptr),
      Period(0U),
      IsInitialized(false)
{
}

inline bool PwmDriver::Initialize(const OutputConfig &config)
{
    GPIO_InitTypeDef gpioInit;
    TIM_TimeBaseInitTypeDef timeBaseInit;

    RCC_APB2PeriphClockCmd(config.gpioPeriph, ENABLE);

    if (config.timer == nullptr || config.gpioPort == nullptr || config.period == 0U)
    {
        return false;
    }

    if (config.timer == TIM1)
    {
        RCC_APB2PeriphClockCmd(config.timerPeriph, ENABLE);
    }
    else
    {
        RCC_APB1PeriphClockCmd(config.timerPeriph, ENABLE);
    }

    gpioInit.GPIO_Pin = config.gpioPin;
    gpioInit.GPIO_Speed = GPIO_Speed_50MHz;
    gpioInit.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(config.gpioPort, &gpioInit);

    TIM_TimeBaseStructInit(&timeBaseInit);
    timeBaseInit.TIM_Prescaler = config.prescaler;
    timeBaseInit.TIM_CounterMode = TIM_CounterMode_Up;
    timeBaseInit.TIM_Period = config.period;
    timeBaseInit.TIM_ClockDivision = TIM_CKD_DIV1;
    timeBaseInit.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(config.timer, &timeBaseInit);

    TIM_OCInitTypeDef ocInit;

    TIM_OCStructInit(&ocInit);
    ocInit.TIM_OCMode = TIM_OCMode_PWM1;
    ocInit.TIM_OutputState = TIM_OutputState_Enable;
    ocInit.TIM_OCPolarity = TIM_OCPolarity_High;
    ocInit.TIM_Pulse = config.initialPulse;

    switch (config.channel)
    {
    case Channel1:
        TIM_OC1Init(config.timer, &ocInit);
        TIM_OC1PreloadConfig(config.timer, TIM_OCPreload_Enable);
        break;
    case Channel2:
        TIM_OC2Init(config.timer, &ocInit);
        TIM_OC2PreloadConfig(config.timer, TIM_OCPreload_Enable);
        break;
    case Channel3:
        TIM_OC3Init(config.timer, &ocInit);
        TIM_OC3PreloadConfig(config.timer, TIM_OCPreload_Enable);
        break;
    case Channel4:
        TIM_OC4Init(config.timer, &ocInit);
        TIM_OC4PreloadConfig(config.timer, TIM_OCPreload_Enable);
        break;
    }

    TIM_ARRPreloadConfig(config.timer, ENABLE);

    if (config.timer == TIM1)
    {
        TIM_CtrlPWMOutputs(config.timer, ENABLE);
    }

    TIM_Cmd(config.timer, ENABLE);

    Timer = config.timer;
    Period = config.period;
    IsInitialized = true;
    return true;
}

inline void PwmDriver::SetPulse(Channel channel, std::uint16_t pulse)
{
    if (!IsInitialized)
    {
        return;
    }

    if (pulse > Period)
    {
        pulse = Period;
    }

    switch (channel)
    {
    case Channel1:
        TIM_SetCompare1(Timer, pulse);
        break;
    case Channel2:
        TIM_SetCompare2(Timer, pulse);
        break;
    case Channel3:
        TIM_SetCompare3(Timer, pulse);
        break;
    case Channel4:
        TIM_SetCompare4(Timer, pulse);
        break;
    }
}

inline std::uint16_t PwmDriver::GetPeriod() const
{
    return Period;
}
}
