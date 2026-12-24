// c++17 + dear imgui 1.93.1 + lucide 1.96.0
// Shooting mode drawing and input.
// 射擊模式的繪製與輸入。
#include "ui/combat_view.h"

#include "ui/overlay.h"
#include "ui/theme.h"

#include <imgui.h>
#include <nlohmann/json.hpp>
#include <string>

namespace ui {
namespace {

using Json = nlohmann::json;

const char* const ICON_BIRD = "\ue3c5";
const char* const ICON_RESTART = "\ue148";

// Green is friendly, red is enemy.
// 綠色是友方，紅色是敵方。
const ImU32 FRIEND_COLOR = IM_COL32(64, 214, 104, 255);
const ImU32 ENEMY_COLOR = IM_COL32(236, 66, 72, 255);

void drawHealthBar(const ImVec2& center, float width, float ratio, ImU32 color, float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 low(center.x - width * 0.5f, center.y - 5.0f * scale);
	const ImVec2 high(center.x + width * 0.5f, center.y + 5.0f * scale);
	list->AddRectFilled(ImVec2(low.x - 2.0f, low.y - 2.0f), ImVec2(high.x + 2.0f, high.y + 2.0f),
	                    IM_COL32(20, 16, 32, 220), 6.0f * scale);
	list->AddRectFilled(low, ImVec2(low.x + width * ratio, high.y), color, 5.0f * scale);
}

// Bars appear only after the first hit.
// 第一次被打中後才出現血條。
void drawBars(const core::Game& game, const render::View& view, float scale) {
	const core::Combat& fight = game.combat();
	const glm::vec3 hero = game.heroPosition();
	ImVec2 spot;
	const glm::vec3 overHero = hero + glm::vec3(0.0f, 1.0f, 0.0f);
	if (fight.isHeroHurt() && projectToScreen(view, overHero, spot)) {
		drawHealthBar(spot, 110.0f * scale, fight.heroHealth() / fight.heroMaxHealth(),
		              FRIEND_COLOR, scale);
	}
	const glm::mat3 basis = game.heroBasis();
	for (const core::Gull& gull : fight.gulls()) {
		const glm::vec3 above = hero + basis * gull.offset + glm::vec3(0.0f, 1.7f, 0.0f);
		if (gull.isHurt && projectToScreen(view, above, spot)) {
			drawHealthBar(spot, 60.0f * scale, gull.health / fight.gullMaxHealth(), ENEMY_COLOR,
			              scale);
		}
	}
}

// Gulls chased away, in the card under the title.
// 標題下方顯示趕走數量。
void drawScore(const core::Game& game, Language language, float scale) {
	const core::Combat& fight = game.combat();
	const std::string score = std::string(ICON_BIRD) + "  " + translate(Text::Repelled, language) +
	                          " " + std::to_string(fight.repelled()) + " / " +
	                          std::to_string(fight.goal());
	ImDrawList* list = ImGui::GetForegroundDrawList();
	list->AddText(ImVec2(24.0f * scale, 60.0f * scale), theme().ink, score.c_str());
	list->AddText(ImVec2(24.0f * scale, 84.0f * scale), theme().ink,
	              translate(Text::ShootHint, language));
}

void drawCrosshair(float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 mouse = ImGui::GetIO().MousePos;
	const float ring = 16.0f * scale;
	list->AddCircle(mouse, ring, IM_COL32(20, 16, 32, 255), 0, 5.0f * scale);
	list->AddCircle(mouse, ring, IM_COL32(255, 226, 120, 255), 0, 2.0f * scale);
	list->AddCircleFilled(mouse, 3.0f * scale, IM_COL32(255, 226, 120, 255));
}

// Result panel with a restart button.
// 勝敗面板與再玩一次按鈕。
void drawResult(core::Game& game, Language language, float scale) {
	const core::Combat& fight = game.combat();
	core::CombatText text = fight.loseText();
	if (fight.isWon()) {
		text = fight.winText();
	}
	const std::string* message = &text.english;
	if (language == Language::Chinese) {
		message = &text.chinese;
	}

	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.42f), ImGuiCond_Always,
	                        ImVec2(0.5f, 0.5f));
	ImGui::Begin("##result", nullptr,
	             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
	                 ImGuiWindowFlags_AlwaysAutoResize);
	const ImVec2 size = ImGui::CalcTextSize(message->c_str());
	const ImVec2 low = ImGui::GetCursorScreenPos();
	const ImVec2 high(low.x + size.x + 64.0f * scale, low.y + size.y + 36.0f * scale);
	drawFrame(ImGui::GetWindowDrawList(), low, high, scale);
	ImGui::GetWindowDrawList()->AddText(ImVec2(low.x + 32.0f * scale, low.y + 18.0f * scale),
	                                    theme().ink, message->c_str());
	ImGui::Dummy(ImVec2(high.x - low.x, high.y - low.y));
	if (pillButton("restart", ICON_RESTART, translate(Text::Restart, language), true, scale)) {
		game.handleRequest("POST", "/combat/restart", "");
	}
	ImGui::End();
}

// Hold the left button to keep throwing orbs at the cursor.
// 按住左鍵持續朝游標丟光彈。
void shootAtCursor(core::Game& game, const render::View& view) {
	const ImGuiIO& io = ImGui::GetIO();
	if (io.WantCaptureMouse || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
		return;
	}
	const glm::vec3 ray = screenRay(view, io.MousePos);
	const Json body = {{"origin", {view.eye.x, view.eye.y, view.eye.z}},
	                   {"direction", {ray.x, ray.y, ray.z}}};
	game.handleRequest("POST", "/combat/shoot", body.dump());
}

}  // namespace

void drawCombatView(core::Game& game, const render::View& view, Language language, float scale) {
	drawBars(game, view, scale);
	drawScore(game, language, scale);
	if (game.combat().isWon() || game.combat().isLost()) {
		drawResult(game, language, scale);
		return;
	}
	shootAtCursor(game, view);
	if (!ImGui::GetIO().WantCaptureMouse) {
		drawCrosshair(scale);
	}
}

}  // namespace ui
