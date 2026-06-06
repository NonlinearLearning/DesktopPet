# 运行时与任务拓扑

## 启动入口

系统从 `src/main.c` 启动：

1. 初始化板载状态灯
2. 调用 `AppRuntimeInitialize()`
3. 若初始化失败，进入 LED 闪烁死循环
4. 若初始化成功，启动 `FreeRTOS` 调度器

## `AppRuntimeInitialize()` 做了什么

`app/AppRuntime.cpp` 负责把所有驱动和任务装起来：

- 初始化腿部 PWM 和辅助 PWM
- 绑定五个舵机对象
- 将实际接线映射到逻辑腿位
- 绑定 LED 驱动
- 初始化电池 ADC
- 创建命令队列
- 初始化 `PetSystem`
- 将舵机回中
- 发送启动命令 `Stand`
- 创建各任务

## 当前任务

### `ActionTask`

- 周期: `20ms`
- 职责:
  - 从命令队列取出所有待处理消息
  - 调用 `PetSystem::Dispatch()`
  - 调用 `PetSystem::Tick(20)`

它是系统动作状态推进的时钟源。

### `DisplayTask`

- 周期: `100ms`
- 职责:
  - 读取 `PetSnapshot`
  - 选择对应表情位图
  - 刷新 OLED
  - 可选叠加电量信息

### `StatusTask`

- 周期: `20ms`
- 职责:
  - 读取 ADC 电量原始值
  - 计算平均电量与充电状态
  - 更新 `PetSystem` 的电池字段
  - 根据快照更新 LED

### `BluetoothTask`

- 周期: `10ms`
- 职责:
  - 读取蓝牙串口字节
  - 解析为 `ControlMessage`
  - 投递到命令队列

### `VoiceTask`

- 周期: `10ms`
- 职责:
  - 读取语音模块字节
  - 解析为 `ControlMessage`
  - 更新最近字节和调试计数
  - 投递识别成功的消息

## 调度关系

`ActionTask` 是控制核心，其它任务更像输入与输出外设：

- 输入任务不直接操控舵机
- 输出任务不直接判断动作
- 所有状态都绕经 `PetSystem`

这让系统具备更清晰的职责边界。
