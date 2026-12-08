#include "entities/player.h"

#include <algorithm>
#include <utility>
#include <iostream>
#include <cmath>

Player::Player(std::string name)
    : Character(std::move(name)),

      rangedAttackRequested_(false),
      dodgeRight_(true),
      isTakingTrueDamage_(false),

      defenseCooldown_(0.0F),
      dodgeCooldown_(0.0F),
      lastDodgeDistance_(0.0F),
      defenseRange_(16.0F)
      {
        x_ = 140.0F;
        moveSpeed_ = 240.0F;
        meleeAttackInterval_ = 1.0F;
        rangedAttackInterval_ = 1.0F;
        meleeAttackCooldownRemaining_ = 0.0F;
        rangedAttackCooldownRemaining_ = 0.0F;
        hitboxWidth_ = SPRITE_FRAME_WIDTH;
        hitboxHeight_ = SPRITE_FRAME_HEIGHT;
        jumpInitialVelocity_ = 360.0F;
        meleeAttackRange_ = 48.0F;
        rangedAttackRange_ = 240.0F;

        health_ = BASE_HEALTH;
        maxJumpCount_ = 2;
        dyingDuration_ = DYING_DURATION;

        setFaction(Faction::Friendly);
        setGravityScale(1.0F);
        // 当前测试素材的每一帧是 96×128，显示大小和碰撞箱保持一致。
        setHitboxSize(SPRITE_FRAME_WIDTH, SPRITE_FRAME_HEIGHT);
      }
// 创建了主角，并且可以二连跳

void Player::update(float deltaTime, float worldGravity) {
    // 每帧重新记录，供 ShadowManager 区分普通移动与闪避移动。
    lastDodgeDistance_ = 0.0F;
    // 先更新角色共有的重力、跳跃等物理状态。
    Character::update(deltaTime, worldGravity);
    // 死亡演出中和死亡后不再推进防御、闪避等主角动作。
    if (!isAlive()) return;

    // 玩家自身的防御与闪避冷却按帧递减；攻击冷却由 Character 统一更新。
    defenseCooldown_ = std::max(0.0F, defenseCooldown_ - deltaTime);
    dodgeCooldown_ = std::max(0.0F, dodgeCooldown_ - deltaTime);

    if (isDodging()) {
        // Character::update 已经把本帧时间计入 actionElapsedTime_，这里先换算回本帧开始时的进度。
        const float elapsedBeforeFrame =
            std::max(0.0F, actionElapsedTime_ - std::max(0.0F, deltaTime));
        // movementTime 防止低帧率时让最后一帧的移动超过 0.2 秒。
        const float movementTime = std::max(0.0F,
            std::min(deltaTime, DODGE_DURATION - elapsedBeforeFrame));
        // 闪避总距离为“当前移速 × 1 秒”，因此必须在 DODGE_DURATION 内以该速度完成。
        const float dodgeSpeed = moveSpeed_ / DODGE_DURATION;
        lastDodgeDistance_ = dodgeSpeed * movementTime;
        x_ += (dodgeRight_ ? 1.0F : -1.0F) * lastDodgeDistance_;
        if (actionElapsedTime_ >= DODGE_DURATION) {
            endAction();
        }
    }

    if (isGrounded()) jumpCount_ = 0;
} //主角的状态更新，主角独有的加在这里面

void Player::applyMeleeHit(Character& target) const {
    if (isTakingTrueDamage_) {
        target.takeTrueDamage();
    } else {
        target.takeDamage();
    }
}

bool Player::revive() {
    if (!reviveFromDead()) return false;

    health_ = BASE_HEALTH;
    endAction();
    rangedAttackRequested_ = false;
    defenseCooldown_ = 0.0F;
    dodgeCooldown_ = 0.0F;
    lastDodgeDistance_ = 0.0F;
    meleeAttackCooldownRemaining_ = 0.0F;
    rangedAttackCooldownRemaining_ = 0.0F;
    stopMovingHorizontally();
    return true;
}

bool Player::rangedAttack() {
    if (!tryBeginRangedAttack()) return false;

    rangedAttackRequested_ = true;
    return true;
}

void Player::setDefending(bool shouldDefend) {
    if (!shouldDefend) {
        if (isDefending()) endAction();
        return;
    }
    if (!isAlive() || defenseCooldown_ > 0.0F) return;
    // 只能从"没有动作"进入防御：闪避或攻击结束后的下一帧会自动接上。
    if (getActionState() != ActionState::None) return;

    if (beginAction(ActionState::Blocking)) {
        rangedAttackRequested_ = false;
    }
}

bool Player::isDefending() const {
    return getActionState() == ActionState::Blocking;
}

bool Player::isDodging() const {
    return getActionState() == ActionState::Dodging;
}

bool Player::isDodgeCoolingDown() const {
    return dodgeCooldown_ > 0.0F;
}

bool Player::consumeRangedAttackRequest() {
    const bool wasRequested = rangedAttackRequested_;
    rangedAttackRequested_ = false;
    return wasRequested;
}

bool Player::blockNextAttack() {
    if (!isDefending()) return false;

    endAction();
    defenseCooldown_ = DEFENSE_COOLDOWN;
    return true;
}

bool Player::startDodge(bool dodgeRight) {
    // 闪避本体和闪避冷却期间均不能再次触发。
    if (!isAlive() || isDodging() || dodgeCooldown_ > 0.0F) return false;
    if (!beginAction(ActionState::Dodging)) return false;

    isMovingHorizontally_ = true;
    dodgeRight_ = dodgeRight;
    dodgeCooldown_ = DODGE_COOLDOWN;
    return true;
}

bool Player::tryBeginMeleeAttack() {
    if (isDefending()) return false;

    return Character::tryBeginMeleeAttack();
}

bool Player::tryBeginRangedAttack() {
    if (isDefending()) return false;

    return Character::tryBeginRangedAttack();
}

float Player::getDodgeCooldownProgress() const {
    // 绘制时用“已冷却比例”，所以条会从空逐渐填满。
    return 1.0F - dodgeCooldown_ / DODGE_COOLDOWN;
}

float Player::getLastDodgeDistance() const {
    return lastDodgeDistance_;
}

float Player::getDefenseRange() const {
    return defenseRange_;
}

void Player::copyMovementStateFrom(const Player& player) {
    jumpCount_ = player.jumpCount_;
    maxJumpCount_ = player.maxJumpCount_;
    isFacingRight_ = player.isFacingRight_;
    isMovingHorizontally_ = player.isMovingHorizontally_;
}

void Player::copyAttributesFrom(const Player& player) {
    moveSpeed_ = player.getMoveSpeed();
    meleeAttackInterval_ = player.getMeleeAttackInterval();
    rangedAttackInterval_ = player.getRangedAttackInterval();
    hitboxWidth_ = player.getHitboxWidth();
    hitboxHeight_ = player.getHitboxHeight();
    jumpInitialVelocity_ = player.getJumpInitialVelocity();
    gravityScale_ = player.getGravityScale();
    meleeAttackRange_ = player.getMeleeAttackRange();
    rangedAttackRange_ = player.getRangedAttackRange();
    defenseRange_ = player.getDefenseRange();
}
