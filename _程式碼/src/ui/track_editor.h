// c++17 + dear imgui 1.93.1 + glm 1.0.3
// Editing control points by mouse and from the advanced panel.
// 用滑鼠與進階面板編輯控制點。
#pragma once

#include "core/game.h"
#include "render/renderer.h"
#include "ui/i18n.h"

namespace ui {

class TrackEditor {
public:
	// Mark the points over the view and drag them; true when one moved.
	// 在畫面上標出控制點並處理拖曳；有移動時回傳 true。
	bool editInView(core::Game& game, const render::View& view, float scale);

	// Rows inside the advanced panel; true when the track changed.
	// 進階面板內的控制項；軌道有變動時回傳 true。
	bool drawPanel(core::Game& game, Language language, bool canEdit, float scale);

	// The mouse is holding a point.
	// 滑鼠正抓著控制點。
	bool isGrabbing() const;
	void release();

private:
	void pick(const core::Game& game, const render::View& view, float scale);
	bool drag(core::Game& game, const render::View& view);
	void drawMarkers(const core::Game& game, const render::View& view, float scale) const;
	bool drawPointRows(core::Game& game, Language language, float scale);
	bool drawFileRows(core::Game& game, Language language);

	int selected = 0;
	bool isHeld = false;
	bool isMessageShown = false;
	Text message = Text::TrackSaved;
};

}  // namespace ui
