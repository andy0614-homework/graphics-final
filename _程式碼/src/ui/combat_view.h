// c++17 + dear imgui 1.93.1
// Shooting mode interface: aiming, health bars, score and the result.
// 射擊模式介面：瞄準、血條、分數與結果。
#pragma once

#include "render/renderer.h"
#include "ui/i18n.h"

namespace ui {

// Shoot while the mouse is held, then draw bars, score and the crosshair.
// 按住滑鼠連射，並畫血條、分數與準星。
void drawCombatView(core::Game& game, const render::View& view, Language language, float scale);

}  // namespace ui
