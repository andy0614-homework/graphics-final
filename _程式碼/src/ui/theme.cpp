// c++17 + dear imgui 1.93.1
// The four interface themes.
// 四套介面主題。
#include "ui/theme.h"

#include <algorithm>
#include <cmath>

namespace ui {
namespace {

constexpr int ASCII = 2;
constexpr int PENCIL = 3;

const Theme THEMES[4] = {
    // Cartoon 卡通
    {IM_COL32(32, 20, 56, 232), IM_COL32(255, 176, 108, 255), IM_COL32(44, 24, 60, 255),
     IM_COL32(255, 238, 222, 255), 18.0f},
    // Realistic 寫實
    {IM_COL32(14, 16, 22, 196), IM_COL32(222, 214, 200, 245), IM_COL32(20, 22, 28, 255),
     IM_COL32(236, 234, 228, 255), 5.0f},
    // ASCII terminal 終端機
    {IM_COL32(2, 8, 4, 245), IM_COL32(96, 255, 150, 255), IM_COL32(2, 16, 8, 255),
     IM_COL32(150, 255, 185, 255), 0.0f},
    // Pencil on paper 紙上鉛筆
    {IM_COL32(244, 241, 232, 242), IM_COL32(48, 58, 124, 255), IM_COL32(246, 244, 236, 255),
     IM_COL32(38, 46, 104, 255), 6.0f},
};

int currentStyle = 0;

// Terminal frame made of characters.
// 用字元排成的終端機外框。
void drawAsciiBorder(ImDrawList* list, const ImVec2& low, const ImVec2& high) {
	const ImVec2 cell = ImGui::CalcTextSize("-");
	const ImU32 color = theme().accent;
	for (float x = low.x; x < high.x - cell.x; x += cell.x) {
		list->AddText(ImVec2(x, low.y - cell.y * 0.5f), color, "-");
		list->AddText(ImVec2(x, high.y - cell.y * 0.5f), color, "-");
	}
	for (float y = low.y + cell.y * 0.5f; y < high.y - cell.y; y += cell.y * 0.8f) {
		list->AddText(ImVec2(low.x - cell.x * 0.5f, y), color, "|");
		list->AddText(ImVec2(high.x - cell.x * 0.5f, y), color, "|");
	}
	for (float x : {low.x, high.x}) {
		for (float y : {low.y, high.y}) {
			list->AddText(ImVec2(x - cell.x * 0.5f, y - cell.y * 0.5f), color, "+");
		}
	}
}

// Graph paper with two shaky pencil outlines.
// 方格紙加兩道手抖鉛筆框。
void drawPaper(ImDrawList* list, const ImVec2& low, const ImVec2& high, float scale) {
	const ImU32 grid = IM_COL32(150, 170, 215, 80);
	const float step = 18.0f * scale;
	for (float x = low.x + step; x < high.x; x += step) {
		list->AddLine(ImVec2(x, low.y), ImVec2(x, high.y), grid);
	}
	for (float y = low.y + step; y < high.y; y += step) {
		list->AddLine(ImVec2(low.x, y), ImVec2(high.x, y), grid);
	}
	for (int pass = 0; pass < 2; ++pass) {
		const float shake = 2.5f * scale * std::sin(static_cast<float>(pass) * 2.4f + 1.0f);
		const ImVec2 corners[4] = {
		    ImVec2(low.x - shake, low.y + shake), ImVec2(high.x + shake, low.y - shake * 0.6f),
		    ImVec2(high.x - shake * 0.4f, high.y + shake), ImVec2(low.x + shake, high.y - shake)};
		list->AddPolyline(corners, 4, theme().accent, ImDrawFlags_Closed, 1.6f * scale);
	}
}

}  // namespace

void setTheme(int style) {
	currentStyle = std::clamp(style, 0, 3);
}

const Theme& theme() {
	return THEMES[currentStyle];
}

void drawFrame(ImDrawList* list, const ImVec2& low, const ImVec2& high, float scale) {
	list->AddRectFilled(low, high, theme().panel, theme().rounding * scale);
	if (currentStyle == ASCII) {
		drawAsciiBorder(list, low, high);
		return;
	}
	if (currentStyle == PENCIL) {
		drawPaper(list, low, high, scale);
		return;
	}
	list->AddRect(low, high, theme().accent, theme().rounding * scale, 2.0f * scale);
}

void drawDisc(ImDrawList* list, const ImVec2& centre, float radius, bool isSelected, float scale) {
	ImU32 fill = theme().panel;
	if (isSelected) {
		fill = theme().accent;
	}
	if (currentStyle == ASCII) {
		// Smaller than the disc so neighbouring boxes do not touch.
		// 比圓鈕小，避免相鄰方框碰在一起。
		const float half = radius * 0.84f;
		const ImVec2 low(centre.x - half, centre.y - half);
		const ImVec2 high(centre.x + half, centre.y + half);
		list->AddRectFilled(low, high, fill);
		drawAsciiBorder(list, low, high);
		return;
	}
	list->AddCircleFilled(centre, radius, fill);
	if (currentStyle == PENCIL) {
		// Two offset strokes look hand drawn.
		// 兩道錯開的線模擬手繪。
		list->AddCircle(ImVec2(centre.x + 1.5f * scale, centre.y - scale), radius, theme().accent,
		                0, 1.6f * scale);
		list->AddCircle(ImVec2(centre.x - scale, centre.y + 1.5f * scale), radius + scale,
		                theme().accent, 0, 1.2f * scale);
		return;
	}
	list->AddCircle(centre, radius, theme().accent, 0, 2.0f * scale);
}

}  // namespace ui
