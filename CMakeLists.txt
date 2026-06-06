cmake_minimum_required(VERSION 3.10)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

project(DesktopPet C CXX ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_LINK_EXECUTABLE
    "<CMAKE_C_COMPILER> <CMAKE_C_LINK_FLAGS> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>")
set(CMAKE_CXX_LINK_EXECUTABLE
    "<CMAKE_CXX_COMPILER> <CMAKE_CXX_LINK_FLAGS> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>")
set(CMAKE_C_STANDARD_LIBRARIES "")
set(CMAKE_CXX_STANDARD_LIBRARIES "")

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXECUTABLE_SUFFIX ".elf")

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)

set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(PROJECT_SRC_DIR ${PROJECT_ROOT}/src)
set(PROJECT_DRIVERS_DIR ${PROJECT_ROOT}/drivers)
set(PROJECT_TASKS_DIR ${PROJECT_ROOT}/tasks)
set(PROJECT_APP_DIR ${PROJECT_ROOT}/app)
set(PROJECT_HAL_DIR ${PROJECT_ROOT}/hal)
set(STDPERIPH_DIR ${PROJECT_HAL_DIR}/STM32F10x_StdPeriph_Driver)
set(STDPERIPH_SRC_DIR ${STDPERIPH_DIR}/src)
set(STDPERIPH_INC_DIR ${STDPERIPH_DIR}/inc)
set(LINKER_SCRIPT ${PROJECT_ROOT}/stm32f1x_64KB_flash.ld)

if(NOT CMAKE_C_COMPILER MATCHES "arm-none-eabi")
    message(FATAL_ERROR "This target must be built with an arm-none-eabi toolchain for STM32F103.")
endif()

find_program(CMAKE_SIZE arm-none-eabi-size)
find_program(CMAKE_OBJCOPY arm-none-eabi-objcopy)
find_program(CMAKE_OBJDUMP arm-none-eabi-objdump)
find_program(STM32_PROGRAMMER_CLI STM32_Programmer_CLI)

set(STM32_PROGRAMMER_CLI_EIDE_FALLBACK
    "C:/Users/shan/.eide/tools/st_cube_programer/bin/STM32_Programmer_CLI.exe")

if(NOT CMAKE_SIZE)
    get_filename_component(ARM_GCC_BIN_DIR "${CMAKE_C_COMPILER}" DIRECTORY)
    find_program(CMAKE_SIZE arm-none-eabi-size HINTS "${ARM_GCC_BIN_DIR}" NO_DEFAULT_PATH)
endif()

if(NOT CMAKE_OBJCOPY)
    get_filename_component(ARM_GCC_BIN_DIR "${CMAKE_C_COMPILER}" DIRECTORY)
    find_program(CMAKE_OBJCOPY arm-none-eabi-objcopy HINTS "${ARM_GCC_BIN_DIR}" NO_DEFAULT_PATH)
endif()

if(NOT CMAKE_OBJDUMP)
    get_filename_component(ARM_GCC_BIN_DIR "${CMAKE_C_COMPILER}" DIRECTORY)
    find_program(CMAKE_OBJDUMP arm-none-eabi-objdump HINTS "${ARM_GCC_BIN_DIR}" NO_DEFAULT_PATH)
endif()

if(NOT STM32_PROGRAMMER_CLI AND EXISTS "${STM32_PROGRAMMER_CLI_EIDE_FALLBACK}")
    set(STM32_PROGRAMMER_CLI "${STM32_PROGRAMMER_CLI_EIDE_FALLBACK}")
endif()

if(NOT CMAKE_SIZE)
    message(FATAL_ERROR "arm-none-eabi-size was not found in PATH.")
endif()

if(NOT CMAKE_OBJCOPY)
    message(FATAL_ERROR "arm-none-eabi-objcopy was not found in PATH.")
endif()

if(NOT CMAKE_OBJDUMP)
    message(FATAL_ERROR "arm-none-eabi-objdump was not found in PATH.")
endif()

file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SRC_DIR}/*.c"
    "${PROJECT_SRC_DIR}/*.cpp"
    "${PROJECT_SRC_DIR}/*.s"
    "${PROJECT_SRC_DIR}/*.S"
    "${PROJECT_DRIVERS_DIR}/*.c"
    "${PROJECT_DRIVERS_DIR}/*.cpp"
    "${PROJECT_DRIVERS_DIR}/*.s"
    "${PROJECT_DRIVERS_DIR}/*.S"
    "${PROJECT_TASKS_DIR}/*.c"
    "${PROJECT_TASKS_DIR}/*.cpp"
    "${PROJECT_TASKS_DIR}/*.s"
    "${PROJECT_TASKS_DIR}/*.S"
    "${PROJECT_APP_DIR}/*.c"
    "${PROJECT_APP_DIR}/*.cpp"
    "${PROJECT_APP_DIR}/*.s"
    "${PROJECT_APP_DIR}/*.S"
    "${PROJECT_HAL_DIR}/*.c"
    "${PROJECT_HAL_DIR}/*.cpp"
    "${PROJECT_HAL_DIR}/*.s"
    "${PROJECT_HAL_DIR}/*.S"
)

set(EXCLUDED_SOURCES
    "${STDPERIPH_SRC_DIR}/stm32f10x_bkp.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_can.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_cec.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_crc.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_dac.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_dbgmcu.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_dma.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_flash.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_fsmc.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_i2c.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_iwdg.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_pwr.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_rtc.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_sdio.c"
    "${STDPERIPH_SRC_DIR}/stm32f10x_wwdg.c"
)

list(REMOVE_ITEM PROJECT_SOURCES ${EXCLUDED_SOURCES})

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${PROJECT_SRC_DIR}
    ${PROJECT_DRIVERS_DIR}
    ${PROJECT_TASKS_DIR}
    ${PROJECT_APP_DIR}
    ${PROJECT_ROOT}/Transplant/freertos
    ${PROJECT_ROOT}/Transplant/FreeRTOS-KernelV11.3.0/include
    ${PROJECT_ROOT}/Transplant/FreeRTOS-KernelV11.3.0/portable/GCC/ARM_CM3
    ${PROJECT_ROOT}/lib/cmsis
    ${STDPERIPH_DIR}
    ${STDPERIPH_INC_DIR}
    ${STDPERIPH_SRC_DIR}
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    USE_STDPERIPH_DRIVER
    STM32F10X_MD
)

target_compile_options(${PROJECT_NAME} PRIVATE
    -mcpu=cortex-m3
    -mthumb
    -ffreestanding
    -fdata-sections
    -ffunction-sections
    -Wall
    $<$<CONFIG:Debug>:-Og>
    $<$<CONFIG:Debug>:-g>
    $<$<CONFIG:Release>:-O2>
    $<$<CONFIG:Release>:-DNDEBUG>
    $<$<CONFIG:RelWithDebInfo>:-O2>
    $<$<CONFIG:RelWithDebInfo>:-g>
    $<$<CONFIG:RelWithDebInfo>:-DNDEBUG>
    $<$<CONFIG:MinSizeRel>:-Os>
    $<$<CONFIG:MinSizeRel>:-DNDEBUG>
    $<$<COMPILE_LANGUAGE:CXX>:-include${PROJECT_ROOT}/CppRuntimeGuard.hpp>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>
)

target_link_options(${PROJECT_NAME} PRIVATE
    -mcpu=cortex-m3
    -mthumb
    --specs=nosys.specs
    --specs=nano.specs
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_BINARY_DIR}/${PROJECT_NAME}.map
    -T${LINKER_SCRIPT}
)

target_link_libraries(${PROJECT_NAME} PRIVATE m)

add_subdirectory(Transplant/freertos)
target_link_libraries(${PROJECT_NAME} PRIVATE freertos_kernel)

set(HEX_FILE ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.hex)
set(BIN_FILE ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.bin)
set(LST_FILE ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.lst)

add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${HEX_FILE}
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${BIN_FILE}
    COMMAND ${CMAKE_OBJDUMP} -h -S $<TARGET_FILE:${PROJECT_NAME}> > ${LST_FILE}
    COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${PROJECT_NAME}>
    BYPRODUCTS
        ${HEX_FILE}
        ${BIN_FILE}
        ${LST_FILE}
    COMMENT "Generating hex/bin/listing files and printing image size"
)

add_custom_target(hex ALL DEPENDS ${HEX_FILE})
add_custom_target(bin ALL DEPENDS ${BIN_FILE})
add_custom_target(lst ALL DEPENDS ${LST_FILE})

add_custom_target(size
    COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${PROJECT_NAME}>
    DEPENDS ${PROJECT_NAME}
    COMMENT "Printing image size"
)

add_custom_target(objdump
    COMMAND ${CMAKE_OBJDUMP} -h -S $<TARGET_FILE:${PROJECT_NAME}> > ${LST_FILE}
    DEPENDS ${PROJECT_NAME}
    COMMENT "Generating disassembly listing"
)

if(STM32_PROGRAMMER_CLI)
    add_custom_target(flash
        COMMAND ${STM32_PROGRAMMER_CLI}
            -c port=SWD freq=4000
            -w ${HEX_FILE}
            -v
            -rst
        DEPENDS ${PROJECT_NAME}
        COMMENT "Flashing ${HEX_FILE} to STM32F103C8T6 via STM32_Programmer_CLI"
    )
else()
    add_custom_target(flash
        COMMAND ${CMAKE_COMMAND} -E echo "STM32_Programmer_CLI not found, flash target is unavailable."
        DEPENDS ${PROJECT_NAME}
    )
endif()
