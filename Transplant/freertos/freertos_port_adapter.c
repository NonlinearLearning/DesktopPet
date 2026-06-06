#include "freertos_port_adapter.h"

#include "FreeRTOS.h"
#include "task.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"

#define DEBUG_LED_PERIPH RCC_APB2Periph_GPIOC
#define DEBUG_LED_PORT GPIOC
#define DEBUG_LED_PIN GPIO_Pin_13

void vPortSVCHandler(void);
void xPortPendSVHandler(void);
void xPortSysTickHandler(void);

static void DebugLedInitialize(void)
{
    GPIO_InitTypeDef gpioInit;

    RCC_APB2PeriphClockCmd(DEBUG_LED_PERIPH, ENABLE);
    gpioInit.GPIO_Pin = DEBUG_LED_PIN;
    gpioInit.GPIO_Speed = GPIO_Speed_2MHz;
    gpioInit.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(DEBUG_LED_PORT, &gpioInit);
    GPIO_SetBits(DEBUG_LED_PORT, DEBUG_LED_PIN);
}

static void DebugLedOn(void)
{
    GPIO_ResetBits(DEBUG_LED_PORT, DEBUG_LED_PIN);
}

static void DebugLedOff(void)
{
    GPIO_SetBits(DEBUG_LED_PORT, DEBUG_LED_PIN);
}

static void BusyDelay(volatile uint32_t count)
{
    while (count-- > 0U)
    {
        __asm volatile("nop");
    }
}

static void FaultBlinkLoop(uint32_t count)
{
    DebugLedInitialize();

    for (;;)
    {
        for (uint32_t index = 0U; index < count; ++index)
        {
            DebugLedOn();
            BusyDelay(2000000U);
            DebugLedOff();
            BusyDelay(2000000U);
        }

        BusyDelay(5000000U);
    }
}

static int StringEquals(const char *left, const char *right)
{
    if (left == 0 || right == 0)
    {
        return 0;
    }

    while (*left != '\0' && *right != '\0')
    {
        if (*left != *right)
        {
            return 0;
        }

        ++left;
        ++right;
    }

    return (*left == '\0' && *right == '\0') ? 1 : 0;
}

void freertos_svc_handler(void)
{
    vPortSVCHandler();
}

void freertos_pendsv_handler(void)
{
    xPortPendSVHandler();
}

void freertos_systick_handler(void)
{
    xPortSysTickHandler();
}

void freertos_malloc_failed_hook(void)
{
    taskDISABLE_INTERRUPTS();
    FaultBlinkLoop(2U);
}

void freertos_stack_overflow_hook(void *task, char *task_name)
{
    (void) task;

    taskDISABLE_INTERRUPTS();

    if (StringEquals(task_name, "ActionTask") != 0)
    {
        FaultBlinkLoop(5U);
    }
    else if (StringEquals(task_name, "VoiceTask") != 0)
    {
        FaultBlinkLoop(6U);
    }
    else if (StringEquals(task_name, "StatusTask") != 0)
    {
        FaultBlinkLoop(7U);
    }
    else if (StringEquals(task_name, "DisplayTask") != 0)
    {
        FaultBlinkLoop(8U);
    }

    FaultBlinkLoop(3U);
}

void freertos_assert_trap(void)
{
    taskDISABLE_INTERRUPTS();
    FaultBlinkLoop(4U);
}

void vApplicationMallocFailedHook(void)
{
    freertos_malloc_failed_hook();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *task_name)
{
    freertos_stack_overflow_hook((void *) task, task_name);
}
