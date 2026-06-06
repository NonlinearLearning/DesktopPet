# PetSystem 行为说明

`PetSystem` 是本项目最关键的抽象。它把“动作、表情、状态、排队关系”统一成一个系统，而不是散落在多个任务之间。

## 它管理什么

`PetSystem` 内部维护 `PetSnapshot`，主要字段包括：

- 当前动作命令 `ActiveCommand`
- 当前表情 `Expression`
- 行走/摇摆速度参数
- 电池原始值、计算值、充电状态
- 尾巴开关、灯效开关、电量叠加层开关
- 语音调试信息
- 系统是否忙、待执行动作数量、入队失败次数

## 命令分发规则

`Dispatch()` 接收到 `ControlMessage` 后，会先判断这是不是“影响动作执行时机”的消息。

### 需要排队的消息

- `SetAction`
- `ToggleTail`
- `AdjustMoveSpeed`
- `AdjustSwingSpeed`

如果此时系统忙，或者已经有待执行动作，这些消息会进入待执行队列。

### 立即生效的消息

- 全灯开关
- 呼吸灯开关
- 电量叠加层开关

这些消息不会阻塞动作系统。

## 动作与表情的关系

表情不是单独调度的任务状态，而是由命令映射得到：

- `RelaxedGetDown -> Sleep`
- `Sit / GetDown -> Alert`
- `Stand -> Eyes`
- `Forward / Backward / Turn / Jump -> Happy`
- `Swing -> VeryHappy`
- `Hello / Stretch / LegStretch -> Hello`

这意味着：

- 指令一旦切换，目标表情也被切换
- 动作完成并回到 `Stand` 后，表情也随之回到 `Eyes`

## 队列语义

`PetSystem` 自带一个固定容量待执行队列。

### 合并策略

如果新消息和队尾消息完全相同，就不重复插入，只增加重复计数。

这样可以减少：

- 连续相同命令造成的无意义堆积
- 高频串口输入对系统的压力

### 忙碌判定

系统忙碌条件：

- `PetMotionController::IsBusy() == true`
- 或仍有待执行动作

这个状态会写回快照，供显示和调试使用。

## Tick 行为

`Tick(elapsedMs)` 每个周期做三件事：

1. 推进动作控制器
2. 若动作刚好完成，则把快照更新到当前命令和表情
3. 如果动作已空闲，则取出下一条排队动作并应用

这就是“动作完成后通知表情切换”的统一实现方式，只不过这里不是显式任务互发通知，而是系统中心闭环。
