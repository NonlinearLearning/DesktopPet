# 系统架构总览

`DesktopPet` 采用“统一状态系统 + 多任务消费”的结构。

核心原则有两条：

1. 动作、表情、调试状态都汇总到一个统一快照里
2. 任务只负责自己的执行职责，不各自维护独立真相源

## 核心对象

### `PetSystem`

`PetSystem` 是系统中心，负责：

- 保存当前桌宠快照 `PetSnapshot`
- 接收解析后的控制消息 `ControlMessage`
- 决定消息立即执行还是进入待执行队列
- 驱动 `PetMotionController`
- 在动作完成时统一更新当前命令和表情

### `PetMotionController`

`PetMotionController` 只关心运动学执行：

- 根据当前命令选择动作相位序列
- 在每个周期推进动作阶段
- 维护重复次数、是否忙碌、尾巴摆动
- 在动作结束时回到 `Stand`

它不直接决定系统级显示策略，只返回“动作是否完成”。

### 各任务

- `ActionTask`: 驱动命令分发与动作推进
- `DisplayTask`: 读取快照并刷新 OLED
- `StatusTask`: 更新电池与 LED 状态
- `BluetoothTask`: 解析蓝牙字节流
- `VoiceTask`: 解析语音字节流并记录调试统计

## 数据流

```text
Bluetooth / Voice
        |
        v
ControlProtocol
        |
        v
 ControlMessage
        |
        v
    PetSystem <----> PetMotionController
        |
        +----> DisplayTask
        |
        +----> StatusTask
```

## 为什么这样设计

旧式写法常见问题是：

- 动作函数里顺便改表情
- 表情和动作结束时机分散在多个任务里
- 显示逻辑和控制逻辑互相穿透

当前结构把这些关系收束为：

- 指令决定目标行为
- `PetSystem` 决定何时切换命令
- 动作完成事件通过 `PetMotionController -> PetSystem` 闭环
- 表情始终从当前命令推导

这让系统更容易对齐参考工程行为，也更容易继续扩展新动作。
