// c++17 + dear imgui 1.93.1 + glm 1.0.3
// Screen-space helpers and effects.
// 螢幕空間的工具與效果。
#include "ui/overlay.h"

#include "ui/theme.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace ui {
namespace {

// Speed above which the effects appear, and where they are strongest.
// 效果開始出現與最強時的車速。
constexpr float CALM_SPEED = 9.0f;
constexpr float FULL_SPEED = 20.0f;

glm::mat4 viewProjection(const render::View& view) {
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const glm::mat4 projection =
	    glm::perspective(glm::radians(view.fieldOfView), size.x / size.y, 0.5f, 700.0f);
	return projection * glm::lookAt(view.eye, view.target, view.up);
}

// Dark gradient along the four edges narrows the field of view.
// 四邊漸層變暗，縮小周邊視野。
void drawVignette(float strength) {
	ImDrawList* list = ImGui::GetBackgroundDrawList();
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const ImU32 dark = IM_COL32(6, 4, 16, static_cast<int>(170.0f * strength));
	const ImU32 clear = IM_COL32(6, 4, 16, 0);
	const float wide = size.x * 0.18f;
	const float tall = size.y * 0.18f;
	list->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), ImVec2(wide, size.y), dark, clear, clear,
	                              dark);
	list->AddRectFilledMultiColor(ImVec2(size.x - wide, 0.0f), size, clear, dark, dark, clear);
	list->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), ImVec2(size.x, tall), dark, dark, clear,
	                              clear);
	list->AddRectFilledMultiColor(ImVec2(0.0f, size.y - tall), size, clear, clear, dark, dark);
}

// Streaks rushing out from the centre.
// 從中心向外竄的線條。
void drawSpeedLines(float strength, float scale) {
	ImDrawList* list = ImGui::GetBackgroundDrawList();
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const ImVec2 center(size.x * 0.5f, size.y * 0.45f);
	const ImU32 color = IM_COL32(255, 255, 255, static_cast<int>(150.0f * strength));
	const float time = static_cast<float>(ImGui::GetTime());
	for (int i = 0; i < 60; ++i) {
		const float angle = i * 2.39996f;
		const float phase = std::fmod(time * 2.2f + i * 0.37f, 1.0f);
		const float start = (0.34f + 0.34f * phase) * size.x;
		const float end = start + 90.0f * scale * strength;
		const ImVec2 along(std::cos(angle), std::sin(angle));
		list->AddLine(ImVec2(center.x + along.x * start, center.y + along.y * start),
		              ImVec2(center.x + along.x * end, center.y + along.y * end), color,
		              2.0f * scale);
	}
}

}  // namespace

bool projectToScreen(const render::View& view, const glm::vec3& point, ImVec2& screen) {
	const glm::vec4 clip = viewProjection(view) * glm::vec4(point, 1.0f);
	if (clip.w <= 0.1f) {
		return false;
	}
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	screen.x = (clip.x / clip.w * 0.5f + 0.5f) * size.x;
	screen.y = (0.5f - clip.y / clip.w * 0.5f) * size.y;
	return true;
}

void screenRay(const render::View& view, const ImVec2& screen, glm::vec3& origin,
               glm::vec3& direction) {
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const float x = screen.x / size.x * 2.0f - 1.0f;
	const float y = 1.0f - screen.y / size.y * 2.0f;
	const glm::mat4 inverse = glm::inverse(viewProjection(view));
	const glm::vec4 far = inverse * glm::vec4(x, y, 1.0f, 1.0f);
	origin = view.eye;
	direction = glm::normalize(glm::vec3(far) / far.w - view.eye);
}

void drawHeroTag(const core::Game& game, const render::View& view, Language language, float scale) {
	ImVec2 spot;
	const glm::vec3 above = game.heroPosition() + glm::vec3(0.0f, 1.3f, 0.0f);
	if (view.isFirstPerson || !projectToScreen(view, above, spot)) {
		return;
	}
	const char* label = translate(Text::HeroTag, language);
	const ImVec2 extent = ImGui::CalcTextSize(label);
	const ImVec2 half(extent.x * 0.5f + 10.0f * scale, extent.y * 0.5f + 3.0f * scale);
	const ImVec2 center(spot.x, spot.y - half.y - 8.0f * scale);
	ImDrawList* list = ImGui::GetBackgroundDrawList();
	list->AddRectFilled(ImVec2(center.x - half.x, center.y - half.y),
	                    ImVec2(center.x + half.x, center.y + half.y), theme().accent,
	                    theme().rounding * scale);
	list->AddTriangleFilled(ImVec2(center.x - 6.0f * scale, center.y + half.y),
	                        ImVec2(center.x + 6.0f * scale, center.y + half.y),
	                        ImVec2(center.x, center.y + half.y + 8.0f * scale), theme().accent);
	list->AddText(ImVec2(center.x - extent.x * 0.5f, center.y - extent.y * 0.5f), theme().accentInk,
	              label);
}

void drawSpeedEffect(const core::Game& game, float scale) {
	const float strength =
	    std::clamp((game.currentSpeed() - CALM_SPEED) / (FULL_SPEED - CALM_SPEED), 0.0f, 1.0f);
	if (strength <= 0.0f) {
		return;
	}
	if (game.isComfort()) {
		drawVignette(strength);
		return;
	}
	drawSpeedLines(strength, scale);
}

}  // namespace ui
