#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "FreeRTOS.h"
#include "task.h"
#include "../app/AppRuntime.hpp"

#define LED_PERIPH RCC_APB2Periph_GPIOC
#define LED_PORT GPIOC
#define LED_PIN GPIO_Pin_13

static void BusyDelay(volatile uint32_t count)
{
    while (count-- > 0U)
    {
        __asm volatile("nop");
    }
}

static void InitializeStatusLed(void)
{
    GPIO_InitTypeDef gpioInit;

    RCC_APB2PeriphClockCmd(LED_PERIPH, ENABLE);

    gpioInit.GPIO_Pin = LED_PIN;
    gpioInit.GPIO_Speed = GPIO_Speed_2MHz;
    gpioInit.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(LED_PORT, &gpioInit);
    GPIO_SetBits(LED_PORT, LED_PIN);
}

static void TurnLedOn(void)
{
    GPIO_ResetBits(LED_PORT, LED_PIN);
}

static void TurnLedOff(void)
{
    GPIO_SetBits(LED_PORT, LED_PIN);
}

int main(void)
{
    InitializeStatusLed();
    TurnLedOn();

    if (AppRuntimeInitialize() == 0)
    {
        while (1)
        {
            TurnLedOn();
            BusyDelay(150000U);
            TurnLedOff();
            BusyDelay(300000U);
        }
    }

    TurnLedOff();
    vTaskStartScheduler();

    while (1)
    {
        TurnLedOn();
        BusyDelay(150000U);
        TurnLedOff();
        BusyDelay(300000U);
    }
}
