#include "scenes/game_scene.h"

#include "entities/enemies/melee_enemy.h"
#include "entities/enemies/ranged_enemy.h"
#include "systems/save_game_store.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>

GameScene::GameScene()
    : GameScene(SaveGameStore::getDefaultSavePath()) {
}

GameScene::GameScene(std::filesystem::path saveFilePath)
    : levelState_(LevelState::Preparing),
      inputBindings_{},
      playerController_(inputBindings_),
      gameWorld_{},
      saveFilePath_(std::move(saveFilePath)),
      damageTextElapsedTime_(0.0F),
      damageTextX_(0.0F),
      damageTextY_(0.0F),
      displayedDamage_(0.0F) {
    spawnLevelEnemies();
}

void GameScene::spawnLevelEnemies() {
    gameWorld_.clearEnemies();
    const Rectangle& ground = gameWorld_.getGroundPlatform();

    std::unique_ptr<MeleeEnemy> meleeEnemy = std::make_unique<MeleeEnemy>();
    meleeEnemy->setPosition(ground.x + ENEMY_EDGE_MARGIN, 0.0F);
    gameWorld_.addEnemy(std::move(meleeEnemy));

    std::unique_ptr<RangedEnemy> rangedEnemy = std::make_unique<RangedEnemy>();
    rangedEnemy->setPosition(
        ground.x + ground.width - RangedEnemy::HITBOX_WIDTH - ENEMY_EDGE_MARGIN,
        0.0F);
    gameWorld_.addEnemy(std::move(rangedEnemy));
}

bool GameScene::load() {
    bool loaded = playerSpriteRenderer_.load("assets/移动.png");
    if (!loaded) {
        const std::string executableRelativePath =
            std::string(GetApplicationDirectory()) + "assets/移动.png";
        loaded = playerSpriteRenderer_.load(executableRelativePath.c_str());
    }

    startLevel();
    return loaded;
}

bool GameScene::startLevel() {
    return levelState_.transitionTo(LevelState::InProgress);
}

bool GameScene::restartLevel() {
    const LevelState current = levelState_.getCurrentState();
    if (current != LevelState::Victory && current != LevelState::Defeat) {
        return false;
    }

    levelState_.transitionTo(LevelState::Preparing);
    gameWorld_.respawnPlayer();
    spawnLevelEnemies();
    return startLevel();
}

bool GameScene::isDefeated() const {
    return levelState_.getCurrentState() == LevelState::Defeat;
}

GameWorld& GameScene::getGameWorld() {
    return gameWorld_;
}

const GameWorld& GameScene::getGameWorld() const {
    return gameWorld_;
}

LevelState GameScene::getLevelState() const {
    return levelState_.getCurrentState();
}

const LevelStateMachine& GameScene::getLevelStateMachine() const {
    return levelState_;
}

void GameScene::update(float deltaTime) {
    const PlayerInputState input = playerController_.pollInput();
    updateWithInput(input, deltaTime);
}

void GameScene::updateWithInput(
    const PlayerInputState& input, float deltaTime) {
    updateTimer(damageTextElapsedTime_, deltaTime);
    // 准备阶段和胜负已定后不再推进世界模拟。
    if (levelState_.getCurrentState() != LevelState::InProgress) return;

    const GameWorldFrameResult result =
        gameWorld_.update(input, deltaTime);
    handleFrameResult(result);
}

// 处理本帧 Scene 视觉反馈，并根据关卡事件切换 LevelState。
void GameScene::handleFrameResult(const GameWorldFrameResult& result) {
    for (const GameEvent event : result.events) {
        if (event == GameEvent::LevelCompleted) {
            levelState_.transitionTo(LevelState::Victory);
        } else if (event == GameEvent::LevelFailed) {
            levelState_.transitionTo(LevelState::Defeat);
        }
    }
    if (result.damage.occurred) {
        showDamageText(
            result.damage.damage,
            result.damage.x,
            result.damage.y);
    }
}

void GameScene::draw(const UiText& text) const {
    ClearBackground(Color{24, 28, 38, 255});

    const Rectangle& ground = gameWorld_.getGroundPlatform();
    DrawRectangleRec(ground, Color{126, 91, 67, 255});
    gameWorld_.getPlatformSystem().draw(Color{126, 91, 67, 255});
    gameWorld_.getShadowManager().draw(ground.y, playerSpriteRenderer_);

    for (const std::unique_ptr<Enemy>& enemy : gameWorld_.getEnemies()) {
        // 死亡演出结束的敌人不再绘制。
        if (enemy && !enemy->isDead()) {
            characterRenderer_.drawEnemy(
                *enemy, ground.y, BLUE,
                enemy->getMeleeAttackRange());
            // 测试场景专用：显示距上次攻击的时间。
            characterRenderer_.drawEnemyDebugInfo(*enemy, ground.y);
        }
    }

    const Player& player = gameWorld_.getPlayer();
    characterRenderer_.drawPlayer(
        player, ground.y, playerSpriteRenderer_,
        player.getMeleeAttackRange(), player.getDefenseRange());
    if (const PlayerShadow* shadow = gameWorld_.getShadow()) {
        characterRenderer_.drawShadow(
            *shadow, ground.y,
            shadow->getMeleeAttackRange(), shadow->getDefenseRange());
    }

    gameWorld_.getProjectileSystem().draw();
    hudRenderer_.draw(DamageTextView{
        damageTextElapsedTime_ > 0.0F,
        displayedDamage_, damageTextX_, damageTextY_}, text);
}

SceneSaveResult GameScene::save() const {
    const Player& player = gameWorld_.getPlayer();
    SaveGameSnapshot snapshot;
    snapshot.sceneId = "game_scene";
    if (player.isAlive()) {
        snapshot.player.x = player.getX();
        snapshot.player.y = player.getY();
        snapshot.player.health = player.getHealth();
    } else {
        // 死亡后保存时写入复活后的状态，避免以后读档直接死亡。
        snapshot.player.x = gameWorld_.getPlayerSpawnX();
        snapshot.player.y = gameWorld_.getPlayerSpawnY();
        snapshot.player.health = Player::BASE_HEALTH;
    }
    snapshot.player.facingRight = player.isFacingRight();

    return SaveGameStore::save(snapshot, saveFilePath_)
        ? SceneSaveResult::Success
        : SceneSaveResult::Failed;
}

void GameScene::updateTimer(float& remainingTime, float deltaTime) {
    if (remainingTime <= 0.0F) return;
    remainingTime = std::max(0.0F, remainingTime - deltaTime);
}

void GameScene::showDamageText(
    float damage, float textX, float textY) {
    displayedDamage_ = damage;
    damageTextElapsedTime_ = DAMAGE_TEXT_LIFETIME;
    damageTextX_ = textX;
    damageTextY_ = textY;
}
