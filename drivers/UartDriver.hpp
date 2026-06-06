/**
 * @file UartDriver.hpp
 * @brief UART 驱动的实现。
 */
#pragma once

#include <cstddef>
#include <cstdint>

#include "misc.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_usart.h"

namespace Drivers
{
    class UartDriver
    {
    public:
        struct DebugStats
        {
            std::uint16_t ReceivedBytes;
            std::uint16_t FfBytes;
            std::uint16_t DroppedBytes;
            std::uint8_t ErrorFlags;
        };

        struct Config
        {
            USART_TypeDef *instance;
            std::uint32_t usartPeriph;
            GPIO_TypeDef *txPort;
            std::uint32_t txGpioPeriph;
            std::uint16_t txPin;
            GPIO_TypeDef *rxPort;
            std::uint32_t rxGpioPeriph;
            std::uint16_t rxPin;
            std::uint32_t baudRate;
        };

        UartDriver();

        bool Initialize(const Config &config);
        void EnableRxInterrupt();
        void DisableRxInterrupt();
        void WriteByte(std::uint8_t data);
        void Write(const std::uint8_t *buffer, std::size_t length);
        bool ReadByte(std::uint8_t *data);

    private:
        static constexpr std::size_t RxBufferSize = 32U;

        struct RxBuffer
        {
            volatile std::uint8_t Data[RxBufferSize];
            volatile std::uint8_t Head;
            volatile std::uint8_t Tail;
        };

        static inline RxBuffer Usart1RxBuffer = {};
        static inline RxBuffer Usart3RxBuffer = {};

        USART_TypeDef *Instance;
        bool IsInitialized;

    public:
        static void HandleInterrupt(USART_TypeDef *instance);
        static DebugStats GetDebugStats(USART_TypeDef *instance);

    private:
        static inline volatile std::uint16_t Usart1ReceivedBytes = 0U;
        static inline volatile std::uint16_t Usart1FfBytes = 0U;
        static inline volatile std::uint16_t Usart1DroppedBytes = 0U;
        static inline volatile std::uint8_t Usart1ErrorFlags = 0U;
        static inline volatile std::uint16_t Usart3ReceivedBytes = 0U;
        static inline volatile std::uint16_t Usart3FfBytes = 0U;
        static inline volatile std::uint16_t Usart3DroppedBytes = 0U;
        static inline volatile std::uint8_t Usart3ErrorFlags = 0U;

        static bool PopByte(RxBuffer &buffer, std::uint8_t *data);
        static bool PushByte(RxBuffer &buffer, std::uint8_t data);
    };

    inline UartDriver::UartDriver()
        : Instance(nullptr),
          IsInitialized(false)
    {
    }

    inline bool UartDriver::Initialize(const Config &config)
    {
        GPIO_InitTypeDef gpioInit;
        USART_InitTypeDef usartInit;

        if (config.instance == nullptr || config.txPort == nullptr || config.rxPort == nullptr || config.baudRate == 0U)
        {
            return false;
        }

        RCC_APB2PeriphClockCmd(config.txGpioPeriph | config.rxGpioPeriph, ENABLE);

        if (config.instance == USART1)
        {
            RCC_APB2PeriphClockCmd(config.usartPeriph, ENABLE);
        }
        else
        {
            RCC_APB1PeriphClockCmd(config.usartPeriph, ENABLE);
        }

        gpioInit.GPIO_Pin = config.txPin;
        gpioInit.GPIO_Speed = GPIO_Speed_50MHz;
        gpioInit.GPIO_Mode = GPIO_Mode_AF_PP;
        GPIO_Init(config.txPort, &gpioInit);

        gpioInit.GPIO_Pin = config.rxPin;
        gpioInit.GPIO_Mode = GPIO_Mode_IPU;
        GPIO_Init(config.rxPort, &gpioInit);

        USART_StructInit(&usartInit);
        usartInit.USART_BaudRate = config.baudRate;
        usartInit.USART_WordLength = USART_WordLength_8b;
        usartInit.USART_StopBits = USART_StopBits_1;
        usartInit.USART_Parity = USART_Parity_No;
        usartInit.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
        usartInit.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
        USART_Init(config.instance, &usartInit);
        USART_ITConfig(config.instance, USART_IT_RXNE, DISABLE);

        NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
        NVIC_InitTypeDef nvicInit;
        nvicInit.NVIC_IRQChannelCmd = ENABLE;
        nvicInit.NVIC_IRQChannelPreemptionPriority = 1U;
        nvicInit.NVIC_IRQChannelSubPriority = 1U;
        if (config.instance == USART1)
        {
            nvicInit.NVIC_IRQChannel = USART1_IRQn;
        }
        else if (config.instance == USART3)
        {
            nvicInit.NVIC_IRQChannel = USART3_IRQn;
        }
        else
        {
            nvicInit.NVIC_IRQChannel = USART2_IRQn;
        }
        NVIC_Init(&nvicInit);

        USART_Cmd(config.instance, ENABLE);

        Instance = config.instance;
        IsInitialized = true;
        return true;
    }

    inline void UartDriver::EnableRxInterrupt()
    {
        if (!IsInitialized)
        {
            return;
        }

        USART_ITConfig(Instance, USART_IT_RXNE, ENABLE);
    }

    inline void UartDriver::DisableRxInterrupt()
    {
        if (!IsInitialized)
        {
            return;
        }

        USART_ITConfig(Instance, USART_IT_RXNE, DISABLE);
    }

    inline void UartDriver::WriteByte(std::uint8_t data)
    {
        if (!IsInitialized)
        {
            return;
        }

        USART_SendData(Instance, data);
        while (USART_GetFlagStatus(Instance, USART_FLAG_TXE) == RESET)
        {
        }
    }

    inline void UartDriver::Write(const std::uint8_t *buffer, std::size_t length)
    {
        if (!IsInitialized || buffer == nullptr)
        {
            return;
        }

        for (std::size_t index = 0; index < length; ++index)
        {
            WriteByte(buffer[index]);
        }
    }

    inline bool UartDriver::ReadByte(std::uint8_t *data)
    {
        if (!IsInitialized || data == nullptr)
        {
            return false;
        }

        if (Instance == USART1)
        {
            return PopByte(Usart1RxBuffer, data);
        }

        if (Instance == USART3)
        {
            return PopByte(Usart3RxBuffer, data);
        }

        if (USART_GetFlagStatus(Instance, USART_FLAG_RXNE) == RESET)
        {
            return false;
        }

        *data = static_cast<std::uint8_t>(USART_ReceiveData(Instance));
        return true;
    }

    inline void UartDriver::HandleInterrupt(USART_TypeDef *instance)
    {
        if (instance == nullptr)
        {
            return;
        }

        const std::uint16_t status = instance->SR;
        const std::uint8_t errorFlags = static_cast<std::uint8_t>(((status & USART_SR_PE) != 0U ? 0x01U : 0U) |
                                                                  ((status & USART_SR_FE) != 0U ? 0x02U : 0U) |
                                                                  ((status & USART_SR_NE) != 0U ? 0x04U : 0U) |
                                                                  ((status & USART_SR_ORE) != 0U ? 0x08U : 0U));

        if ((status & USART_SR_RXNE) == 0U)
        {
            if (instance == USART1)
            {
                Usart1ErrorFlags |= errorFlags;
            }
            else if (instance == USART3)
            {
                Usart3ErrorFlags |= errorFlags;
            }
            return;
        }

        const std::uint8_t data = static_cast<std::uint8_t>(USART_ReceiveData(instance));
        if (instance == USART1)
        {
            Usart1ReceivedBytes += 1U;
            if (data == 0xFFU)
            {
                Usart1FfBytes += 1U;
            }
            if (PushByte(Usart1RxBuffer, data))
            {
                Usart1DroppedBytes += 1U;
            }
            Usart1ErrorFlags |= errorFlags;
        }
        else if (instance == USART3)
        {
            Usart3ReceivedBytes += 1U;
            if (data == 0xFFU)
            {
                Usart3FfBytes += 1U;
            }
            if (PushByte(Usart3RxBuffer, data))
            {
                Usart3DroppedBytes += 1U;
            }
            Usart3ErrorFlags |= errorFlags;
        }
    }

    inline bool UartDriver::PopByte(RxBuffer &buffer, std::uint8_t *data)
    {
        if (buffer.Head == buffer.Tail)
        {
            return false;
        }

        *data = buffer.Data[buffer.Tail];
        buffer.Tail = static_cast<std::uint8_t>((buffer.Tail + 1U) % RxBufferSize);
        return true;
    }

    inline bool UartDriver::PushByte(RxBuffer &buffer, std::uint8_t data)
    {
        const std::uint8_t nextHead = static_cast<std::uint8_t>((buffer.Head + 1U) % RxBufferSize);
        bool dropped = false;

        if (nextHead == buffer.Tail)
        {
            buffer.Tail = static_cast<std::uint8_t>((buffer.Tail + 1U) % RxBufferSize);
            dropped = true;
        }

        buffer.Data[buffer.Head] = data;
        buffer.Head = nextHead;
        return dropped;
    }

    inline UartDriver::DebugStats UartDriver::GetDebugStats(USART_TypeDef *instance)
    {
        DebugStats stats = {};

        if (instance == USART1)
        {
            stats.ReceivedBytes = Usart1ReceivedBytes;
            stats.FfBytes = Usart1FfBytes;
            stats.DroppedBytes = Usart1DroppedBytes;
            stats.ErrorFlags = Usart1ErrorFlags;
        }
        else if (instance == USART3)
        {
            stats.ReceivedBytes = Usart3ReceivedBytes;
            stats.FfBytes = Usart3FfBytes;
            stats.DroppedBytes = Usart3DroppedBytes;
            stats.ErrorFlags = Usart3ErrorFlags;
        }

        return stats;
    }
}
