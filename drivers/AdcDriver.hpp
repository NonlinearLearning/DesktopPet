/**
 * @file AdcDriver.hpp
 * @brief ADC 采样驱动。
 */
#pragma once

#include <cstdint>

#include "stm32f10x_adc.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"

namespace Drivers
{
    class AdcDriver
    {
    public:
        struct Config {
            ADC_TypeDef *Instance;
            std::uint32_t AdcPeriph;
            GPIO_TypeDef *Port;
            std::uint32_t GpioPeriph;
            std::uint16_t Pin;
            std::uint8_t Channel;
        };

        AdcDriver();

        bool Initialize(const Config &config);
        std::uint16_t ReadRaw() const;

    private:
        ADC_TypeDef *Instance;
        bool IsInitialized;
    };

    inline AdcDriver::AdcDriver()
        : Instance(nullptr),
          IsInitialized(false)
    {
    }

    inline bool AdcDriver::Initialize(const Config &config)
    {
        if (config.Instance == nullptr || config.Port == nullptr) {
            return false;
        }

        RCC_APB2PeriphClockCmd(config.AdcPeriph | config.GpioPeriph, ENABLE);
        RCC_ADCCLKConfig(RCC_PCLK2_Div6);

        GPIO_InitTypeDef gpioInit;
        gpioInit.GPIO_Pin   = config.Pin;
        gpioInit.GPIO_Mode  = GPIO_Mode_AIN;
        gpioInit.GPIO_Speed = GPIO_Speed_50MHz;
        GPIO_Init(config.Port, &gpioInit);

        ADC_InitTypeDef adcInit;
        ADC_StructInit(&adcInit);
        adcInit.ADC_Mode               = ADC_Mode_Independent;
        adcInit.ADC_ScanConvMode       = DISABLE;
        adcInit.ADC_ContinuousConvMode = DISABLE;
        adcInit.ADC_ExternalTrigConv   = ADC_ExternalTrigConv_None;
        adcInit.ADC_DataAlign          = ADC_DataAlign_Right;
        adcInit.ADC_NbrOfChannel       = 1;
        ADC_Init(config.Instance, &adcInit);
        ADC_RegularChannelConfig(config.Instance, config.Channel, 1U, ADC_SampleTime_55Cycles5);
        ADC_Cmd(config.Instance, ENABLE);

        ADC_ResetCalibration(config.Instance);
        while (ADC_GetResetCalibrationStatus(config.Instance) == SET) {
        }

        ADC_StartCalibration(config.Instance);
        while (ADC_GetCalibrationStatus(config.Instance) == SET) {
        }

        Instance      = config.Instance;
        IsInitialized = true;
        return true;
    }

    inline std::uint16_t AdcDriver::ReadRaw() const
    {
        if (!IsInitialized) {
            return 0U;
        }

        ADC_SoftwareStartConvCmd(Instance, ENABLE);
        while (ADC_GetFlagStatus(Instance, ADC_FLAG_EOC) == RESET) {
        }

        return static_cast<std::uint16_t>(ADC_GetConversionValue(Instance));
    }
}
