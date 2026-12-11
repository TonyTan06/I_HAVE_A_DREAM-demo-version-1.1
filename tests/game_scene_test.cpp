#include "scenes/game_scene.h"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace {

std::filesystem::path makeSavePath(const std::string& scenario) {
    const auto uniqueSuffix =
        std::chrono::steady_clock::now().time_since_epoch().count();
    return std::filesystem::temp_directory_path() /
        ("i_have_a_dream_" + scenario + "_" +
         std::to_string(uniqueSuffix) + ".sav");
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) return {};
    return std::string{
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()};
}

float readFloatField(const std::string& contents, const std::string& field) {
    const std::string prefix = field + "=";
    const std::size_t valueStart = contents.find(prefix);
    if (valueStart == std::string::npos) {
        return std::numeric_limits<float>::quiet_NaN();
    }
    const std::size_t lineEnd = contents.find('\n', valueStart);
    return std::stof(contents.substr(
        valueStart + prefix.size(), lineEnd - valueStart - prefix.size()));
}

void removeSaveFile(const std::filesystem::path& path) {
    std::error_code removeError;
    std::filesystem::remove(path, removeError);
}

} // namespace

TEST(GameSceneTest, CanBeCreatedWithoutOpeningAWindow) {
    GameScene scene;

    SUCCEED();
}

TEST(GameSceneTest, SavesPlayerProgressToAnInjectedPath) {
    const std::filesystem::path savePath = makeSavePath("scene_save_test");
    GameScene scene(savePath);

    ASSERT_EQ(scene.save(), SceneSaveResult::Success);

    const std::string contents = readFile(savePath);
    ASSERT_FALSE(contents.empty());
    EXPECT_NE(contents.find("scene_id=\"game_scene\"\n"), std::string::npos);
    EXPECT_NE(contents.find("player_x=140\n"), std::string::npos);
    EXPECT_NE(contents.find("player_level=1\n"), std::string::npos);
    EXPECT_NE(contents.find("player_experience=0\n"), std::string::npos);
    EXPECT_NE(contents.find("player_gold=0\n"), std::string::npos);

    removeSaveFile(savePath);
}

TEST(GameSceneTest, InjectedJumpEntersPhysicsDuringTheSameFrame) {
    const std::filesystem::path savePath = makeSavePath("jump_update_test");
    GameScene scene(savePath);
    ASSERT_TRUE(scene.startLevel());
    PlayerInputState input;
    input.jumpPressed = true;

    scene.updateWithInput(input, 0.1F);
    ASSERT_EQ(scene.save(), SceneSaveResult::Success);

    const std::string contents = readFile(savePath);
    ASSERT_FALSE(contents.empty());
    EXPECT_NEAR(readFloatField(contents, "player_y"), 26.2F, 0.001F);

    removeSaveFile(savePath);
}

TEST(GameSceneTest, PlayerMovementIsClampedDuringTheSameFrame) {
    const std::filesystem::path savePath = makeSavePath("clamp_update_test");
    GameScene scene(savePath);
    // 只测边界限制；移走敌人，避免主角走到最左边时被近战敌人砍死。
    scene.getGameWorld().clearEnemies();
    ASSERT_TRUE(scene.startLevel());
    PlayerInputState input;
    input.moveLeftHeld = true;

    scene.updateWithInput(input, 1.0F);
    ASSERT_EQ(scene.save(), SceneSaveResult::Success);

    const std::string contents = readFile(savePath);
    ASSERT_FALSE(contents.empty());
    EXPECT_FLOAT_EQ(readFloatField(contents, "player_x"), 0.0F);

    removeSaveFile(savePath);
}

TEST(GameSceneTest, StartsInPreparingAndDoesNotAdvanceTheWorld) {
    const std::filesystem::path savePath = makeSavePath("preparing_test");
    GameScene scene(savePath);
    PlayerInputState input;
    input.moveLeftHeld = true;

    EXPECT_EQ(scene.getLevelState(), LevelState::Preparing);
    scene.updateWithInput(input, 1.0F);
    ASSERT_EQ(scene.save(), SceneSaveResult::Success);

    const std::string contents = readFile(savePath);
    EXPECT_FLOAT_EQ(readFloatField(contents, "player_x"), 140.0F);

    removeSaveFile(savePath);
}

TEST(GameSceneTest, StartLevelMovesToInProgressOnce) {
    GameScene scene;

    EXPECT_TRUE(scene.startLevel());
    EXPECT_EQ(scene.getLevelState(), LevelState::InProgress);
    EXPECT_FALSE(scene.startLevel());
}

TEST(GameSceneTest, PlayerDeathEndsLevelAfterDyingAnimation) {
    GameScene scene;
    ASSERT_TRUE(scene.startLevel());
    scene.getGameWorld().getPlayer().takeDamage();

    // 死亡演出 1 秒内关卡仍在进行。
    scene.updateWithInput(PlayerInputState{}, 0.5F);
    EXPECT_EQ(scene.getLevelState(), LevelState::InProgress);

    scene.updateWithInput(PlayerInputState{}, 0.5F);
    EXPECT_EQ(scene.getLevelState(), LevelState::Defeat);
    EXPECT_TRUE(scene.getGameWorld().getPlayer().isDead());
}

TEST(GameSceneTest, RestartAfterDefeatRevivesPlayerAtSpawn) {
    GameScene scene;
    EXPECT_FALSE(scene.restartLevel()); // 关卡还没结束时不能重开
    ASSERT_TRUE(scene.startLevel());
    Player& player = scene.getGameWorld().getPlayer();
    player.setPosition(500.0F, 0.0F);
    player.takeDamage();
    scene.updateWithInput(PlayerInputState{}, Player::DYING_DURATION);
    ASSERT_EQ(scene.getLevelState(), LevelState::Defeat);

    EXPECT_TRUE(scene.restartLevel());
    EXPECT_EQ(scene.getLevelState(), LevelState::InProgress);
    EXPECT_TRUE(player.isAlive());
    EXPECT_FLOAT_EQ(player.getX(), 140.0F);
}

TEST(GameSceneTest, SpawnsMeleeEnemyOnTheLeftAndRangedEnemyOnTheRight) {
    GameScene scene;
    const std::vector<std::unique_ptr<Enemy>>& enemies =
        scene.getGameWorld().getEnemies();
    ASSERT_EQ(enemies.size(), 2U);
    EXPECT_FLOAT_EQ(enemies[0]->getX(), 20.0F);
    EXPECT_GT(enemies[0]->getMeleeAttackRange(), 0.0F);
    EXPECT_FLOAT_EQ(enemies[1]->getX(), 1200.0F - 48.0F - 20.0F);
    EXPECT_GT(enemies[1]->getRangedAttackRange(), 0.0F);
}

TEST(GameSceneTest, RangedEnemyStartsFiringAsSoonAsTheLevelStarts) {
    GameScene scene;
    ASSERT_TRUE(scene.startLevel());

    scene.updateWithInput(PlayerInputState{}, 0.0F);
    EXPECT_EQ(scene.getGameWorld().getProjectileSystem().getProjectileCount(), 1U);
}

TEST(GameSceneTest, RestartPutsBothEnemiesBack) {
    GameScene scene;
    ASSERT_TRUE(scene.startLevel());
    Player& player = scene.getGameWorld().getPlayer();
    player.takeDamage();
    scene.updateWithInput(PlayerInputState{}, Player::DYING_DURATION);
    ASSERT_EQ(scene.getLevelState(), LevelState::Defeat);

    ASSERT_TRUE(scene.restartLevel());
    EXPECT_EQ(scene.getGameWorld().getEnemies().size(), 2U);
}

TEST(GameSceneTest, ReportsDefeatOnlyAfterPlayerDeathAnimation) {
    GameScene scene;
    ASSERT_TRUE(scene.startLevel());
    EXPECT_FALSE(scene.isDefeated());
    scene.getGameWorld().getPlayer().takeDamage();
    scene.updateWithInput(PlayerInputState{}, 0.5F);
    EXPECT_FALSE(scene.isDefeated());
    scene.updateWithInput(PlayerInputState{}, 0.5F);
    EXPECT_TRUE(scene.isDefeated());

    ASSERT_TRUE(scene.restartLevel());
    EXPECT_FALSE(scene.isDefeated());
}

TEST(GameSceneTest, SavingAfterDeathStoresRevivedPlayerAtSpawn) {
    const std::filesystem::path savePath = makeSavePath("dead_save_test");
    GameScene scene(savePath);
    ASSERT_TRUE(scene.startLevel());
    Player& player = scene.getGameWorld().getPlayer();
    player.setPosition(500.0F, 0.0F);
    player.takeDamage();
    scene.updateWithInput(PlayerInputState{}, Player::DYING_DURATION);
    ASSERT_TRUE(scene.isDefeated());

    ASSERT_EQ(scene.save(), SceneSaveResult::Success);
    const std::string contents = readFile(savePath);
    EXPECT_FLOAT_EQ(readFloatField(contents, "player_x"), 140.0F);
    EXPECT_FLOAT_EQ(readFloatField(contents, "player_health"), 1.0F);

    removeSaveFile(savePath);
}
