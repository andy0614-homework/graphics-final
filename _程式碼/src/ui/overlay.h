// c++17 + dear imgui 1.93.1 + glm 1.0.3
// Things drawn over the 3D view: projection, hero tag, comfort and speed effects.
// 疊在 3D 畫面上的內容：投影、主角標記、防暈與速度效果。
#pragma once

#include "render/renderer.h"
#include "ui/i18n.h"

#include <imgui.h>

namespace ui {

// World point to screen position; false when it is behind the camera.
// 世界座標轉螢幕座標；在攝影機後方時回傳 false。
bool projectToScreen(const render::View& view, const glm::vec3& point, ImVec2& screen);

// World ray under a screen position, for picking and dragging.
// 螢幕座標對應的世界射線，供點選與拖曳。
void screenRay(const render::View& view, const ImVec2& screen, glm::vec3& origin,
               glm::vec3& direction);

// "You" marker above the main character.
// 主角頭上的「你」標記。
void drawHeroTag(const core::Game& game, const render::View& view, Language language, float scale);

// Comfort on: soft dark edges when fast. Comfort off: speed lines.
// 防暈開啟：高速時邊緣柔和變暗；關閉：速度線。
void drawSpeedEffect(const core::Game& game, float scale);

}  // namespace ui
