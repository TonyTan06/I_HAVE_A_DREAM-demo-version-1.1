#include "entities/character.h"
#include <utility>
#include <algorithm>

Character::Character(std::string name)
    : name_(std::move(name)),

      isFacingRight_(true),
      isMovingHorizontally_(false),

      x_(0.0F),
      y_(0.0F),
      moveSpeed_(0.0F),
      meleeAttackInterval_(1.0F),
      rangedAttackInterval_(1.0F),
      meleeAttackCooldownRemaining_(0.0F),
      rangedAttackCooldownRemaining_(0.0F),
      hitboxWidth_(0.0F),
      hitboxHeight_(0.0F),
      jumpInitialVelocity_(0.0F),
      verticalVelocity_(0.0F),
      gravityScale_(1.0F),
      dyingDuration_(DEFAULT_DYING_DURATION),
      dyingElapsedTime_(0.0F),
      hurtDuration_(DEFAULT_HURT_DURATION),
      meleeAttackRange_(0.0F),
      rangedAttackRange_(0.0F),

      health_(1),
      shield_(0),
      jumpCount_(0),
      maxJumpCount_(1),

      faction_(Faction::Neutral),
      movementState_(MovementState::Grounded),
      lifeState_(LifeState::Alive),
      actionState_(ActionState::None),
      actionElapsedTime_(0.0F),
      currentAttackIsMelee_(false),
      timeSinceLastAttack_(0.0F)
{
} //输入角色名字就创建了，里面包含基础属性，具体数值不在这里调整，这只是通用配置。

void Character::moveRight(float deltaTime) {
    isFacingRight_ = true;
    isMovingHorizontally_ = true;
    x_ += moveSpeed_ * deltaTime;
} //右移

void Character::moveLeft(float deltaTime) {
    isFacingRight_ = false;
    isMovingHorizontally_ = true;
    x_ -= moveSpeed_ * deltaTime;
} //左移
//deltaTime 是上一帧到当前帧经过了多少秒。

void Character::jump() {
    if (jumpCount_ >= maxJumpCount_) return;

    verticalVelocity_ = jumpInitialVelocity_;
    refreshAirborneMovementState();
    ++ jumpCount_;

} //跳跃

void Character::takeDamage() {
    if (!isAlive() || isInvulnerable()) return;
    if (shield_ > 0) {
        shield_ -= 1;
    }
    else if (health_ > 0) health_ -= 1;
    reactToDamage();
} //受击伤害

void Character::takeTrueDamage() {
    if (!isAlive() || isInvulnerable()) return;
    if (health_ > 0) health_ -= 1;
    reactToDamage();
}

void Character::update(float deltaTime, float worldGravity) {
    if (isDead()) return;

    const float clampedDeltaTime = std::max(0.0F, deltaTime);
    if (isAlive()) {
        meleeAttackCooldownRemaining_ = std::max(0.0F, meleeAttackCooldownRemaining_ - clampedDeltaTime);
        rangedAttackCooldownRemaining_ = std::max(0.0F, rangedAttackCooldownRemaining_ - clampedDeltaTime);

        actionElapsedTime_ += clampedDeltaTime;
        timeSinceLastAttack_ += clampedDeltaTime;
        const ActionState action = getActionState();
        if ((action == ActionState::Attacking &&
             actionElapsedTime_ >= ATTACK_DURATION) ||
            (action == ActionState::Hurt &&
             actionElapsedTime_ >= hurtDuration_)) {
            endAction();
        }
    }

    // 死亡演出中仍然受重力影响，在空中死亡的角色会落回地面。
    const float actualGravity = worldGravity * gravityScale_;
    if (!isGrounded()) {
        verticalVelocity_ -= actualGravity * deltaTime;
        y_ += verticalVelocity_ * deltaTime;
        refreshAirborneMovementState();
    } //跳跃更新函数，当不在地面上时，竖直方向上的速度=加速度对时间的积分，竖直高度=速度对时间的积分
    if (isGrounded()) {
        jumpCount_ = 0;
    }

    if (lifeState_.getCurrentState() == LifeState::Dying) {
        dyingElapsedTime_ += clampedDeltaTime;
        if (dyingElapsedTime_ >= dyingDuration_) {
            lifeState_.transitionTo(LifeState::Dead);
        }
    }
} //每一帧更新角色函数, 很重要！！！！所有角色的通用逻辑都在这里面

void Character::setPosition(float x, float y) {
    x_ = x;
    y_ = y;
}

void Character::land() {
    landAtHeight(0.0F);
}

void Character::landAtHeight(float height) {
    y_ = std::max(0.0F, height);
    verticalVelocity_ = 0.0F;
    movementState_ = MovementState::Grounded;
    jumpCount_ = 0;
}

void Character::beginFalling() {
    if (!isGrounded()) return;

    verticalVelocity_ = 0.0F;
    refreshAirborneMovementState();
}

void Character::setFaction(Faction faction) {
    faction_ = faction;
}

void Character::setGravityScale(float gravityScale) {
    if (gravityScale < 0.0F) return;

    gravityScale_ = gravityScale;
} //设置角色自身重力倍率

void Character::stopMovingHorizontally() {
    isMovingHorizontally_ = false;
}

bool Character::tryBeginMeleeAttack() {
    if (!canBeginAttack() || !isMeleeAttackReady()) return false;

    meleeAttackCooldownRemaining_ = std::max(0.0F, meleeAttackInterval_);
    beginAction(ActionState::Attacking);
    actionElapsedTime_ = 0.0F; // 攻击中再次出手时重新计时
    currentAttackIsMelee_ = true;
    timeSinceLastAttack_ = 0.0F;
    return true;
}

bool Character::tryBeginRangedAttack() {
    if (!canBeginAttack() || !isRangedAttackReady()) return false;

    rangedAttackCooldownRemaining_ = std::max(0.0F, rangedAttackInterval_);
    beginAction(ActionState::Attacking);
    actionElapsedTime_ = 0.0F; // 攻击中再次出手时重新计时
    currentAttackIsMelee_ = false;
    timeSinceLastAttack_ = 0.0F;
    return true;
}

bool Character::isAlive() const {
    return lifeState_.getCurrentState() == LifeState::Alive;
} //检测存活

bool Character::isDead() const {
    return lifeState_.getCurrentState() == LifeState::Dead;
}

bool Character::isGrounded() const {
    return movementState_ == MovementState::Grounded;
}

bool Character::isFacingRight() const {
    return isFacingRight_;
}

bool Character::isMovingHorizontally() const {
    return isMovingHorizontally_;
}

bool Character::isMeleeAttackReady() const {
    return meleeAttackCooldownRemaining_ <= 0.0F;
}

bool Character::isRangedAttackReady() const {
    return rangedAttackCooldownRemaining_ <= 0.0F;
}

float Character::getX() const {
    return x_;
}

float Character::getY() const {
    return y_;
}

float Character::getHitboxWidth() const {
    return hitboxWidth_;
}

float Character::getHitboxHeight() const {
    return hitboxHeight_;
}

float Character::getMoveSpeed() const {
    return moveSpeed_;
}

float Character::getMeleeAttackInterval() const {
    return meleeAttackInterval_;
}

float Character::getRangedAttackInterval() const {
    return rangedAttackInterval_;
}

float Character::getJumpInitialVelocity() const {
    return jumpInitialVelocity_;
}

float Character::getGravityScale() const {
    return gravityScale_;
} //获取角色自身重力倍率

float Character::getMeleeAttackRange() const {
    return meleeAttackRange_;
} // 近战攻击的有效范围，单位：像素

float Character::getRangedAttackRange() const {
    return rangedAttackRange_;
} // 远程攻击的有效范围，单位：像素


int Character::getHealth() const {
    return health_;
}

int Character::getShield() const {
    return shield_;
}

int Character::getJumpCount() const {
    return jumpCount_;
}

int Character::getMaxJumpCount() const {
    return maxJumpCount_;
}

Faction Character::getFaction() const {
    return faction_;
}

MovementState Character::getMovementState() const {
    return movementState_;
}

LifeState Character::getLifeState() const {
    return lifeState_.getCurrentState();
}

const LifeStateMachine& Character::getLifeStateMachine() const {
    return lifeState_;
}

float Character::getDyingDuration() const {
    return dyingDuration_;
}

ActionState Character::getActionState() const {
    return actionState_.getCurrentState();
}

const ActionStateMachine& Character::getActionStateMachine() const {
    return actionState_;
}

bool Character::isPerformingMeleeAttack() const {
    return getActionState() == ActionState::Attacking && currentAttackIsMelee_;
}

float Character::getTimeSinceLastAttack() const {
    return timeSinceLastAttack_;
}

bool Character::isInvulnerable() const {
    const ActionState action = getActionState();
    return action == ActionState::Dodging || action == ActionState::Hurt;
}

float Character::getHurtDuration() const {
    return hurtDuration_;
}

void Character::reactToDamage() {
    beginDyingIfOutOfHealth();
    if (!isAlive()) return;

    // 攻击、防御都会被受击打断；硬直期间站着不动。
    if (beginAction(ActionState::Hurt)) {
        stopMovingHorizontally();
    }
}

bool Character::beginAction(ActionState action) {
    if (!actionState_.transitionTo(action)) return false;

    actionElapsedTime_ = 0.0F;
    return true;
}

void Character::endAction() {
    actionState_.transitionTo(ActionState::None);
    actionElapsedTime_ = 0.0F;
}

bool Character::canBeginAttack() const {
    if (!isAlive()) return false;

    const ActionState action = getActionState();
    return action == ActionState::None || action == ActionState::Attacking;
}

void Character::beginDyingIfOutOfHealth() {
    if (health_ > 0 || !isAlive()) return;

    dyingElapsedTime_ = 0.0F;
    stopMovingHorizontally();
    endAction();
    lifeState_.transitionTo(LifeState::Dying);
}

bool Character::reviveFromDead() {
    if (!lifeState_.transitionTo(LifeState::Alive)) return false;

    dyingElapsedTime_ = 0.0F;
    return true;
}

void Character::refreshAirborneMovementState() {
    // 竖直速度正好为 0（例如跳到最高点或刚走出平台）时按下落处理。
    movementState_ = verticalVelocity_ > 0.0F
        ? MovementState::Rising
        : MovementState::Falling;
}

void Character::setHitboxSize(float width, float height) {
    if (width <= 0.0F || height <= 0.0F) return;

    hitboxWidth_ = width;
    hitboxHeight_ = height;
}
