#include "rendering/hud_renderer.h"

#include "raylib.h"
#include "rendering/ui_text.h"

void HudRenderer::draw(
    const DamageTextView& damageText, const UiText& text) const {
    if (damageText.visible) {
        DrawText(
            TextFormat("%.0f", damageText.damage),
            static_cast<int>(damageText.x),
            static_cast<int>(damageText.y),
            20,
            YELLOW);
    }

    text.draw(text.text("hud.controls"), 20, 20, 20, RAYWHITE);
}
