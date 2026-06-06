extern "C"
{
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_usart.h"
}

#include "../drivers/AdcDriver.hpp"
#include "../drivers/LedDriver.hpp"
#include "../drivers/OledDriver.hpp"
#include "../drivers/PwmDriver.hpp"
#include "../drivers/ServoDriver.hpp"
#include "../tasks/ActionTask.hpp"
#include "../tasks/DisplayTask.hpp"
#include "../tasks/PetMotionController.hpp"
#include "../tasks/StatusTask.hpp"
#include "AppRuntime.hpp"
#include "PetSystem.hpp"

namespace
{
static Drivers::PwmDriver LegPwmDriver;
static Drivers::PwmDriver AuxPwmDriver;
static Drivers::ServoDriver LeftFrontLeg;
static Drivers::ServoDriver RightFrontLeg;
static Drivers::ServoDriver LeftRearLeg;
static Drivers::ServoDriver RightRearLeg;
static Drivers::ServoDriver TailServo;
static Drivers::LedDriver LedController;
static Drivers::AdcDriver BatteryAdc;
static Drivers::OledDriver Oled;
static Tasks::PetMotionController MotionController;
static PetSystem Pet;
static QueueHandle_t CommandQueue = nullptr;
static Tasks::ActionTask *ActionRunner = nullptr;
static Tasks::DisplayTask *DisplayRunner = nullptr;
static Tasks::StatusTask *StatusRunner = nullptr;

static void DelayMilliseconds(std::uint32_t milliseconds)
{
    while (milliseconds-- > 0U)
    {
        for (volatile std::uint32_t count = 0U; count < 8000U; ++count)
        {
            __asm volatile("nop");
        }
    }
}

static bool InitializeLegPwm()
{
    Drivers::PwmDriver::OutputConfig config;
    config.timer = TIM2;
    config.timerPeriph = RCC_APB1Periph_TIM2;
    config.gpioPort = GPIOA;
    config.gpioPeriph = RCC_APB2Periph_GPIOA;
    config.period = 19999U;
    config.prescaler = 71U;
    config.initialPulse = 1500U;

    config.channel = Drivers::PwmDriver::Channel1;
    config.gpioPin = GPIO_Pin_0;
    if (!LegPwmDriver.Initialize(config))
    {
        return false;
    }

    config.channel = Drivers::PwmDriver::Channel2;
    config.gpioPin = GPIO_Pin_1;
    if (!LegPwmDriver.Initialize(config))
    {
        return false;
    }

    config.channel = Drivers::PwmDriver::Channel3;
    config.gpioPin = GPIO_Pin_2;
    if (!LegPwmDriver.Initialize(config))
    {
        return false;
    }

    config.channel = Drivers::PwmDriver::Channel4;
    config.gpioPin = GPIO_Pin_3;
    return LegPwmDriver.Initialize(config);
}

static bool InitializeAuxPwm()
{
    Drivers::PwmDriver::OutputConfig config;
    config.timer = TIM3;
    config.timerPeriph = RCC_APB1Periph_TIM3;
    config.gpioPort = GPIOA;
    config.gpioPeriph = RCC_APB2Periph_GPIOA;
    config.period = 19999U;
    config.prescaler = 71U;

    config.channel = Drivers::PwmDriver::Channel1;
    config.gpioPin = GPIO_Pin_6;
    config.initialPulse = 1500U;
    if (!AuxPwmDriver.Initialize(config))
    {
        return false;
    }

    config.gpioPort = GPIOB;
    config.gpioPeriph = RCC_APB2Periph_GPIOB;
    config.channel = Drivers::PwmDriver::Channel3;
    config.gpioPin = GPIO_Pin_0;
    config.initialPulse = 0U;
    if (!AuxPwmDriver.Initialize(config))
    {
        return false;
    }

    config.channel = Drivers::PwmDriver::Channel4;
    config.gpioPin = GPIO_Pin_1;
    return AuxPwmDriver.Initialize(config);
}

static bool InitializeServos()
{
    Drivers::ServoDriver::Config config;
    config.minPulse = 500U;
    config.maxPulse = 2500U;
    config.minAngle = 0.0F;
    config.maxAngle = 180.0F;

    config.pwm = &LegPwmDriver;
    // 当前 1.2.1 板上左右腿的插接顺序与参考工程相反，这里按实际接线重映射。
    config.channel = Drivers::PwmDriver::Channel2;
    config.reverse = false;
    if (!LeftFrontLeg.Attach(config))
    {
        return false;
    }

    config.channel = Drivers::PwmDriver::Channel1;
    config.reverse = true;
    if (!RightFrontLeg.Attach(config))
    {
        return false;
    }

    config.channel = Drivers::PwmDriver::Channel4;
    config.reverse = false;
    if (!LeftRearLeg.Attach(config))
    {
        return false;
    }

    config.channel = Drivers::PwmDriver::Channel3;
    config.reverse = true;
    if (!RightRearLeg.Attach(config))
    {
        return false;
    }

    config.pwm = &AuxPwmDriver;
    config.channel = Drivers::PwmDriver::Channel1;
    config.reverse = false;
    if (!TailServo.Attach(config))
    {
        return false;
    }

    if (!MotionController.Attach(&LeftFrontLeg, &RightFrontLeg, &LeftRearLeg, &RightRearLeg, &TailServo)) {
        return false;
    }

    return Pet.AttachMotionController(&MotionController);
}

static bool InitializeLed()
{
    Drivers::LedDriver::Config config;
    config.Pwm = &AuxPwmDriver;
    config.LeftChannel = Drivers::PwmDriver::Channel3;
    config.RightChannel = Drivers::PwmDriver::Channel4;
    config.MaximumPulse = 19999U;
    return LedController.Attach(config);
}

static bool InitializeAdc()
{
    Drivers::AdcDriver::Config config;
    config.Instance = ADC1;
    config.AdcPeriph = RCC_APB2Periph_ADC1;
    config.Port = GPIOA;
    config.GpioPeriph = RCC_APB2Periph_GPIOA;
    config.Pin = GPIO_Pin_4;
    config.Channel = ADC_Channel_4;
    return BatteryAdc.Initialize(config);
}

static bool CreateTasks()
{
    static Tasks::ActionTask actionTask(&Pet, CommandQueue);
    static Tasks::DisplayTask displayTask(&Oled, &Pet);
    static Tasks::StatusTask statusTask(&BatteryAdc, &LedController, &Pet);

    ActionRunner = &actionTask;
    DisplayRunner = &displayTask;
    StatusRunner = &statusTask;

    if (xTaskCreate(Tasks::ActionTask::Run, "ActionTask", configMINIMAL_STACK_SIZE + 320U, ActionRunner, tskIDLE_PRIORITY + 3U, nullptr) != pdPASS)
    {
        return false;
    }

    if (xTaskCreate(Tasks::DisplayTask::Run, "DisplayTask", configMINIMAL_STACK_SIZE + 640U, DisplayRunner, tskIDLE_PRIORITY + 4U, nullptr) != pdPASS)
    {
        return false;
    }

    if (xTaskCreate(Tasks::StatusTask::Run, "StatusTask", configMINIMAL_STACK_SIZE + 256U, StatusRunner, tskIDLE_PRIORITY + 2U, nullptr) != pdPASS)
    {
        return false;
    }

    return true;
}

static void ResetAllServosToNeutral()
{
    constexpr float NeutralAngle = 90.0F;

    LeftFrontLeg.SetAngle(NeutralAngle);
    RightFrontLeg.SetAngle(NeutralAngle);
    LeftRearLeg.SetAngle(NeutralAngle);
    RightRearLeg.SetAngle(NeutralAngle);
    TailServo.SetAngle(NeutralAngle);
    DelayMilliseconds(300U);
}
}

extern "C" int AppRuntimeInitialize(void)
{
    if (!InitializeLegPwm() ||
        !InitializeAuxPwm() ||
        !InitializeServos() ||
        !InitializeLed() ||
        !InitializeAdc())
    {
        return 0;
    }

    CommandQueue = xQueueCreate(8U, sizeof(Tasks::ControlMessage));
    if (CommandQueue == nullptr)
    {
        return 0;
    }

    Pet.Initialize(Tasks::PetCommand::Stand, false);
    ResetAllServosToNeutral();

    const Tasks::ControlMessage startupMessage =
        Tasks::ControlMessage::ActionMessage(Tasks::PetCommand::Stand, false);
    if (xQueueSend(CommandQueue, &startupMessage, 0U) != pdPASS)
    {
        return 0;
    }

    if (!CreateTasks())
    {
        return 0;
    }

    return 1;
}

extern "C" void USART1_IRQHandler(void)
{
}

extern "C" void USART3_IRQHandler(void)
{
}
