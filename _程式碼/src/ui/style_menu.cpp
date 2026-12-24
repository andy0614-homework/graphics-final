// c++17 + dear imgui 1.93.1 + lucide 1.96.0
// Arc menu that picks the render style.
// 挑選畫面風格的圓弧選單。
#include "ui/style_menu.h"

#include "core/game.h"
#include "ui/theme.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace ui {
namespace {

constexpr float ARC_RADIUS = 134.0f;
constexpr float ITEM_RADIUS = 40.0f;
constexpr float HOVER_GROW = 3.0f;
constexpr float OPEN_SECONDS = 0.14f;
// Gap that keeps the menu window off the trigger button.
// 選單視窗與觸發按鈕之間的間距。
constexpr float TRIGGER_GAP = 20.0f;

struct Item {
	const char* id;
	const char* icon;
	Text text;
	float degrees;
};

// Same order as core::RenderStyle, spread left to right along the arc.
// 順序同 core::RenderStyle，沿圓弧由左到右排開。
const Item ITEMS[core::STYLE_COUNT] = {
    {"cartoon", "\ue1dd", Text::StyleCartoon, 150.0f},
    {"realistic", "\ue064", Text::StyleRealistic, 110.0f},
    {"ascii", "\ue181", Text::StyleAscii, 70.0f},
    {"pencil", "\ue1f9", Text::StylePencil, 30.0f},
};

// Icon above, name below, both centred in the disc.
// 上圖示下名稱，置中於圓鈕。
void drawContent(ImDrawList* list, const ImVec2& centre, const Item& item, const char* label,
                 ImU32 ink) {
	const float size = ImGui::GetFontSize();
	const float labelSize = size * 0.85f;
	const ImVec2 iconExtent = ImGui::CalcTextSize(item.icon);
	const ImVec2 labelExtent = ImGui::GetFont()->CalcTextSizeA(labelSize, 10000.0f, 0.0f, label);
	list->AddText(ImVec2(centre.x - iconExtent.x * 0.5f, centre.y - size), ink, item.icon);
	list->AddText(ImGui::GetFont(), labelSize,
	              ImVec2(centre.x - labelExtent.x * 0.5f, centre.y + size * 0.1f), ink, label);
}

// One round button; grows on hover and shrinks when pressed.
// 單一圓鈕；滑過放大、按下縮小。
bool discButton(const ImVec2& centre, float radius, const Item& item, const char* label,
                bool isSelected, float scale) {
	ImGui::SetCursorScreenPos(ImVec2(centre.x - radius, centre.y - radius));
	const bool isClicked = ImGui::InvisibleButton(item.id, ImVec2(radius * 2.0f, radius * 2.0f));
	float shown = radius;
	if (ImGui::IsItemHovered()) {
		shown = radius + HOVER_GROW * scale;
	}
	if (ImGui::IsItemActive()) {
		shown = radius - HOVER_GROW * scale;
	}
	ImDrawList* list = ImGui::GetWindowDrawList();
	drawDisc(list, centre, shown, isSelected, scale);
	ImU32 ink = theme().ink;
	if (isSelected) {
		ink = theme().accentInk;
	}
	drawContent(list, centre, item, label, ink);
	return isClicked;
}

}  // namespace

void StyleMenu::toggle() {
	isOpen = !isOpen;
	openAmount = 0.0f;
}

void StyleMenu::close() {
	isOpen = false;
}

void StyleMenu::openAtOnce() {
	isOpen = true;
	openAmount = 1.0f;
}

int StyleMenu::draw(const ImVec2& anchor, bool isTriggerHovered, int current, Language language,
                    float scale) {
	if (!isOpen) {
		return -1;
	}
	openAmount = std::min(openAmount + ImGui::GetIO().DeltaTime / OPEN_SECONDS, 1.0f);
	const float eased = 1.0f - (1.0f - openAmount) * (1.0f - openAmount);

	const float reach = (ARC_RADIUS + ITEM_RADIUS + HOVER_GROW * 2.0f) * scale;
	ImGui::SetNextWindowPos(ImVec2(anchor.x - reach, anchor.y - reach));
	ImGui::SetNextWindowSize(ImVec2(reach * 2.0f, reach - TRIGGER_GAP * scale));
	ImGui::Begin("##style_menu", nullptr,
	             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
	                 ImGuiWindowFlags_NoSavedSettings);

	int chosen = -1;
	bool isItemHovered = false;
	for (int i = 0; i < core::STYLE_COUNT; ++i) {
		const float angle = ITEMS[i].degrees * 3.14159265f / 180.0f;
		const float distance = ARC_RADIUS * scale * eased;
		const ImVec2 centre(anchor.x + std::cos(angle) * distance,
		                    anchor.y - std::sin(angle) * distance);
		const float radius = ITEM_RADIUS * scale * (0.5f + 0.5f * eased);
		if (discButton(centre, radius, ITEMS[i], translate(ITEMS[i].text, language), i == current,
		               scale)) {
			chosen = i;
		}
		if (ImGui::IsItemHovered()) {
			isItemHovered = true;
		}
	}
	ImGui::End();

	// A pick or a click anywhere else closes the menu.
	// 選定或點到別處就收起。
	const bool isClickedOutside =
	    ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !isItemHovered && !isTriggerHovered;
	if (chosen >= 0 || isClickedOutside) {
		close();
	}
	return chosen;
}

}  // namespace ui
