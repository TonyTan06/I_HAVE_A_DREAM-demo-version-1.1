#include "world/game_world.h"

#include "test_enemy_fixture.h"

#include <gtest/gtest.h>

#include <memory>

TEST(GameWorldTest, EmptyEnemyListSupportsPlayerPhysics) {
    GameWorld world;
    EXPECT_TRUE(world.getEnemies().empty());
    PlayerInputState input;
    input.jumpPressed = true;

    world.update(input, 0.1F);
    EXPECT_NEAR(world.getPlayer().getY(), 26.2F, 0.001F);
    EXPECT_FLOAT_EQ(world.getGroundPlatform().y, 360.0F);
}

TEST(GameWorldTest, EmptyEnemyListStillAllowsPlayerAttacks) {
    GameWorld world;
    PlayerInputState input;
    input.meleeAttackHeld = true;
    input.rangedAttackHeld = true;

    const GameWorldFrameResult result = world.update(input, 0.0F);
    EXPECT_TRUE(result.playerMeleeAttackPerformed);
    EXPECT_FALSE(result.damage.occurred);
    EXPECT_EQ(world.getProjectileSystem().getProjectileCount(), 1U);
}

TEST(GameWorldTest, PlayerDeathReportsDiedThenLevelFailedAfterDyingAnimation) {
    GameWorld world;
    world.getPlayer().takeDamage();
    ASSERT_EQ(world.getPlayer().getLifeState(), LifeState::Dying);

    GameWorldFrameResult result = world.update(PlayerInputState{}, 0.0F);
    ASSERT_EQ(result.events.size(), 1U);
    EXPECT_EQ(result.events[0], GameEvent::PlayerDied);

    // 死亡演出期间不重复发事件，也不会自动复活。
    result = world.update(PlayerInputState{}, 0.5F);
    EXPECT_TRUE(result.events.empty());
    EXPECT_EQ(world.getPlayer().getLifeState(), LifeState::Dying);

    result = world.update(PlayerInputState{}, 0.5F);
    ASSERT_EQ(result.events.size(), 1U);
    EXPECT_EQ(result.events[0], GameEvent::LevelFailed);
    EXPECT_TRUE(world.getPlayer().isDead());
}

TEST(GameWorldTest, DyingPlayerIgnoresInput) {
    GameWorld world;
    world.getPlayer().takeDamage();
    PlayerInputState input;
    input.moveRightHeld = true;
    input.jumpPressed = true;

    world.update(input, 0.1F);
    EXPECT_FLOAT_EQ(world.getPlayer().getX(), 140.0F);
    EXPECT_TRUE(world.getPlayer().isGrounded());
}

TEST(GameWorldTest, RespawnPlayerOnlyAfterDeathAnimation) {
    GameWorld world;
    world.getPlayer().setPosition(440.0F, 0.0F);
    world.update(PlayerInputState{}, 0.0F);
    ASSERT_NE(world.getShadow(), nullptr);
    world.getProjectileSystem().spawn(ProjectileSystem::SpawnInfo{
        1000.0F, 300.0F, 1.0F, 100.0F, 100.0F, 4.0F,
        1.0F, Faction::Friendly, ORANGE, 0});
    world.getPlayer().setPosition(500.0F, 0.0F);
    world.getPlayer().takeDamage();
    EXPECT_FALSE(world.respawnPlayer()); // 死亡演出还没结束

    world.getPlayer().update(Player::DYING_DURATION, 980.0F);
    ASSERT_TRUE(world.getPlayer().isDead());
    EXPECT_TRUE(world.respawnPlayer());
    EXPECT_TRUE(world.getPlayer().isAlive());
    EXPECT_EQ(world.getPlayer().getHealth(), 1);
    EXPECT_FLOAT_EQ(world.getPlayer().getX(), 140.0F);
    EXPECT_EQ(world.getProjectileSystem().getProjectileCount(), 0U);
    EXPECT_EQ(world.getShadow(), nullptr);
}

TEST(GameWorldTest, FatalProjectilePreventsMeleeInTheSameFrame) {
    GameWorld world;
    world.getProjectileSystem().spawn(ProjectileSystem::SpawnInfo{
        160.0F, 300.0F, 1.0F, 100.0F, 100.0F, 4.0F,
        1.0F, Faction::Enemy, RED, 0});
    PlayerInputState input;
    input.meleeAttackHeld = true;

    const GameWorldFrameResult result = world.update(input, 0.0F);
    EXPECT_FALSE(result.playerMeleeAttackPerformed);
    EXPECT_TRUE(result.damage.occurred);
    EXPECT_EQ(world.getPlayer().getLifeState(), LifeState::Dying);
    ASSERT_EQ(result.events.size(), 1U);
    EXPECT_EQ(result.events[0], GameEvent::PlayerDied);
}

TEST(GameWorldTest, NormalFrameProducesNoGlobalEvents) {
    GameWorld world;

    const GameWorldFrameResult result =
        world.update(PlayerInputState{}, 0.0F);

    EXPECT_TRUE(result.events.empty());
}

TEST(GameWorldTest, AddEnemyIgnoresNullAndClearRemovesAll) {
    GameWorld world;
    world.addEnemy(nullptr);
    EXPECT_TRUE(world.getEnemies().empty());
    world.addEnemy(std::make_unique<TestEnemy>());
    EXPECT_EQ(world.getEnemies().size(), 1U);
    world.clearEnemies();
    EXPECT_TRUE(world.getEnemies().empty());
}

TEST(GameWorldTest, ProjectileTravelsTheShootersRangedRange) {
    GameWorld world;
    PlayerInputState input;
    input.rangedAttackHeld = true;
    world.update(input, 0.0F);
    ASSERT_EQ(world.getProjectileSystem().getProjectileCount(), 1U);

    // 子弹速度 300 像素/秒，720 像素需要 2.4 秒。
    world.update(PlayerInputState{}, 2.3F);
    EXPECT_EQ(world.getProjectileSystem().getProjectileCount(), 1U);
    world.update(PlayerInputState{}, 0.2F);
    EXPECT_EQ(world.getProjectileSystem().getProjectileCount(), 0U);
}
