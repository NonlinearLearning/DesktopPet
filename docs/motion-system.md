# 动作系统说明

动作系统由 `tasks/PetMotionController.hpp` 实现。

## 设计方式

每个动作都被建模为一组离散相位 `PetMotionPhase`：

- 四条腿的目标角度
- 尾巴角度
- 该相位保持时长

控制器每个周期推进相位，当当前相位时间满足后进入下一相位。

## 支持的动作

- `RelaxedGetDown`
- `Sit`
- `Stand`
- `GetDown`
- `Forward`
- `Backward`
- `TurnLeft`
- `TurnRight`
- `Swing`
- `JumpForward`
- `JumpBackward`
- `Hello`
- `Stretch`
- `LegStretch`

## 重复策略

不同动作的默认重复次数不同：

- 行走: `2`
- 转向: `4`
- 摇摆: `3`
- 打招呼: `4`

若命令带有 `ContinuousMotion`，部分动作可连续循环，直到系统切换到新命令。

## 自动完成规则

当动作达到重复上限，或动作属于一次性动作时，控制器会：

1. 将当前命令重置为 `Stand`
2. 清除忙碌标志
3. 立即应用站立姿态
4. 向上层返回“动作已完成”

然后 `PetSystem` 会据此更新快照和表情。

## 尾巴行为

尾巴不是完全静态资源：

- 常规动作执行期间，尾巴可以跟随当前尾巴角度
- 当 `TailEnabled` 打开时，控制器会在更新周期内持续摆尾

因此尾巴行为属于动作控制器内部节拍的一部分，而不是显示层逻辑。

## 速度参数

动作相位的保持时间会受快照中的速度参数影响：

- `MoveDelayMilliseconds`
- `SwingDelayMilliseconds`

这两个值由 `PetSystem` 响应控制命令进行调整，再在动作控制器里真正生效。
