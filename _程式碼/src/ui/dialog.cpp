// c++17 + dear imgui 1.93.1 + lucide 1.96.0
// Dialogue drawing with a typewriter effect.
// 含打字機效果的對話繪製。
#include "ui/dialog.h"

#include <algorithm>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <string>

namespace ui {
namespace {

using Json = nlohmann::json;

constexpr float CHARACTERS_PER_SECOND = 32.0f;

const char* const ICON_CONDUCTOR = "\ue2d8";
const char* const ICON_PLAYER = "\ue468";
const char* const ICON_KEEPER = "\ue0d2";
const char* const ICON_LAMP = "\ue1c2";
const char* const ICON_MORE = "\ue06d";

// Byte length of the first `count` UTF-8 characters.
// 前 count 個 UTF-8 字元的位元組長度。
size_t prefixBytes(const std::string& text, int count) {
	size_t index = 0;
	int characters = 0;
	while (index < text.size() && characters < count) {
		++index;
		while (index < text.size() && (static_cast<unsigned char>(text[index]) & 0xC0) == 0x80) {
			++index;
		}
		++characters;
	}
	return index;
}

const char* portraitIcon(const std::string& speaker) {
	if (speaker == "conductor") {
		return ICON_CONDUCTOR;
	}
	if (speaker == "keeper") {
		return ICON_KEEPER;
	}
	return ICON_PLAYER;
}

// Text centred on a point.
// 以某點為中心的文字。
void drawCentred(ImDrawList* list, const ImVec2& center, float size, ImU32 color,
                 const char* text) {
	const ImVec2 extent = ImGui::GetFont()->CalcTextSizeA(size, 10000.0f, 0.0f, text);
	const ImVec2 spot(center.x - extent.x * 0.5f, center.y - extent.y * 0.5f);
	list->AddText(ImGui::GetFont(), size, spot, color, text);
}

// Panel with portrait, name tag and wrapped text.
// 含頭像、名牌與自動換行文字的面板。
void drawPanel(const std::string& portrait, const std::string& speaker, const std::string& text,
               bool isDone, float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const float width = std::min(960.0f * scale, screen.x * 0.9f);
	const float height = 150.0f * scale;
	const ImVec2 low((screen.x - width) * 0.5f, screen.y - height - 22.0f * scale);
	const ImVec2 high(low.x + width, low.y + height);
	const float fontSize = ImGui::GetFontSize();

	list->AddRectFilled(low, high, IM_COL32(32, 20, 56, 232), 18.0f * scale);
	list->AddRect(low, high, IM_COL32(255, 190, 130, 255), 18.0f * scale, 2.5f * scale);

	const ImVec2 face(low.x + 74.0f * scale, low.y + height * 0.5f);
	list->AddCircleFilled(face, 46.0f * scale, IM_COL32(255, 176, 108, 255));
	drawCentred(list, face, fontSize * 2.4f, IM_COL32(44, 24, 60, 255), portraitIcon(portrait));

	const ImVec2 nameSize = ImGui::CalcTextSize(speaker.c_str());
	const ImVec2 tagLow(low.x + 140.0f * scale, low.y - 16.0f * scale);
	const ImVec2 tagHigh(tagLow.x + nameSize.x + 32.0f * scale,
	                     tagLow.y + nameSize.y + 12.0f * scale);
	list->AddRectFilled(tagLow, tagHigh, IM_COL32(255, 176, 108, 255), 12.0f * scale);
	list->AddText(ImVec2(tagLow.x + 16.0f * scale, tagLow.y + 6.0f * scale),
	              IM_COL32(44, 24, 60, 255), speaker.c_str());

	list->AddText(ImGui::GetFont(), fontSize * 1.2f,
	              ImVec2(low.x + 144.0f * scale, low.y + 36.0f * scale),
	              IM_COL32(255, 238, 222, 255), text.c_str(), nullptr, width - 180.0f * scale);
	if (!isDone) {
		return;
	}

	// The arrow bobs to invite a click.
	// 箭頭上下浮動提示可以繼續。
	const float bob = static_cast<float>(ImGui::GetTime() * 2.0);
	const float offset = 3.0f * scale * (bob - static_cast<int>(bob));
	drawCentred(list, ImVec2(high.x - 30.0f * scale, high.y - 26.0f * scale + offset),
	            fontSize * 1.4f, IM_COL32(255, 190, 130, 255), ICON_MORE);
}

// Lamp counter under the title.
// 標題下方的燈數。
void drawCounter(const Json& story, Language language, float scale) {
	const std::string label = std::string(ICON_LAMP) + "  " + translate(Text::Lamps, language) +
	                          " " + std::to_string(story.at("lit").get<int>()) + " / " +
	                          std::to_string(story.at("total").get<int>());
	const char* key = "en";
	if (language == Language::Chinese) {
		key = "zh";
	}
	const std::string goal = story.at("goal").at(key).get<std::string>();
	ImGui::GetForegroundDrawList()->AddText(ImVec2(24.0f * scale, 84.0f * scale),
	                                        IM_COL32(255, 238, 222, 230), goal.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(24.0f * scale, 60.0f * scale),
	                                        IM_COL32(255, 222, 160, 255), label.c_str());
}

// "Press E" bubble while a lamp is in reach.
// 燈在範圍內時的「按 E」泡泡。
void drawPrompt(Language language, float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const std::string label = std::string(ICON_LAMP) + "  " + translate(Text::LightLamp, language);
	const float fontSize = ImGui::GetFontSize() * 1.3f;
	const ImVec2 extent = ImGui::GetFont()->CalcTextSizeA(fontSize, 10000.0f, 0.0f, label.c_str());
	const float pulse = static_cast<float>(ImGui::GetTime() * 2.0);
	const float grow = 4.0f * scale * (pulse - static_cast<int>(pulse));
	const ImVec2 center(screen.x * 0.5f, screen.y - 130.0f * scale);
	const ImVec2 half(extent.x * 0.5f + 24.0f * scale + grow,
	                  extent.y * 0.5f + 12.0f * scale + grow);

	list->AddRectFilled(ImVec2(center.x - half.x, center.y - half.y),
	                    ImVec2(center.x + half.x, center.y + half.y), IM_COL32(255, 176, 108, 245),
	                    half.y);
	drawCentred(list, center, fontSize, IM_COL32(44, 24, 60, 255), label.c_str());
}

Json readStory(core::Game& game) {
	return Json::parse(game.handleRequest("GET", "/story", "").body);
}

}  // namespace

bool DialogBox::draw(core::Game& game, Language language, float scale) {
	const Json story = readStory(game);
	drawCounter(story, language, scale);
	if (!story.at("talking").get<bool>()) {
		shownLine = -1;
		if (story.at("canLight").get<bool>()) {
			drawPrompt(language, scale);
		}
		return false;
	}

	const int line = story.at("line").get<int>();
	if (line != shownLine) {
		shownLine = line;
		startTime = ImGui::GetTime();
		isFullyShown = false;
	}

	const char* key = "en";
	if (language == Language::Chinese) {
		key = "zh";
	}
	const std::string text = story.at("text").at(key).get<std::string>();
	int count = static_cast<int>((ImGui::GetTime() - startTime) * CHARACTERS_PER_SECOND);
	if (isFullyShown) {
		count = static_cast<int>(text.size());
	}
	const size_t bytes = prefixBytes(text, count);
	isFullyShown = bytes == text.size();

	drawPanel(story.at("portrait").get<std::string>(), story.at("speaker").at(key),
	          text.substr(0, bytes), isFullyShown, scale);
	return true;
}

void DialogBox::interact(core::Game& game) {
	if (!readStory(game).at("talking").get<bool>()) {
		game.handleRequest("POST", "/story/light", "");
		return;
	}
	if (!isFullyShown) {
		isFullyShown = true;
		return;
	}
	game.handleRequest("POST", "/story/advance", "");
}

}  // namespace ui
