set(FREERTOS_KERNEL_DIR
    "${CMAKE_CURRENT_LIST_DIR}/../FreeRTOS-KernelV11.3.0"
    CACHE PATH "本地 FreeRTOS-Kernel 源码目录")

set(FREERTOS_PORT_DIR "${FREERTOS_KERNEL_DIR}/portable/GCC/ARM_CM3")
set(FREERTOS_HEAP_DIR "${FREERTOS_KERNEL_DIR}/portable/MemMang")

add_library(freertos_kernel STATIC
    "${FREERTOS_KERNEL_DIR}/tasks.c"
    "${FREERTOS_KERNEL_DIR}/queue.c"
    "${FREERTOS_KERNEL_DIR}/list.c"
    "${FREERTOS_KERNEL_DIR}/timers.c"
    "${FREERTOS_KERNEL_DIR}/event_groups.c"
    "${FREERTOS_KERNEL_DIR}/stream_buffer.c"
    "${FREERTOS_PORT_DIR}/port.c"
    "${FREERTOS_HEAP_DIR}/heap_4.c"
    "${CMAKE_CURRENT_LIST_DIR}/freertos_port_adapter.c"
)

target_include_directories(freertos_kernel PUBLIC
    "${FREERTOS_KERNEL_DIR}/include"
    "${FREERTOS_PORT_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/../../src"
    "${CMAKE_CURRENT_LIST_DIR}/../../lib/cmsis"
    "${CMAKE_CURRENT_LIST_DIR}/../../hal/STM32F10x_StdPeriph_Driver"
    "${CMAKE_CURRENT_LIST_DIR}/../../hal/STM32F10x_StdPeriph_Driver/inc"
    "${CMAKE_CURRENT_LIST_DIR}/../../hal/STM32F10x_StdPeriph_Driver/src"
)

target_compile_definitions(freertos_kernel PUBLIC
    projCOVERAGE_TEST=0
    USE_STDPERIPH_DRIVER
    STM32F10X_MD
)

target_compile_options(freertos_kernel PRIVATE
    -mcpu=cortex-m3
    -mthumb
    -ffreestanding
    -fdata-sections
    -ffunction-sections
    -Wall
)

target_link_options(freertos_kernel INTERFACE
    -mcpu=cortex-m3
    -mthumb
)

# 在应用层 CMakeLists.txt 中这样接入：
#   add_subdirectory(Transplant/freertos)
#   target_link_libraries(${PROJECT_NAME} PRIVATE freertos_kernel)
#   target_include_directories(${PROJECT_NAME} PRIVATE ${PROJECT_SRC_DIR})
#
# 应用层还需要：
#   1. 在 stm32f10x_it.c 中把 SVC/PendSV/SysTick 转给 FreeRTOS
#   2. 如果启用了对应选项，提供 vApplicationMallocFailedHook / vApplicationStackOverflowHook
