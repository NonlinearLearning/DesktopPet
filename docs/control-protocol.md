# 控制协议说明

控制协议在 `tasks/ControlProtocol.hpp` 中定义，负责把串口输入转换为统一的 `ControlMessage`。

## 两类输入源

### 蓝牙输入

蓝牙支持两套命令：

- 直观字符命令
- 参考工程字节码命令

#### 字符命令

- `W/S/A/D`: 前进 / 后退 / 左转 / 右转
- `T`: 尾巴开关
- `X`: 站立

这些移动字符命令默认带 `ContinuousMotion = true`。

### 语音输入

语音只走参考工程字节码，不走字符命令。

语音识别成功后：

- 更新最近一次接收字节
- 标记本次是否匹配命令
- 将结果投递到动作队列

## 参考命令码

当前命令码包括：

- `0x29` `RelaxedGetDown`
- `0x30` `Sit`
- `0x31` `Stand`
- `0x32` `GetDown`
- `0x33` `Forward`
- `0x34` `Backward`
- `0x35` `TurnLeft`
- `0x36` `TurnRight`
- `0x37` `Swing`
- `0x38` 调整移动速度
- `0x39` 调整摇摆速度
- `0x40` 尾巴开关
- `0x41` `JumpForward`
- `0x42` `JumpBackward`
- `0x43` `Hello`
- `0x44` 全灯开
- `0x45` 全灯关
- `0x46` 呼吸灯开
- `0x47` 呼吸灯关
- `0x48` `Stretch`
- `0x49` `LegStretch`
- `0x50` 电量叠加层开关

## 协议输出

无论输入来自蓝牙还是语音，最终输出都是统一的 `ControlMessage`。这让系统上层不需要关心消息来源，只需要关心命令语义。
