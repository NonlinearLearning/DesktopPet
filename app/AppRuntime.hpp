/**
 * @file AppRuntime.hpp
 * @brief 应用运行时入口声明。
 */
#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 初始化应用并启动调度前的所有对象装配。
 *
 * 该函数负责完成：
 * - PWM 初始化
 * - 舵机对象绑定
 * - 蓝牙串口初始化
 * - FreeRTOS 队列与任务创建
 *
 * @return 成功返回 1，失败返回 0。
 */
int AppRuntimeInitialize(void);

#ifdef __cplusplus
}
#endif
