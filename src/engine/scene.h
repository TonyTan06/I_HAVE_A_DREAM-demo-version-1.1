#pragma once

class UiText;

enum class SceneSaveResult {
    Success,
    Failed,
    Unsupported
};

// GameEngine 只依赖这个通用接口，不需要知道当前运行的是游戏、菜单或结算场景。
class Scene {
public:
    virtual ~Scene() = default;

    // 需要 GPU/窗口上下文的资源在 GameEngine 创建窗口后加载。
    virtual bool load() = 0;
    virtual void update(float deltaTime) = 0;
    // UI 文字（HUD 等）通过 text 按语言 key 绘制。
    virtual void draw(const UiText& text) const = 0;
    // 支持存档的场景覆写此函数；默认明确返回“不支持”。
    virtual SceneSaveResult save() const {
        return SceneSaveResult::Unsupported;
    }
    // 场景处于失败状态（例如主角死亡演出结束）时返回 true，GameEngine 据此显示死亡页面。
    virtual bool isDefeated() const {
        return false;
    }
    // 从失败状态重开；不支持重开的场景返回 false。
    virtual bool restartLevel() {
        return false;
    }
};
