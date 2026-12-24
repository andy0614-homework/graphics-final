// c++17 + dear imgui 1.93.1
// Interface colours and frames that match each render style.
// 配合各畫面風格的介面配色與外框。
#pragma once

#include <imgui.h>

namespace ui {

struct Theme {
	ImU32 panel;
	ImU32 accent;
	ImU32 accentInk;
	ImU32 ink;
	float rounding;
};

// Choose the theme for this frame (same numbers as the render styles).
// 選擇本幀主題（編號與畫面風格相同）。
void setTheme(int style);

const Theme& theme();

// Panel with the decoration of the current style.
// 帶目前風格裝飾的面板。
void drawFrame(ImDrawList* list, const ImVec2& low, const ImVec2& high, float scale);

// Round button face in the current style (a box for ASCII).
// 目前風格的圓鈕底（ASCII 用方框）。
void drawDisc(ImDrawList* list, const ImVec2& centre, float radius, bool isSelected, float scale);

// Pill button that grows on hover and shrinks when pressed.
// 膠囊按鈕：滑過放大、按下縮小。
bool pillButton(const char* id, const char* icon, const char* label, bool isSelected, float scale);

}  // namespace ui
