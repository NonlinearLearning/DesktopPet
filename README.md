# DesktopPet

`DesktopPet` 是一个运行在 `STM32F103C8T6` 上的桌宠固件工程。项目使用 `FreeRTOS` 组织任务，驱动四足舵机、尾巴舵机、OLED、LED、电池采样与串口控制，并通过统一的 `PetSystem` 协调动作、表情与状态显示。

这个仓库当前重点是：

- 将表情切换逻辑从“动作内硬编码”收敛为统一的命令驱动系统
- 对齐参考工程的动作与表情行为

## 特性

- 基于 `PetSystem` 的统一状态快照与命令分发
- 基于 `PetMotionController` 的离散动作相位控制
- OLED 表情显示，使用参考工程位图资源
- 蓝牙与语音双输入协议
- 电池电量采样与充电状态显示
- LED 常亮 / 呼吸灯控制

## 硬件概览

- MCU: `STM32F103C8T6`
- RTOS: `FreeRTOS`
- 舵机:
  - 左前腿
  - 右前腿
  - 左后腿
  - 右后腿
  - 尾巴
- 显示: `OLED`
- 通信:
  - 蓝牙串口
  - 语音模块串口
- 传感:
  - 电池 ADC 采样

## 软件架构

系统核心不是让每个任务各自维护一套状态，而是：

1. 外部输入先被解析成 `ControlMessage`
2. `PetSystem` 决定命令何时立即生效，何时排队
3. `PetMotionController` 按动作相位驱动舵机
4. 动作完成后由 `PetSystem` 统一更新当前命令与表情
5. `DisplayTask`、`StatusTask` 只消费快照，不直接决定动作逻辑

这套结构的关键收益是：表情对齐命令，而不是绑定在某个单独动作函数里。

## 目录结构

```text
app/       应用运行时装配、统一状态系统
tasks/     FreeRTOS 任务、控制协议、动作控制器
drivers/   PWM/舵机/OLED/UART/ADC/LED 驱动
src/       启动文件、中断、main 入口
hal/       STM32F10x 标准外设库
lib/       CMSIS
docs/      系统文档
```

## 快速开始

### 1. 生成构建目录

```powershell
cmake -S . -B Build -G "MinGW Makefiles" `
  -DCMAKE_MAKE_PROGRAM=D:/SystemEnvironment/WINGW/bin/make.exe `
  -DCMAKE_C_COMPILER=C:/Users/shan/.eide/tools/gcc_arm/bin/arm-none-eabi-gcc.exe `
  -DCMAKE_CXX_COMPILER=C:/Users/shan/.eide/tools/gcc_arm/bin/arm-none-eabi-g++.exe `
  -DCMAKE_ASM_COMPILER=C:/Users/shan/.eide/tools/gcc_arm/bin/arm-none-eabi-gcc.exe
```

### 2. 编译

```powershell
cmake --build Build -- -j4
```

首次使用或删除 `Build` 目录后，必须先执行一次上面的 `cmake -S . -B Build ...`。

### 3. 常用目标

```powershell
cmake --build Build --target hex
cmake --build Build --target bin
cmake --build Build --target lst
cmake --build Build --target size
cmake --build Build --target objdump
cmake --build Build --target flash
```

## 运行行为

### 启动流程

- `src/main.c` 初始化板载状态灯
- `AppRuntimeInitialize()` 装配 PWM、舵机、ADC、OLED、任务与命令队列
- 系统以 `Stand` 命令启动
- 所有舵机先回中位
- FreeRTOS 调度器启动

### 命令处理

- 蓝牙和语音输入都先转换成 `ControlMessage`
- `ActionTask` 以 `20ms` 周期驱动 `PetSystem`
- 当动作控制器忙时，新动作类消息进入待执行队列
- 当前动作结束后，下一条待执行动作才会被应用

### 表情处理

- 表情不是直接绑定在某个动作函数内部
- `PetSystem` 根据当前命令映射到目标表情
- 当动作完成并回到 `Stand` 时，表情也随系统命令统一回切

## 支持的命令

当前协议覆盖以下能力：

- 姿态: `RelaxedGetDown`、`Sit`、`Stand`、`GetDown`
- 移动: `Forward`、`Backward`、`TurnLeft`、`TurnRight`
- 特技: `Swing`、`JumpForward`、`JumpBackward`、`Hello`、`Stretch`、`LegStretch`
- 开关: 尾巴、全灯、呼吸灯、电量叠加层
- 速度调节: 行走速度、摇摆速度

详细字节协议见 [docs/control-protocol.md](docs/control-protocol.md)。

## 文档导航

- [docs/architecture.md](docs/architecture.md): 系统总览与数据流
- [docs/runtime.md](docs/runtime.md): 启动装配与任务拓扑
- [docs/pet-system.md](docs/pet-system.md): `PetSystem` 的统一行为模型
- [docs/motion-system.md](docs/motion-system.md): 动作相位、重复策略与尾巴联动
- [docs/display-system.md](docs/display-system.md): OLED 表情与电量叠加层
- [docs/status-system.md](docs/status-system.md): 电池采样与 LED 行为
- [docs/control-protocol.md](docs/control-protocol.md): 蓝牙/语音控制协议

## 代码入口

- 应用装配入口: `app/AppRuntime.cpp`
- 统一状态系统: `app/PetSystem.hpp`
- 动作控制器: `tasks/PetMotionController.hpp`
- 动作任务: `tasks/ActionTask.hpp`
- 显示任务: `tasks/DisplayTask.hpp`
- 状态任务: `tasks/StatusTask.hpp`
- 协议解析: `tasks/ControlProtocol.hpp`

## 约束与注意事项

- `Build/` 是当前标准 CMake 构建目录
- C/C++ 混编较多，接口边界需要保持清晰，尤其是 `extern "C"`

## 参考

本文档组织方式参考了成熟嵌入式开源项目常见做法：先讲目标与架构，再给构建路径、代码导航、行为文档入口，而不是只保留零散命令。
