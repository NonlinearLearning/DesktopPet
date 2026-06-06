# 显示系统说明

显示系统由 `tasks/DisplayTask.hpp` 和 `drivers/OledDriver.hpp` 组成。

## 刷新模式

`DisplayTask` 每 `100ms` 刷新一次 OLED。

刷新流程：

1. 从 `PetSystem` 读取快照
2. 根据 `Expression` 选择位图
3. 清屏
4. 绘制全屏表情
5. 视情况叠加电量信息
6. `Update()` 刷到屏幕

## 表情来源

当前表情位图来自 `drivers/OLED_Data.c/.h`。

系统支持的表情包括：

- `Sleep`
- `Alert`
- `Happy`
- `Mania`
- `VeryHappy`
- `Eyes`
- `Hello`

## 表情切换原则

显示任务本身不决定“什么时候该笑、什么时候该睡”。

它只负责：

- 读取 `PetSnapshot.Expression`
- 将其映射为位图

真正的切换时机由 `PetSystem` 和动作完成状态决定。

这保证了显示层是纯消费方，不和动作逻辑缠在一起。

## 电量叠加层

当 `BatteryOverlayEnabled` 为真时：

- 左上角显示 `P:`
- 充电中显示 `CHG`
- 非充电时显示当前电量数值

这层信息不会替换表情，只是叠加在位图上方。
