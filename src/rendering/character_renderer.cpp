#include "rendering/character_renderer.h"

#include "entities/enemy.h"
#include "entities/player.h"
#include "entities/player_shadow.h"
#include "rendering/player_sprite_renderer.h"

#include <algorithm>

void CharacterRenderer::drawPlayer(
    const Player& player,
    float groundY,
    const PlayerSpriteRenderer& playerSpriteRenderer,
    float attackRange,
    float defenseRange) const {
    playerSpriteRenderer.draw(player, groundY, WHITE);
    const float playerHeight = player.getHitboxHeight();
    const float playerTop = groundY - playerHeight - player.getY();
    if (player.isDodgeCoolingDown()) {
        drawBackVerticalCooldownBar(
            player,
            player.isFacingRight(),
            playerTop,
            player.getDodgeCooldownProgress());
    }

    drawPlayerBlade(player, groundY, attackRange, defenseRange);
}

void CharacterRenderer::drawShadow(
    const PlayerShadow& shadow,
    float groundY,
    float attackRange,
    float defenseRange) const {
    drawPlayerBlade(shadow, groundY, attackRange, defenseRange);
}

void CharacterRenderer::drawEnemy(
    const Enemy& enemy,
    float groundY,
    Color eyeColor,
    float attackRange) const {
    const float enemyWidth = enemy.getHitboxWidth();
    const float enemyHeight = enemy.getHitboxHeight();
    const float enemyTop = groundY - enemyHeight - enemy.getY();
    const int barX = static_cast<int>(enemy.getX());
    const int barY = static_cast<int>(enemyTop - 10.0F);

    DrawRectangle(
        static_cast<int>(enemy.getX()),
        static_cast<int>(enemyTop),
        static_cast<int>(enemyWidth),
        static_cast<int>(enemyHeight),
        // 受击硬直期间身体变浅，表示正在受击且暂时无敌。
        enemy.getActionState() == ActionState::Hurt
            ? Color{255, 170, 170, 255}
            : RED);
    // 血条：灰色底，绿色部分为当前血量占满血的比例。
    DrawRectangle(barX, barY, static_cast<int>(enemyWidth), 5, DARKGRAY);
    const int maxHealth = std::max(1, enemy.getMaxHealth());
    const float healthRatio = std::clamp(
        static_cast<float>(enemy.getHealth()) / static_cast<float>(maxHealth),
        0.0F, 1.0F);
    DrawRectangle(
        barX, barY, static_cast<int>(enemyWidth * healthRatio), 5, GREEN);

    const float eyeX = enemy.isFacingRight() ? enemy.getX() + enemyWidth - 8.0F : enemy.getX() + 8.0F;
    DrawCircle(
        static_cast<int>(eyeX),
        static_cast<int>(enemyTop + 14.0F),
        3.0F,
        eyeColor);
    if (enemy.isPerformingMeleeAttack()) {
        drawEnemyBlade(enemy, groundY, attackRange);
    }
}

void CharacterRenderer::drawEnemyDebugInfo(
    const Enemy& enemy, float groundY) const {
    const float enemyTop = groundY - enemy.getHitboxHeight() - enemy.getY();
    const char* text = TextFormat("%.1f", enemy.getTimeSinceLastAttack());
    const int fontSize = 16;
    const int textWidth = MeasureText(text, fontSize);
    DrawText(
        text,
        static_cast<int>(enemy.getX() + (enemy.getHitboxWidth() - textWidth) / 2.0F),
        static_cast<int>(enemyTop - 30.0F),
        fontSize,
        RAYWHITE);
}

void CharacterRenderer::drawBackVerticalCooldownBar(
    const Player& character,
    bool facingRight,
    float characterTop,
    float cooldownProgress) {
    const float clampedProgress = std::clamp(cooldownProgress, 0.0F, 1.0F);
    const int barX = static_cast<int>(facingRight ? character.getX() - 6.0F : character.getX() + character.getHitboxWidth() + 2.0F);
    const int barY = static_cast<int>(characterTop);
    const int barHeight = static_cast<int>(character.getHitboxHeight());
    const int progressHeight =
        static_cast<int>(barHeight * clampedProgress);

    DrawRectangle(barX, barY, 4, barHeight, DARKGRAY);
    DrawRectangle(
        barX,
        barY + barHeight - progressHeight,
        4,
        progressHeight,
        GREEN);
}

void CharacterRenderer::drawPlayerBlade(
    const Player& character,
    float groundY,
    float attackRange,
    float defenseRange) {
    if (!character.isDefending() && !character.isPerformingMeleeAttack()) return;

    const float characterHeight = character.getHitboxHeight();
    const float characterTop =
        groundY - characterHeight - character.getY();
    const float bladeBaseX = character.isFacingRight() ? character.getX() + character.getHitboxWidth() : character.getX();
    const Vector2 bladeTop{bladeBaseX, characterTop};
    const Vector2 bladeBottom{
        bladeBaseX, characterTop + characterHeight};
    const float bladeLength =
        character.isDefending() ? defenseRange : attackRange;
    const Vector2 bladeTip{
        character.isFacingRight() ? bladeBaseX + bladeLength : bladeBaseX - bladeLength,
        characterTop + characterHeight / 2.0F};
    const Color bladeColor = character.isDefending() ? Color{255, 222, 173, 255} : WHITE;

    if (character.isFacingRight()) {
        DrawTriangle(bladeTop, bladeBottom, bladeTip, bladeColor);
    } else {
        DrawTriangle(bladeBottom, bladeTop, bladeTip, bladeColor);
    }
}

void CharacterRenderer::drawEnemyBlade(
    const Enemy& enemy, float groundY, float attackRange) {
    const float enemyHeight = enemy.getHitboxHeight();
    const float enemyTop = groundY - enemyHeight - enemy.getY();
    const float bladeBaseX = enemy.isFacingRight() ? enemy.getX() + enemy.getHitboxWidth() : enemy.getX();
    const Vector2 bladeTop{bladeBaseX, enemyTop};
    const Vector2 bladeBottom{bladeBaseX, enemyTop + enemyHeight};
    const Vector2 bladeTip{
        enemy.isFacingRight() ? bladeBaseX + attackRange : bladeBaseX - attackRange,
        enemyTop + enemyHeight / 2.0F};
    const Color bladeColor{255, 182, 193, 255};

    if (enemy.isFacingRight()) {
        DrawTriangle(bladeTop, bladeBottom, bladeTip, bladeColor);
    } else {
        DrawTriangle(bladeBottom, bladeTop, bladeTip, bladeColor);
    }
}
