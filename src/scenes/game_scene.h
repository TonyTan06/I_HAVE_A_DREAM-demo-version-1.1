#pragma once

#include "engine/scene.h"
#include "input/player_controller.h"
#include "rendering/character_renderer.h"
#include "rendering/hud_renderer.h"
#include "rendering/player_sprite_renderer.h"
#include "scenes/level_state.h"
#include "world/game_world.h"

#include <filesystem>

class GameScene final : public Scene {
public:
    GameScene();
    explicit GameScene(std::filesystem::path saveFilePath);

    // 加载资源后开始关卡；素材加载失败时也会开始，只是缺少贴图。
    bool load() override;
    // Preparing -> InProgress；测试可在不打开窗口的情况下直接调用。
    bool startLevel();
    // 关卡结束（Victory / Defeat）后重开：Preparing -> 复活玩家 -> InProgress。
    // 失败时玩家必须已经完成死亡演出；关卡未结束时返回 false。
    bool restartLevel() override;
    bool isDefeated() const override;
    void update(float deltaTime) override;
    void updateWithInput(const PlayerInputState& input, float deltaTime);
    void draw(const UiText& text) const override;
    SceneSaveResult save() const override;

    LevelState getLevelState() const;
    // 供测试和调试直接查看或布置世界中的实体。
    GameWorld& getGameWorld();
    const GameWorld& getGameWorld() const;
    // 供 HUD、音效等订阅关卡状态变化，但不能通过返回值切换状态。
    const LevelStateMachine& getLevelStateMachine() const;

private:
    LevelStateMachine levelState_;
    InputBindings inputBindings_;
    PlayerController playerController_;
    GameWorld gameWorld_;
    PlayerSpriteRenderer playerSpriteRenderer_;
    CharacterRenderer characterRenderer_;
    HudRenderer hudRenderer_;
    std::filesystem::path saveFilePath_;

    float damageTextElapsedTime_;
    float damageTextX_;
    float damageTextY_;
    float displayedDamage_;

    static constexpr float DAMAGE_TEXT_LIFETIME = 1.0F;

    // 测试场景的敌人布置：左边一个近战敌人，右边一个远程敌人。开局和重开时调用。
    void spawnLevelEnemies();
    static constexpr float ENEMY_EDGE_MARGIN = 20.0F; // 敌人离场景左右边缘的距离

    static void updateTimer(float& remainingTime, float deltaTime);
    void handleFrameResult(const GameWorldFrameResult& result);
    void showDamageText(float damage, float textX, float textY);
};
