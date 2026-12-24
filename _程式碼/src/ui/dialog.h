// c++17 + dear imgui 1.93.1
// RPG-style dialogue box, lamp prompt and lamp counter.
// RPG 風格對話框、點燈提示與燈數顯示。
#pragma once

#include "core/game.h"
#include "ui/i18n.h"

namespace ui {

class DialogBox {
public:
	// Draw the story interface; true while someone is talking.
	// 繪製劇情介面；有人說話時回傳 true。
	bool draw(core::Game& game, Language language, float scale);

	// Finish the typing effect, go to the next line, or light a lamp.
	// 跳完打字效果、換下一句，或點燈。
	void interact(core::Game& game);

private:
	int shownLine = -1;
	double startTime = 0.0;
	bool isFullyShown = false;
};

}  // namespace ui
