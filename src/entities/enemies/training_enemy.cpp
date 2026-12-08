#include "entities/enemies/training_enemy.h"

#include <algorithm>
#include <utility>

TrainingEnemy::TrainingEnemy(std::string name)
    : Enemy(std::move(name)),
      timeSinceLastDamage_(0.0F) {
}

void TrainingEnemy::update(float deltaTime, float worldGravity) {
    Enemy::update(deltaTime, worldGravity);
    if (!isAlive()) return;

    timeSinceLastDamage_ += std::max(0.0F, deltaTime);
    if (timeSinceLastDamage_ >= FULL_HEAL_DELAY && health_ < maxHealth_) {
        health_ = maxHealth_;
    }
}

void TrainingEnemy::takeDamage() {
    const int healthBefore = health_;
    const int shieldBefore = shield_;
    Enemy::takeDamage();
    restartHealTimerIfDamaged(healthBefore, shieldBefore);
}

void TrainingEnemy::takeTrueDamage() {
    const int healthBefore = health_;
    const int shieldBefore = shield_;
    Enemy::takeTrueDamage();
    restartHealTimerIfDamaged(healthBefore, shieldBefore);
}

float TrainingEnemy::getTimeSinceLastDamage() const {
    return timeSinceLastDamage_;
}

void TrainingEnemy::restartHealTimerIfDamaged(int healthBefore, int shieldBefore) {
    if (health_ != healthBefore || shield_ != shieldBefore) {
        timeSinceLastDamage_ = 0.0F;
    }
}
