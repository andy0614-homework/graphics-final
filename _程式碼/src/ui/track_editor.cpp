// c++17 + dear imgui 1.93.1 + glm 1.0.3 + nlohmann/json 3.12.0
// Control point picking, dragging and track files; changes go through handleRequest.
// 控制點點選、拖曳與軌道檔案；修改一律走 handleRequest。
#include "ui/track_editor.h"

#include "ui/file_dialog.h"
#include "ui/overlay.h"
#include "ui/theme.h"

#include <algorithm>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <string>

namespace ui {
namespace {

using Json = nlohmann::json;

// How close the mouse must be to grab a point, in unscaled pixels.
// 滑鼠要多靠近才抓得到控制點（未縮放像素）。
constexpr float PICK_RADIUS = 16.0f;
constexpr float MARK_RADIUS = 10.0f;
// World height per pixel while Shift-dragging.
// 按住 Shift 拖曳時每像素的高度變化。
constexpr float HEIGHT_PER_PIXEL = 0.12f;

bool movePoint(core::Game& game, int index, const glm::vec3& position) {
	const Json body = {{"index", index}, {"position", {position.x, position.y, position.z}}};
	return game.handleRequest("PUT", "/track/point", body.dump()).code == 200;
}

}  // namespace

bool TrackEditor::isGrabbing() const {
	return isHeld;
}

void TrackEditor::release() {
	isHeld = false;
}

bool TrackEditor::editInView(core::Game& game, const render::View& view, float scale) {
	const int count = static_cast<int>(game.track().points().size());
	selected = std::clamp(selected, 0, count - 1);
	bool isChanged = false;
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::GetIO().WantCaptureMouse) {
		pick(game, view, scale);
	}
	if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
		isHeld = false;
	}
	if (isHeld) {
		isChanged = drag(game, view);
	}
	drawMarkers(game, view, scale);
	return isChanged;
}

void TrackEditor::pick(const core::Game& game, const render::View& view, float scale) {
	const ImVec2 mouse = ImGui::GetIO().MousePos;
	const int count = static_cast<int>(game.track().points().size());
	float nearest = PICK_RADIUS * scale;
	for (int i = 0; i < count; ++i) {
		ImVec2 spot;
		if (!projectToScreen(view, game.track().points()[i], spot)) {
			continue;
		}
		const float gap = glm::length(glm::vec2(spot.x - mouse.x, spot.y - mouse.y));
		if (gap < nearest) {
			nearest = gap;
			selected = i;
			isHeld = true;
		}
	}
}

bool TrackEditor::drag(core::Game& game, const render::View& view) {
	const ImGuiIO& io = ImGui::GetIO();
	if (io.MouseDelta.x == 0.0f && io.MouseDelta.y == 0.0f) {
		return false;
	}
	glm::vec3 position = game.track().points()[selected];
	if (io.KeyShift) {
		position.y -= io.MouseDelta.y * HEIGHT_PER_PIXEL;
		return movePoint(game, selected, position);
	}
	// Slide on the horizontal plane at the point's own height.
	// 在控制點自身高度的水平面上滑動。
	glm::vec3 origin(0.0f);
	glm::vec3 direction(0.0f);
	screenRay(view, io.MousePos, origin, direction);
	if (std::abs(direction.y) < 0.02f) {
		return false;
	}
	const float travelled = (position.y - origin.y) / direction.y;
	if (travelled <= 0.0f) {
		return false;
	}
	const glm::vec3 hit = origin + direction * travelled;
	return movePoint(game, selected, glm::vec3(hit.x, position.y, hit.z));
}

void TrackEditor::drawMarkers(const core::Game& game, const render::View& view, float scale) const {
	ImDrawList* list = ImGui::GetBackgroundDrawList();
	const int count = static_cast<int>(game.track().points().size());
	for (int i = 0; i < count; ++i) {
		ImVec2 spot;
		if (!projectToScreen(view, game.track().points()[i], spot)) {
			continue;
		}
		float radius = MARK_RADIUS * scale;
		ImU32 face = theme().panel;
		ImU32 ink = theme().ink;
		if (i == selected) {
			radius = radius * 1.6f;
			face = theme().accent;
			ink = theme().accentInk;
		}
		list->AddCircleFilled(spot, radius, face);
		list->AddCircle(spot, radius, theme().ink, 0, 2.0f * scale);
		const std::string label = std::to_string(i);
		const ImVec2 extent = ImGui::CalcTextSize(label.c_str());
		list->AddText(ImVec2(spot.x - extent.x * 0.5f, spot.y - extent.y * 0.5f), ink,
		              label.c_str());
	}
}

bool TrackEditor::drawPanel(core::Game& game, Language language, bool canEdit, float scale) {
	ImGui::Separator();
	bool isChanged = false;
	if (canEdit) {
		isChanged = drawPointRows(game, language, scale);
	}
	if (drawFileRows(game, language)) {
		isChanged = true;
	}
	return isChanged;
}

bool TrackEditor::drawPointRows(core::Game& game, Language language, float scale) {
	const int count = static_cast<int>(game.track().points().size());
	selected = std::clamp(selected, 0, count - 1);
	bool isChanged = false;

	ImGui::TextUnformatted(translate(Text::EditHint, language));
	ImGui::Text("%s %d / %d", translate(Text::PointIndex, language), selected, count - 1);
	glm::vec3 position = game.track().points()[selected];
	float values[3] = {position.x, position.y, position.z};
	ImGui::SetNextItemWidth(220.0f * scale);
	if (ImGui::DragFloat3(translate(Text::PointPosition, language), values, 0.2f, 0.0f, 0.0f,
	                      "%.1f")) {
		isChanged = movePoint(game, selected, glm::vec3(values[0], values[1], values[2]));
	}
	if (ImGui::Button(translate(Text::AddPoint, language))) {
		const Json body = {{"after", selected}};
		if (game.handleRequest("POST", "/track/point", body.dump()).code == 200) {
			++selected;
			isChanged = true;
		}
	}
	ImGui::SameLine();
	ImGui::BeginDisabled(count <= core::MIN_POINTS);
	if (ImGui::Button(translate(Text::RemovePoint, language))) {
		const Json body = {{"index", selected}};
		if (game.handleRequest("DELETE", "/track/point", body.dump()).code == 200) {
			isChanged = true;
		}
	}
	ImGui::EndDisabled();
	return isChanged;
}

bool TrackEditor::drawFileRows(core::Game& game, Language language) {
	bool isLoaded = false;
	if (ImGui::Button(translate(Text::SaveTrack, language))) {
		const std::string path = askTrackFile(true);
		if (!path.empty()) {
			const Json body = {{"path", path}};
			message = Text::TrackSaved;
			if (game.handleRequest("POST", "/track/save", body.dump()).code != 200) {
				message = Text::TrackFailed;
			}
			isMessageShown = true;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button(translate(Text::LoadTrack, language))) {
		const std::string path = askTrackFile(false);
		if (!path.empty()) {
			const Json body = {{"path", path}};
			isLoaded = game.handleRequest("POST", "/track/load", body.dump()).code == 200;
			message = Text::TrackLoaded;
			if (!isLoaded) {
				message = Text::TrackFailed;
			}
			isMessageShown = true;
		}
	}
	if (isMessageShown) {
		ImGui::SameLine();
		ImGui::TextUnformatted(translate(message, language));
	}
	return isLoaded;
}

}  // namespace ui
