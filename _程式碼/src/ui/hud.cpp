// c++17 + dear imgui 1.93.1 + lucide 1.96.0
// Interface drawing; talks to the core only through handleRequest.
// 介面繪製；只透過 handleRequest 與 core 溝通。
#include "ui/hud.h"

#include "ui/overlay.h"
#include "ui/theme.h"

#include <imgui.h>
#include <nlohmann/json.hpp>
#include <string>

namespace ui {
namespace {

using Json = nlohmann::json;

// Lucide code points.
// Lucide 圖示碼位。
const char* const ICON_PLAY = "\ue13c";
const char* const ICON_PAUSE = "\ue12e";
const char* const ICON_RIDE = "\ue506";
const char* const ICON_CHASE = "\ue1a5";
const char* const ICON_FREE = "\ue0ba";
const char* const ICON_TOP = "\ue0df";
const char* const ICON_ADVANCED = "\ue29a";
const char* const ICON_LANGUAGE = "\ue0fe";
const char* const ICON_STYLE = "\ue1dd";
const char* const ICON_STORY = "\ue05f";
const char* const ICON_SHOOT = "\ue0ac";

// Read the game state through the interface.
// 透過接口讀取遊戲狀態。
Json readState(core::Game& game) {
	return Json::parse(game.handleRequest("GET", "/state", "").body);
}

void sendSettings(core::Game& game, const Json& settings) {
	game.handleRequest("PUT", "/settings", settings.dump());
}

// Fonts: a CJK system font with Lucide merged into it.
// 字型：系統中文字型再併入 Lucide。
void loadFonts(const std::filesystem::path& assets, float scale) {
	ImGuiIO& io = ImGui::GetIO();
	const std::filesystem::path chinese = "C:/Windows/Fonts/msjh.ttc";
	const float size = 18.0f * scale;
	if (std::filesystem::exists(chinese)) {
		io.Fonts->AddFontFromFileTTF(chinese.u8string().c_str(), size);
	} else {
		io.Fonts->AddFontDefault();
	}
	ImFontConfig config;
	config.MergeMode = true;
	config.GlyphOffset = ImVec2(0.0f, 3.0f * scale);
	const std::string icons = (assets / "fonts" / "lucide.ttf").u8string();
	io.Fonts->AddFontFromFileTTF(icons.c_str(), size, &config);
}

}  // namespace

void Hud::init(const std::filesystem::path& assets, float scale) {
	uiScale = scale;
	loadFonts(assets, scale);

	ImGuiStyle& style = ImGui::GetStyle();
	ImGui::StyleColorsDark();
	style.WindowRounding = 16.0f;
	style.FrameRounding = 8.0f;
	style.WindowPadding = ImVec2(16.0f, 14.0f);
	style.ItemSpacing = ImVec2(10.0f, 10.0f);
	style.ScaleAllSizes(scale);
	style.Colors[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.07f, 0.18f, 0.82f);
}

void Hud::apply(Action action, core::Game& game, Camera& camera) {
	const bool isShooting = game.mode() == core::GameMode::Shooting;
	const bool isNumberKey = action >= Action::ViewRide && action <= Action::ViewTop;
	// While shooting the number keys pick weapons.
	// 射擊時數字鍵改為選武器。
	if (isShooting && isNumberKey) {
		const int slot = static_cast<int>(action) - static_cast<int>(Action::ViewRide);
		game.handleRequest("POST", "/combat/weapon", Json{{"index", slot}}.dump());
		return;
	}
	if (action == Action::LastWeapon) {
		if (isShooting) {
			const int slot = game.combat().lastWeapon();
			game.handleRequest("POST", "/combat/weapon", Json{{"index", slot}}.dump());
		}
		return;
	}
	if (action == Action::Duck) {
		game.handleRequest("POST", "/combat/duck", "");
		return;
	}
	if (action == Action::Reload) {
		game.handleRequest("POST", "/combat/reload", "");
		return;
	}
	if (action == Action::ToggleMute) {
		audio.toggleMute();
		return;
	}
	if (action == Action::SwitchLeft) {
		game.handleRequest("POST", "/combat/left", "");
		return;
	}
	if (action == Action::SwitchRight) {
		game.handleRequest("POST", "/combat/right", "");
		return;
	}
	if (action == Action::ReleaseCursor) {
		shooter.toggleRelease();
		return;
	}
	if (action == Action::ToggleRun) {
		const bool isRunning = readState(game).at("running").get<bool>();
		sendSettings(game, {{"running", !isRunning}});
	} else if (action == Action::ViewRide) {
		camera.mode = CameraMode::Ride;
	} else if (action == Action::ViewChase) {
		camera.mode = CameraMode::Chase;
	} else if (action == Action::ViewFree) {
		camera.mode = CameraMode::Free;
	} else if (action == Action::ViewTop) {
		camera.mode = CameraMode::Top;
	} else if (action == Action::NextStyle) {
		const int style = readState(game).at("style").get<int>();
		sendSettings(game, {{"style", (style + 1) % core::STYLE_COUNT}});
	} else if (action == Action::NextMode) {
		const int mode = readState(game).at("mode").get<int>();
		sendSettings(game, {{"mode", 1 - mode}});
		camera.mode = CameraMode::Chase;
	} else if (action == Action::Interact || action == Action::Jump) {
		// In the story both keys talk; in shooting Space jumps and E repairs.
		// 劇情模式兩鍵都是互動；射擊模式空白鍵跳、E 修理。
		if (game.mode() == core::GameMode::Story) {
			dialog.interact(game);
		} else if (action == Action::Jump) {
			game.handleRequest("POST", "/combat/jump", "");
		} else {
			game.handleRequest("POST", "/combat/repair", "");
		}
	} else if (action == Action::ToggleAdvanced) {
		isAdvancedOpen = !isAdvancedOpen;
	} else if (language == Language::Chinese) {
		language = Language::English;
	} else {
		language = Language::Chinese;
	}
}

void Hud::openStyleMenu() {
	styleMenu.openAtOnce();
}

void Hud::drawTitle() const {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const char* title = translate(Text::Title, language);
	const float size = ImGui::GetFontSize() * 1.6f;
	const ImVec2 spot(24.0f * uiScale, 20.0f * uiScale);
	list->AddText(nullptr, size, ImVec2(spot.x + 2.0f, spot.y + 2.0f), IM_COL32(0, 0, 0, 40),
	              title);
	list->AddText(nullptr, size, spot, theme().ink, title);
}

void Hud::drawBar(core::Game& game, Camera& camera) {
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y - 14.0f * uiScale), ImGuiCond_Always,
	                        ImVec2(0.5f, 1.0f));
	ImGui::Begin("bar", nullptr,
	             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
	                 ImGuiWindowFlags_AlwaysAutoResize);

	const bool isRunning = readState(game).at("running").get<bool>();
	const char* runIcon = ICON_PLAY;
	Text runText = Text::Play;
	if (isRunning) {
		runIcon = ICON_PAUSE;
		runText = Text::Pause;
	}
	if (pillButton("run", runIcon, translate(runText, language), false, uiScale)) {
		apply(Action::ToggleRun, game, camera);
	}

	struct ViewButton {
		const char* id;
		const char* icon;
		Text text;
		CameraMode mode;
		Action action;
	};
	const ViewButton views[4] = {
	    {"ride", ICON_RIDE, Text::Ride, CameraMode::Ride, Action::ViewRide},
	    {"chase", ICON_CHASE, Text::Chase, CameraMode::Chase, Action::ViewChase},
	    {"free", ICON_FREE, Text::Free, CameraMode::Free, Action::ViewFree},
	    {"top", ICON_TOP, Text::Top, CameraMode::Top, Action::ViewTop},
	};
	for (const ViewButton& button : views) {
		ImGui::SameLine();
		if (pillButton(button.id, button.icon, translate(button.text, language),
		               camera.mode == button.mode, uiScale)) {
			apply(button.action, game, camera);
		}
	}

	const Text styles[core::STYLE_COUNT] = {Text::StyleCartoon, Text::StyleRealistic,
	                                        Text::StyleAscii, Text::StylePencil};
	const int style = readState(game).at("style").get<int>();
	ImGui::SameLine();
	if (pillButton("style", ICON_STYLE, translate(styles[style], language), false, uiScale)) {
		styleMenu.toggle();
	}
	const ImVec2 low = ImGui::GetItemRectMin();
	const ImVec2 high = ImGui::GetItemRectMax();
	const ImVec2 anchor((low.x + high.x) * 0.5f, (low.y + high.y) * 0.5f);
	const bool isStyleHovered = ImGui::IsItemHovered();
	ImGui::SameLine();
	if (pillButton("advanced", ICON_ADVANCED, translate(Text::Advanced, language), isAdvancedOpen,
	               uiScale)) {
		apply(Action::ToggleAdvanced, game, camera);
	}
	ImGui::SameLine();
	if (pillButton("language", ICON_LANGUAGE, "中 / EN", false, uiScale)) {
		apply(Action::ToggleLanguage, game, camera);
	}
	ImGui::End();

	const int chosen = styleMenu.draw(anchor, isStyleHovered, style, language, uiScale);
	if (chosen >= 0) {
		sendSettings(game, {{"style", chosen}});
	}
}

void Hud::drawModeSwitch(core::Game& game, Camera& camera) {
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, 10.0f * uiScale), ImGuiCond_Always,
	                        ImVec2(0.5f, 0.0f));
	ImGui::Begin("##mode", nullptr,
	             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
	                 ImGuiWindowFlags_AlwaysAutoResize);
	const bool isShooting = game.mode() == core::GameMode::Shooting;
	if (pillButton("story", ICON_STORY, translate(Text::ModeStory, language), !isShooting,
	               uiScale) &&
	    isShooting) {
		apply(Action::NextMode, game, camera);
	}
	ImGui::SameLine();
	if (pillButton("shooting", ICON_SHOOT, translate(Text::ModeShooting, language), isShooting,
	               uiScale) &&
	    !isShooting) {
		apply(Action::NextMode, game, camera);
	}
	// The control bar is hidden while shooting, so the style button moves here.
	// 射擊時沒有下方控制列，畫風按鈕放在這裡。
	if (isShooting) {
		const Text styles[core::STYLE_COUNT] = {Text::StyleCartoon, Text::StyleRealistic,
		                                        Text::StyleAscii, Text::StylePencil};
		const int style = readState(game).at("style").get<int>();
		const std::string label = std::string("V  ") + translate(styles[style], language);
		ImGui::SameLine();
		if (pillButton("shoot-style", ICON_STYLE, label.c_str(), false, uiScale)) {
			apply(Action::NextStyle, game, camera);
		}
		ImGui::SameLine();
		if (pillButton("lan", ICON_SHOOT, translate(Text::Multiplayer, language), isLanOpen,
		               uiScale)) {
			isLanOpen = !isLanOpen;
		}
	}
	ImGui::End();
	if (isShooting && isLanOpen) {
		drawLan(game);
	}
}

void Hud::drawLan(core::Game& game) {
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, 76.0f * uiScale), ImGuiCond_Always,
	                        ImVec2(0.5f, 0.0f));
	ImGui::Begin("##lan", nullptr,
	             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize);
	const net::Status status = lan.status();
	const bool isOff = status == net::Status::Off || status == net::Status::Failed;
	if (status == net::Status::Failed) {
		ImGui::TextUnformatted(translate(Text::ConnectFailed, language));
	}
	if (isOff) {
		if (ImGui::Button(translate(Text::HostGame, language))) {
			lan.host(game);
		}
		ImGui::SetNextItemWidth(180.0f * uiScale);
		ImGui::InputText(translate(Text::HostAddress, language), hostAddress, sizeof(hostAddress),
		                 ImGuiInputTextFlags_CharsDecimal);
		ImGui::SameLine();
		if (ImGui::Button(translate(Text::JoinGame, language))) {
			lan.join(game, hostAddress);
		}
		ImGui::TextUnformatted(translate(Text::SameNetwork, language));
	} else if (status == net::Status::Hosting) {
		ImGui::TextUnformatted(translate(Text::YourAddress, language));
		for (const std::string& address : lan.addresses()) {
			ImGui::BulletText("%s", address.c_str());
		}
		ImGui::Text("%s %d / %d", translate(Text::Players, language), game.crew(),
		            net::MAX_GUESTS + 1);
	} else if (status == net::Status::Connecting) {
		ImGui::TextUnformatted(translate(Text::Connecting, language));
	} else {
		ImGui::TextUnformatted(translate(Text::Connected, language));
	}
	if (!isOff && ImGui::Button(translate(Text::LeaveGame, language))) {
		lan.leave(game);
	}
	ImGui::End();
}

bool Hud::drawAdvanced(core::Game& game) {
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos(ImVec2(screen.x - 16.0f * uiScale, 16.0f * uiScale), ImGuiCond_Always,
	                        ImVec2(1.0f, 0.0f));
	ImGui::Begin("##advanced", nullptr,
	             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize);

	const Json state = readState(game);
	bool isArcLength = state.at("arcLength").get<bool>();
	bool isBSpline = state.at("bspline").get<bool>();
	float speed = state.at("speed").get<float>();
	bool isTrackChanged = false;
	bool isAutoSpeed = state.at("autoSpeed").get<bool>();
	bool isComfort = state.at("comfort").get<bool>();
	if (ImGui::Checkbox(translate(Text::Comfort, language), &isComfort)) {
		sendSettings(game, {{"comfort", isComfort}});
	}
	if (ImGui::Checkbox(translate(Text::AutoSpeed, language), &isAutoSpeed)) {
		sendSettings(game, {{"autoSpeed", isAutoSpeed}});
	}

	if (ImGui::Checkbox(translate(Text::ArcLength, language), &isArcLength)) {
		sendSettings(game, {{"arcLength", isArcLength}});
	}
	if (ImGui::Checkbox(translate(Text::CurveType, language), &isBSpline)) {
		sendSettings(game, {{"bspline", isBSpline}});
		isTrackChanged = true;
	}
	ImGui::Checkbox(translate(Text::ControlPoints, language), &isPointsVisible);
	ImGui::SetNextItemWidth(220.0f * uiScale);
	if (ImGui::SliderFloat(translate(Text::Speed, language), &speed, 2.0f, 30.0f, "%.0f")) {
		sendSettings(game, {{"speed", speed}});
	}
	ImGui::Text("%s: %.1f", translate(Text::TrackLength, language),
	            state.at("length").get<float>());
	bool isAutoQuality = state.at("autoQuality").get<bool>();
	int quality = state.at("quality").get<int>();
	if (ImGui::Checkbox(translate(Text::AutoQuality, language), &isAutoQuality)) {
		sendSettings(game, {{"autoQuality", isAutoQuality}});
	}
	ImGui::BeginDisabled(isAutoQuality);
	ImGui::SetNextItemWidth(220.0f * uiScale);
	if (ImGui::SliderInt(translate(Text::Quality, language), &quality, 0,
	                     core::QUALITY_LEVEL_COUNT - 1)) {
		sendSettings(game, {{"quality", quality}});
	}
	ImGui::EndDisabled();
	ImGui::Text("FPS: %.0f   GPU: %.1f ms", ImGui::GetIO().Framerate,
	            state.at("gpuMs").get<float>());
	if (ImGui::Button(translate(Text::Finale, language))) {
		game.handleRequest("POST", "/story/finale", "");
	}
	bool isMuted = audio.isMuted();
	if (ImGui::Checkbox(translate(Text::Mute, language), &isMuted)) {
		audio.toggleMute();
	}
	if (ImGui::Button(translate(Text::NewTrack, language))) {
		const unsigned int seed = static_cast<unsigned int>(ImGui::GetTime() * 1000.0) + 1;
		game.handleRequest("POST", "/track/random", Json{{"seed", seed}}.dump());
		isTrackChanged = true;
	}
	if (editor.drawPanel(game, language, isEditing(game), uiScale)) {
		isTrackChanged = true;
	}
	ImGui::End();
	return isTrackChanged;
}

bool Hud::isEditing(const core::Game& game) const {
	return isAdvancedOpen && isPointsVisible && game.mode() == core::GameMode::Story;
}

bool Hud::draw(core::Game& game, Camera& camera, const render::View& view) {
	setTheme(static_cast<int>(game.renderStyle()));
	// Dark card behind the top-left text so every style stays readable.
	// 左上文字墊深色底，任何風格都看得清楚。
	drawFrame(ImGui::GetBackgroundDrawList(), ImVec2(12.0f * uiScale, 10.0f * uiScale),
	          ImVec2(340.0f * uiScale, 138.0f * uiScale), uiScale);
	drawTitle();
	const std::string speed = std::string(translate(Text::TrainSpeed, language)) + " " +
	                          std::to_string(static_cast<int>(game.currentSpeed() * 3.6f)) +
	                          " km/h";
	ImGui::GetForegroundDrawList()->AddText(ImVec2(24.0f * uiScale, 108.0f * uiScale), theme().ink,
	                                        speed.c_str());
	drawSpeedEffect(game, uiScale);
	if (game.mode() == core::GameMode::Story) {
		drawHeroTag(game, view, language, uiScale);
	}
	drawModeSwitch(game, camera);
	bool isPointChanged = false;
	if (isEditing(game)) {
		isPointChanged = editor.editInView(game, view, uiScale);
	} else {
		editor.release();
	}
	// The dialogue box takes the place of the control bar.
	// 對話時以對話框取代控制列。
	if (game.mode() == core::GameMode::Shooting) {
		styleMenu.close();
		combatView.draw(game, view, language, shooter.isCaptured(), uiScale);
	} else if (!dialog.draw(game, language, uiScale)) {
		drawBar(game, camera);
	} else {
		styleMenu.close();
		if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::GetIO().WantCaptureMouse &&
		    !editor.isGrabbing()) {
			dialog.interact(game);
		}
	}
	if (camera.mode == CameraMode::Free) {
		const ImVec2 spot(24.0f * uiScale, 146.0f * uiScale);
		ImGui::GetForegroundDrawList()->AddText(spot, theme().ink,
		                                        translate(Text::OrbitHint, language));
	}
	if (!isAdvancedOpen) {
		return false;
	}
	const bool isPanelChanged = drawAdvanced(game);
	return isPanelChanged || isPointChanged;
}

}  // namespace ui
