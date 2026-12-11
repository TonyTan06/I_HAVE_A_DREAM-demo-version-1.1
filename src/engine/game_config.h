#pragma once

namespace GameConfig {

inline constexpr int WINDOW_WIDTH = 1200;
inline constexpr int WINDOW_HEIGHT = 450;
inline constexpr int TARGET_FPS = 60;
inline constexpr char WINDOW_TITLE[] = "I HAVE A DREAM";
// 第一次启动（还没有 settings.json）时使用的语言，对应 lang/<code>.json。
// 玩家在设置页切换语言后，以 settings.json 里的为准。
inline constexpr char DEFAULT_LANGUAGE[] = "zh";

} // namespace GameConfig
