#pragma once

// MovementState 描述实体在竖直方向上的运动阶段，可与动作状态同时存在。
// 它由物理更新每帧推导，没有转换规则，也不发送状态变化事件。
enum class MovementState {
    Grounded, // 站在地面或平台上
    Rising,   // 在空中上升（竖直速度大于 0）
    Falling   // 在空中下落（竖直速度小于或等于 0）
};
