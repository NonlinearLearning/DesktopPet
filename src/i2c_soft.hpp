#pragma once

#include <cstdint>

#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"

namespace Kernel
{
struct I2CBus
{
    GPIO_TypeDef *SCLPort = nullptr;
    uint16_t SCLPin = 0U;
    GPIO_TypeDef *SDAPort = nullptr;
    uint16_t SDAPin = 0U;
    uint32_t DelayCycles = 0U;
};

class I2CSoft
{
public:
    explicit I2CSoft(const I2CBus &bus);

    void Initialize() const
    {
        GPIO_InitTypeDef gpio = {};
        gpio.GPIO_Mode = GPIO_Mode_Out_OD;
        gpio.GPIO_Speed = GPIO_Speed_50MHz;

        if (m_Bus.SCLPort == GPIOA || m_Bus.SDAPort == GPIOA) {
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
        }
        if (m_Bus.SCLPort == GPIOB || m_Bus.SDAPort == GPIOB) {
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
        }
        if (m_Bus.SCLPort == GPIOC || m_Bus.SDAPort == GPIOC) {
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
        }
        if (m_Bus.SCLPort == GPIOD || m_Bus.SDAPort == GPIOD) {
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
        }
        if (m_Bus.SCLPort == GPIOE || m_Bus.SDAPort == GPIOE) {
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);
        }

        gpio.GPIO_Pin = m_Bus.SCLPin;
        GPIO_Init(m_Bus.SCLPort, &gpio);
        gpio.GPIO_Pin = m_Bus.SDAPin;
        GPIO_Init(m_Bus.SDAPort, &gpio);

        SDAHigh();
        SCLHigh();
    }

    void Start() const
    {
        SDAHigh();
        SCLHigh();
        Delay();
        SDALow();
        Delay();
        SCLLow();
        Delay();
    }

    void Stop() const
    {
        SCLLow();
        SDALow();
        Delay();
        SCLHigh();
        Delay();
        SDAHigh();
        Delay();
    }

    bool WriteByte(uint8_t data) const
    {
        for (uint8_t bit = 0U; bit < 8U; ++bit) {
            SCLLow();
            Delay();
            if ((data & 0x80U) != 0U) {
                SDAHigh();
            } else {
                SDALow();
            }
            Delay();
            SCLHigh();
            Delay();
            Delay();
            data <<= 1U;
        }

        SCLLow();
        Delay();
        return WaitAck();
    }

    uint8_t ReadByte(bool needAck) const
    {
        uint8_t data = 0U;

        SDAHigh();
        for (uint8_t bit = 0U; bit < 8U; ++bit) {
            SCLLow();
            Delay();
            SCLHigh();
            Delay();
            Delay();
            data <<= 1U;
            if (ReadSDA()) {
                data |= 0x01U;
            }
        }

        SCLLow();
        Delay();

        if (needAck) {
            SendAck();
        } else {
            SendNack();
        }

        return data;
    }

    bool WaitAck() const
    {
        SCLLow();
        SDAHigh();
        Delay();
        SCLHigh();
        Delay();
        Delay();

        const bool ack = !ReadSDA();
        Delay();
        SCLLow();
        Delay();
        return ack;
    }

    void SendAck() const
    {
        SCLLow();
        SDALow();
        Delay();
        SCLHigh();
        Delay();
        Delay();
        SCLLow();
        Delay();
        SDAHigh();
        Delay();
    }

    void SendNack() const
    {
        SCLLow();
        SDAHigh();
        Delay();
        SCLHigh();
        Delay();
        Delay();
        SCLLow();
        Delay();
    }

private:
    I2CBus m_Bus;

    void Delay() const
    {
        if (m_Bus.DelayCycles == 0U) {
            return;
        }

        volatile uint32_t count = 24U * m_Bus.DelayCycles;
        while (count-- > 0U) {
            __asm volatile("nop");
        }
    }

    void SCLHigh() const
    {
        GPIO_SetBits(m_Bus.SCLPort, m_Bus.SCLPin);
    }

    void SCLLow() const
    {
        GPIO_ResetBits(m_Bus.SCLPort, m_Bus.SCLPin);
    }

    void SDAHigh() const
    {
        GPIO_SetBits(m_Bus.SDAPort, m_Bus.SDAPin);
    }

    void SDALow() const
    {
        GPIO_ResetBits(m_Bus.SDAPort, m_Bus.SDAPin);
    }

    bool ReadSDA() const
    {
        return GPIO_ReadInputDataBit(m_Bus.SDAPort, m_Bus.SDAPin) == Bit_SET;
    }
};
}

inline Kernel::I2CSoft::I2CSoft(const Kernel::I2CBus &bus)
    : m_Bus(bus)
{
}
