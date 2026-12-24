// c++17 + dear imgui 1.93.1
// On-screen interface: game bar and the advanced panel.
// 畫面介面：遊戲控制列與進階面板。
#pragma once

#include "core/game.h"
#include "ui/audio.h"
#include "ui/camera.h"
#include "ui/combat_view.h"
#include "ui/dialog.h"
#include "ui/i18n.h"
#include "ui/shooter.h"
#include "net/lan.h"
#include "ui/style_menu.h"
#include "ui/track_editor.h"

#include <filesystem>

namespace ui {

// What the player can ask for, independent of the key or button.
// 玩家可下的動作，與按鍵、按鈕脫鉤。
enum class Action {
	ToggleRun,
	LastWeapon,
	Duck,
	Jump,
	SwitchLeft,
	SwitchRight,
	ViewRide,
	ViewChase,
	ViewFree,
	ViewTop,
	ToggleAdvanced,
	ToggleLanguage,
	Interact,
	NextStyle,
	NextMode,
	ReleaseCursor,
	Reload,
	ToggleMute
};

class Hud {
public:
	Language language = Language::Chinese;
	bool isAdvancedOpen = false;
	bool isPointsVisible = false;

	// Load fonts and apply the dusk style.
	// 載入字型並套用暮光樣式。
	void init(const std::filesystem::path& assets, float scale);

	// Carry out one action.
	// 執行一個動作。
	void apply(Action action, core::Game& game, Camera& camera);

	Audio audio;

	// Control point editing and track files.
	// 控制點編輯與軌道檔案。
	TrackEditor editor;

	// Mouse-look of the shooting mode.
	// 射擊模式的滑鼠瞄準。
	Shooter shooter;
	// Friends on the same network.
	// 同區網的朋友。
	net::Lan lan;
	bool isLanOpen = false;
	char hostAddress[64] = "";

	void drawLan(core::Game& game);

	// Damage numbers and kill messages.
	// 傷害數字與擊殺訊息。
	CombatView combatView;

	// Show the style arc menu at start (screenshots).
	// 啟動時展開風格選單（截圖用）。
	void openStyleMenu();

	// Build the interface; true when the track must be rebuilt.
	// 建立介面；需要重建軌道時回傳 true。
	bool draw(core::Game& game, Camera& camera, const render::View& view);

private:
	void drawTitle() const;
	// Story / shooting switch, always on screen.
	// 劇情與射擊切換，永遠顯示。
	void drawModeSwitch(core::Game& game, Camera& camera);
	void drawBar(core::Game& game, Camera& camera);
	bool drawAdvanced(core::Game& game);
	bool isEditing(const core::Game& game) const;

	float uiScale = 1.0f;
	DialogBox dialog;
	StyleMenu styleMenu;
};

}  // namespace ui
