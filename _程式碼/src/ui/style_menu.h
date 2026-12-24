// c++17 + dear imgui 1.93.1
// Arc menu that picks the render style.
// 挑選畫面風格的圓弧選單。
#pragma once

#include "ui/i18n.h"

#include <imgui.h>

namespace ui {

class StyleMenu {
public:
	// Open or close; an open menu grows out from its button.
	// 開關選單；打開時由按鈕向外展開。
	void toggle();
	void close();

	// Open fully grown, for screenshots.
	// 直接完整展開，供截圖用。
	void openAtOnce();

	// Draw around the trigger button; returns the chosen style or -1.
	// 繞著觸發按鈕繪製；回傳選到的風格，沒選回傳 -1。
	int draw(const ImVec2& anchor, bool isTriggerHovered, int current, Language language,
	         float scale);

private:
	bool isOpen = false;
	float openAmount = 0.0f;
};

}  // namespace ui
