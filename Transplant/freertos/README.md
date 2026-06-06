# STM32F103C8T6 的 FreeRTOS 移植目录

这个目录把 `STM32F103C8T6 + GCC + CMake` 相关的移植配置与上游
`FreeRTOS-KernelV11.3.0` 源码树分开管理。

## 包含内容

- `FreeRTOSConfig.h`：适用于 Cortex-M3 的基础内核配置。
- `CMakeLists.txt`：把所需的 FreeRTOS 内核源码编译成 `freertos_kernel` 库。
- `freertos_port_adapter.c/.h`：把 STM32 的异常入口与 FreeRTOS port 层解耦。

## 预期目录结构

```text
Transplant/
  FreeRTOS-KernelV11.3.0/
  freertos/
    CMakeLists.txt
    FreeRTOSConfig.h
```

## 集成到主工程

在主工程根目录的 `CMakeLists.txt` 中加入：

```cmake
add_subdirectory(Transplant/freertos)
target_link_libraries(${PROJECT_NAME} PRIVATE freertos_kernel)
target_include_directories(${PROJECT_NAME} PRIVATE ${PROJECT_SRC_DIR})
```

当前工程已经完成这一步，主工程根目录下的 `CMakeLists.txt` 已经接入了
`Transplant/freertos`。

## 必要的中断改动

`src/stm32f10x_it.c` 需要把下面这些处理函数转给适配层：

- `SVC_Handler`
- `PendSV_Handler`
- `SysTick_Handler`

常见写法：

```c
#include "freertos_port_adapter.h"

void SVC_Handler(void)
{
    freertos_svc_handler();
}

void PendSV_Handler(void)
{
    freertos_pendsv_handler();
}

void SysTick_Handler(void)
{
    freertos_systick_handler();
}
```

## 说明

- 当前堆大小设为 `8 KB`，对 `STM32F103C8T6` 来说是偏保守的初始值。
- 默认使用 `heap_4.c` 作为堆分配实现。
- 当前启用了 `timers.c`、`event_groups.c` 和 `stream_buffer.c`；
  如果你不需要这些功能，可以从 `freertos/CMakeLists.txt` 里删掉。
- 当前工程通过一个很薄的适配层把 `stm32f10x_it.c` 和 FreeRTOS port 层连接起来，
  没有把整个中断文件搬进移植目录。
