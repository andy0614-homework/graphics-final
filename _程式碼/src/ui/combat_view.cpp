// c++17 + dear imgui 1.93.1 + lucide 1.96.0
// Shooting mode drawing.
// 射擊模式繪製。
#include "ui/combat_view.h"

#include "ui/overlay.h"
#include "ui/theme.h"

#include <algorithm>
#include <cmath>
#include <imgui.h>

namespace ui {
namespace {

// Background of a key cap that is not lit.
// 未亮起的按鍵底色。
constexpr ImU32 KEY_DARK = IM_COL32(18, 16, 26, 215);

const char* const ICON_RESTART = "\ue148";

constexpr double NUMBER_SECONDS = 0.8;
constexpr double KILL_SECONDS = 2.5;
constexpr double STREAK_SECONDS = 2.0;
constexpr size_t MAX_KILL_LINES = 4;
constexpr double ARROW_SECONDS = 3.5;
constexpr double BANNER_SECONDS = 3.0;
// Pencil style draws bars by hand on paper.
// 鉛筆風格時血條改為紙上手繪。
constexpr int PENCIL_STYLE = static_cast<int>(core::RenderStyle::Pencil);
const ImU32 PAPER = IM_COL32(244, 240, 230, 255);
const ImU32 GRAPHITE = IM_COL32(56, 52, 60, 235);
bool isSketch = false;
// Darker than the thin bars so the white text stays readable.
// 比細血條深，白字才看得清楚。
constexpr ImU32 DEEP_GREEN = IM_COL32(34, 140, 70, 255);
constexpr ImU32 WARN_COLOR = IM_COL32(255, 205, 60, 255);
constexpr int SCOPE_SEGMENTS = 96;

// Green is friendly, red is enemy.
// 綠色是友方，紅色是敵方。
const ImU32 FRIEND_COLOR = IM_COL32(64, 214, 104, 255);
const ImU32 ENEMY_COLOR = IM_COL32(236, 66, 72, 255);
const ImU32 WHITE_TEXT = IM_COL32(255, 255, 255, 255);
const ImU32 SHADOW = IM_COL32(16, 12, 26, 230);

const char* pick(const core::CombatText& text, Language language) {
	if (language == Language::Chinese) {
		return text.chinese.c_str();
	}
	return text.english.c_str();
}

// Outlined text centred on a point.
// 以某點置中、帶陰影的文字。
void drawLabel(const ImVec2& center, float size, ImU32 color, const std::string& text) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 extent = ImGui::GetFont()->CalcTextSizeA(size, 10000.0f, 0.0f, text.c_str());
	const ImVec2 spot(center.x - extent.x * 0.5f, center.y - extent.y * 0.5f);
	list->AddText(ImGui::GetFont(), size, ImVec2(spot.x + 2.0f, spot.y + 2.0f), SHADOW,
	              text.c_str());
	list->AddText(ImGui::GetFont(), size, spot, color, text.c_str());
}

// One wobbly pencil line; the same seed always wobbles the same way.
// 一條手抖的鉛筆線；同一種子抖法固定。
void addPencilLine(ImDrawList* list, const ImVec2& from, const ImVec2& to, float seed,
                   float wobble) {
	constexpr int STEPS = 9;
	ImVec2 points[STEPS];
	for (int i = 0; i < STEPS; ++i) {
		const float t = static_cast<float>(i) / (STEPS - 1);
		points[i] =
		    ImVec2(from.x + (to.x - from.x) * t + std::sin(seed + i * 2.3f) * wobble,
			       from.y + (to.y - from.y) * t + std::sin(seed * 1.7f + i * 3.1f) * wobble);
	}
	list->AddPolyline(points, STEPS, GRAPHITE, 0, 1.6f);
}

// Paper, slanted colour hatching and a twice-drawn outline.
// 紙底、斜線上色，外框描兩次。
void drawSketchBar(const ImVec2& low, const ImVec2& high, float ratio, ImU32 color) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const float height = high.y - low.y;
	const float filled = low.x + (high.x - low.x) * std::clamp(ratio, 0.0f, 1.0f);
	list->AddRectFilled(low, high, PAPER, 3.0f);
	list->AddRectFilled(low, ImVec2(filled, high.y), (color & 0x00FFFFFF) | 0x70000000);
	list->PushClipRect(low, ImVec2(filled, high.y), true);
	for (float x = low.x - height; x < filled; x += 5.0f) {
		const float shake = std::sin(x * 0.7f) * 1.5f;
		list->AddLine(ImVec2(x + shake, high.y), ImVec2(x + height, low.y - shake), color, 2.0f);
	}
	list->PopClipRect();
	for (int pass = 0; pass < 2; ++pass) {
		const float seed = pass * 4.0f + 1.0f;
		const float over = 2.0f + pass * 2.0f;
		addPencilLine(list, ImVec2(low.x - over, low.y), ImVec2(high.x + over, low.y), seed, 1.2f);
		addPencilLine(list, ImVec2(high.x, low.y - 2.0f), ImVec2(high.x, high.y + 2.0f),
		              seed + 1.0f, 1.0f);
		addPencilLine(list, ImVec2(high.x + over, high.y), ImVec2(low.x - over, high.y),
		              seed + 2.0f, 1.2f);
		addPencilLine(list, ImVec2(low.x, high.y + 2.0f), ImVec2(low.x, low.y - 2.0f), seed + 3.0f,
		              1.0f);
	}
}

void drawHealthBar(const ImVec2& center, float width, float ratio, ImU32 color, float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 low(center.x - width * 0.5f, center.y - 6.0f * scale);
	const ImVec2 high(center.x + width * 0.5f, center.y + 6.0f * scale);
	if (isSketch) {
		drawSketchBar(low, high, ratio, color);
		return;
	}
	list->AddRectFilled(ImVec2(low.x - 2.0f, low.y - 2.0f), ImVec2(high.x + 2.0f, high.y + 2.0f),
	                    SHADOW, 7.0f * scale);
	list->AddRectFilled(low, ImVec2(low.x + width * ratio, high.y), color, 6.0f * scale);
}

struct BarValue {
	const char* name;
	float value;
	float full;
};

// A thick blood bar with its name and number inside.
// 粗血條，名稱與數字寫在條上。
void drawNumberBar(const ImVec2& center, float width, const BarValue& bar, float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const float half = 13.0f * scale;
	const ImVec2 low(center.x - width * 0.5f, center.y - half);
	const ImVec2 high(center.x + width * 0.5f, center.y + half);
	const std::string text = std::string(bar.name) + "  " +
	                         std::to_string(static_cast<int>(bar.value)) + " / " +
	                         std::to_string(static_cast<int>(bar.full));
	if (isSketch) {
		drawSketchBar(low, high, bar.value / bar.full, DEEP_GREEN);
		// A paper strip keeps the pencil writing readable over the hatching.
		// 紙條墊底，斜線上的字才看得清楚。
		const ImVec2 extent = ImGui::CalcTextSize(text.c_str());
		const ImVec2 spot(center.x - extent.x * 0.5f, center.y - extent.y * 0.5f);
		list->AddRectFilled(ImVec2(spot.x - 6.0f, spot.y),
		                    ImVec2(spot.x + extent.x + 6.0f, spot.y + extent.y),
		                    (PAPER & 0x00FFFFFF) | 0xD0000000, 4.0f);
		list->AddText(spot, GRAPHITE, text.c_str());
		return;
	}
	list->AddRectFilled(ImVec2(low.x - 3.0f, low.y - 3.0f), ImVec2(high.x + 3.0f, high.y + 3.0f),
	                    SHADOW, 6.0f * scale);
	list->AddRectFilled(low, ImVec2(low.x + width * bar.value / bar.full, high.y), DEEP_GREEN,
	                    4.0f * scale);
	drawLabel(center, ImGui::GetFontSize(), WHITE_TEXT, text);
}

// Enemy bars appear after the first hit; off-screen enemies get an edge arrow.
// 敵人被打中後才出現血條；畫面外的敵人在邊緣顯示箭頭。
void drawEnemyMarks(const core::Game& game, const render::View& view, float scale) {
	const core::Combat& fight = game.combat();
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const ImVec2 middle(size.x * 0.5f, size.y * 0.5f);
	const glm::vec3 forward = glm::normalize(view.target - view.eye);
	const glm::vec3 right = glm::normalize(glm::cross(forward, view.up));
	const glm::vec3 up = glm::cross(right, forward);
	for (const core::Enemy& enemy : fight.enemies()) {
		const core::EnemyType& type = fight.enemyTypes()[enemy.type];
		ImVec2 spot;
		const glm::vec3 above = enemy.position + glm::vec3(0.0f, type.radius + 1.4f, 0.0f);
		const bool isOnScreen = projectToScreen(view, above, spot) && spot.x > 0.0f &&
		                        spot.x < size.x && spot.y > 0.0f && spot.y < size.y;
		// Enemies near the screen edge or outside it also get an arrow.
		// 靠近畫面邊緣或在畫面外的敵人都給箭頭。
		const bool isCentral = isOnScreen && std::abs(spot.x - middle.x) < size.x * 0.4f &&
		                       std::abs(spot.y - middle.y) < size.y * 0.4f;
		if (isOnScreen) {
			// A shrinking bar warns that a blow is coming.
			// 縮短的黃條預告敵人即將出手。
			if (enemy.windUp > 0.0f) {
				const float left = 1.0f - enemy.windUp / core::ATTACK_WINDUP;
				drawLabel(ImVec2(spot.x, spot.y - 34.0f * scale), ImGui::GetFontSize() * 2.0f,
				          WARN_COLOR, "!");
				drawHealthBar(ImVec2(spot.x, spot.y - 14.0f * scale), 66.0f * scale, left,
				              WARN_COLOR, scale);
			}
			if (enemy.isHurt && enemy.type != core::BOSS_TYPE) {
				drawHealthBar(spot, 66.0f * scale, enemy.health / enemy.fullHealth, ENEMY_COLOR,
				              scale);
			}
		}
		if (isCentral) {
			continue;
		}
		const glm::vec3 to = enemy.position - view.eye;
		const float angle = std::atan2(-glm::dot(to, up), glm::dot(to, right));
		const ImVec2 along(std::cos(angle), std::sin(angle));
		const float ring = size.y * 0.3f;
		const ImVec2 tip(middle.x + along.x * (ring + 26.0f * scale),
		                 middle.y + along.y * (ring + 26.0f * scale));
		const ImVec2 base(middle.x + along.x * ring, middle.y + along.y * ring);
		ImGui::GetForegroundDrawList()->AddTriangleFilled(
		    tip, ImVec2(base.x - along.y * 13.0f * scale, base.y + along.x * 13.0f * scale),
		    ImVec2(base.x + along.y * 13.0f * scale, base.y - along.x * 13.0f * scale),
		    ENEMY_COLOR);
	}
}

// Hero and lighthouse health, both friendly.
// 主角與燈塔血量，都是友方。
void drawFriendBars(const core::Game& game, const render::View& view, Language language,
                    float scale) {
	const core::Combat& fight = game.combat();
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const float fontSize = ImGui::GetFontSize();
	const ImVec2 tower(size.x * 0.5f, 92.0f * scale);
	drawLabel(ImVec2(tower.x, tower.y - 18.0f * scale), fontSize, WHITE_TEXT,
	          translate(Text::Lighthouse, language));
	drawHealthBar(tower, 420.0f * scale, fight.towerHealth() / fight.towerMaxHealth(), FRIEND_COLOR,
	              scale);
	for (const core::Enemy& enemy : fight.enemies()) {
		if (enemy.type == core::BOSS_TYPE) {
			drawNumberBar(ImVec2(size.x * 0.5f, 128.0f * scale), 520.0f * scale,
			              {pick(fight.enemyTypes()[enemy.type].name, language), enemy.health,
			               enemy.fullHealth},
			              scale);
		}
	}
	ImVec2 onTower;
	if (projectToScreen(view, game.towerPosition() + glm::vec3(0.0f, 9.0f, 0.0f), onTower)) {
		drawNumberBar(
		    onTower, 190.0f * scale,
		    {translate(Text::Lighthouse, language), fight.towerHealth(), fight.towerMaxHealth()},
		    scale);
	}
	const ImVec2 hero(190.0f * scale, size.y - 46.0f * scale);
	drawNumberBar(hero, 320.0f * scale,
	              {translate(Text::Health, language), fight.heroHealth(), fight.heroMaxHealth()},
	              scale);
}

// Green bars over the people who have been bitten.
// 被咬過的遊客頭上顯示綠色血條。
void drawPeopleBars(const core::Game& game, const render::View& view, float scale) {
	const std::vector<float>& beach = game.combat().people();
	for (size_t i = 0; i < beach.size(); ++i) {
		if (beach[i] <= 0.0f || beach[i] >= core::PERSON_HEALTH) {
			continue;
		}
		const glm::vec3 spot = core::beachSpot(game.towerPosition(), static_cast<int>(i));
		ImVec2 screen;
		if (projectToScreen(view, spot + glm::vec3(0.0f, 3.0f, 0.0f), screen)) {
			drawHealthBar(screen, 60.0f * scale, beach[i] / core::PERSON_HEALTH, FRIEND_COLOR,
			              scale);
		}
	}
}

// Level, phase and enemies left, in the card under the title.
// 標題下方顯示關卡、階段與剩餘敵人。
void drawStatus(const core::Game& game, Language language, float scale) {
	const core::Combat& fight = game.combat();
	const std::string level =
	    std::string(translate(Text::Level, language)) + " " + std::to_string(fight.level()) +
	    " / " + std::to_string(fight.levelCount()) + "    " + translate(Text::People, language) +
	    " " + std::to_string(fight.peopleLeft()) + " / " + std::to_string(core::BEACH_PEOPLE);
	Text phase = Text::PhaseRush;
	if (fight.phase() == core::CombatPhase::Defend) {
		phase = Text::PhaseDefend;
	}
	std::string second = translate(phase, language);
	if (fight.phase() == core::CombatPhase::Defend) {
		second += "  " + std::string(translate(Text::Remaining, language)) + " " +
		          std::to_string(fight.remaining());
	}
	ImDrawList* list = ImGui::GetForegroundDrawList();
	list->AddText(ImVec2(24.0f * scale, 60.0f * scale), theme().ink, level.c_str());
	list->AddText(ImVec2(24.0f * scale, 84.0f * scale), theme().ink, second.c_str());
	if (fight.faults() > 0) {
		const ImVec2 screen = ImGui::GetIO().DisplaySize;
		const std::string power = std::string(translate(Text::FaultsLeft, language)) + " x" +
		                          std::to_string(fight.faults());
		drawLabel(ImVec2(screen.x * 0.5f, 158.0f * scale), ImGui::GetFontSize() * 1.2f, WARN_COLOR,
		          power);
	}
	if (fight.phase() == core::CombatPhase::Cleared) {
		const ImVec2 size = ImGui::GetIO().DisplaySize;
		drawLabel(ImVec2(size.x * 0.5f, size.y * 0.3f), ImGui::GetFontSize() * 2.4f, WHITE_TEXT,
		          translate(Text::PhaseCleared, language));
	}
}

// Four numbered weapon slots at the bottom.
// 下方四格有編號的武器欄。
void drawSlots(const core::Game& game, Language language, float scale) {
	const core::Combat& fight = game.combat();
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const float width = 118.0f * scale;
	const float height = 44.0f * scale;
	const float gap = 10.0f * scale;
	const int count = static_cast<int>(fight.weapons().size());
	float left = (size.x - count * width - (count - 1) * gap) * 0.5f;
	for (int i = 0; i < count; ++i) {
		const bool isHeld = i == fight.weaponIndex();
		ImVec2 low(left, size.y - height - 18.0f * scale);
		if (isHeld) {
			low.y -= 8.0f * scale;
		}
		const ImVec2 high(low.x + width, low.y + height);
		ImU32 fill = theme().panel;
		ImU32 ink = theme().ink;
		if (isHeld) {
			fill = theme().accent;
			ink = theme().accentInk;
		}
		list->AddRectFilled(low, high, fill, theme().rounding * scale);
		const std::string label =
		    std::to_string(i + 1) + "  " + pick(fight.weapons()[i].name, language);
		const ImVec2 extent = ImGui::CalcTextSize(label.c_str());
		list->AddText(ImVec2(low.x + (width - extent.x) * 0.5f, low.y + (height - extent.y) * 0.5f),
		              ink, label.c_str());
		left += width + gap;
	}
}

// One bullet: a case with a pointed tip; spent ones are only outlined.
// 一顆子彈：彈殼加尖頭；打掉的只剩外框。
void drawBullet(const ImVec2& low, float width, float height, bool isLoaded) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 neck(low.x, low.y + height * 0.34f);
	const ImVec2 high(low.x + width, low.y + height);
	const ImVec2 point(low.x + width * 0.5f, low.y);
	const ImVec2 right(high.x, neck.y);
	if (!isLoaded) {
		list->AddRect(neck, high, (theme().ink & 0x00FFFFFF) | 0x60000000);
		return;
	}
	list->AddRectFilled(neck, high, IM_COL32(214, 160, 52, 255), 1.0f);
	list->AddTriangleFilled(point, right, neck, IM_COL32(186, 98, 62, 255));
	list->AddRect(neck, high, GRAPHITE, 1.0f);
}

// Weapon name, count, a bullet per round and the reload progress, bottom right.
// 右下角：武器名稱、彈數、逐顆子彈圖示與換彈進度。
void drawAmmoPanel(const core::Game& game, Language language, float scale) {
	const core::Combat& fight = game.combat();
	const core::Weapon& weapon = fight.weapons()[fight.weaponIndex()];
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const ImVec2 high(size.x - 18.0f * scale, size.y - 18.0f * scale);
	const ImVec2 low(high.x - 252.0f * scale, high.y - 108.0f * scale);
	ImDrawList* list = ImGui::GetForegroundDrawList();
	drawFrame(list, low, high, scale);
	const ImVec2 corner(low.x + 14.0f * scale, low.y + 10.0f * scale);
	list->AddText(corner, theme().ink, pick(weapon.name, language));
	if (weapon.magazine == 0) {
		list->AddText(ImVec2(corner.x, corner.y + 34.0f * scale), theme().ink,
		              translate(Text::Melee, language));
		return;
	}
	float progress = 1.0f;
	int shown = fight.ammo();
	if (fight.reloadLeft() > 0.0f) {
		progress = 1.0f - fight.reloadLeft() / weapon.reloadSeconds;
		// The rounds fill back in once the new magazine is in.
		// 新彈匣插入後子彈圖示補回。
		shown = 0;
		if (progress > 0.68f) {
			shown = weapon.magazine;
		}
	}
	// Rounds in the gun, then what is left to reload with; "--" never runs out.
	// 彈匣內發數／備彈；「--」代表無限。
	std::string spare = "--";
	if (fight.reserveAmmo() >= 0) {
		spare = std::to_string(fight.reserveAmmo());
	}
	const std::string count = std::to_string(shown) + " / " + spare;
	const float big = ImGui::GetFontSize() * 1.5f;
	const float wide = ImGui::GetFont()->CalcTextSizeA(big, 10000.0f, 0.0f, count.c_str()).x;
	list->AddText(ImGui::GetFont(), big,
	              ImVec2(high.x - 14.0f * scale - wide, low.y + 6.0f * scale), theme().ink,
	              count.c_str());

	// Two rows at most: big magazines pack the bullets closer.
	// 最多兩排：大彈匣就把子彈排密一點。
	const int perRow = std::max(15, (weapon.magazine + 1) / 2);
	const float step = 225.0f / perRow * scale;
	for (int i = 0; i < weapon.magazine; ++i) {
		const ImVec2 spot(corner.x + (i % perRow) * step,
		                  low.y + 40.0f * scale + (i / perRow) * 28.0f * scale);
		drawBullet(spot, std::min(9.0f * scale, step - 2.0f * scale), 24.0f * scale, i < shown);
	}
	if (fight.reloadLeft() > 0.0f) {
		const ImVec2 left(low.x, low.y - 14.0f * scale);
		list->AddRectFilled(left, ImVec2(high.x, left.y + 8.0f * scale), SHADOW, 4.0f);
		list->AddRectFilled(left,
		                    ImVec2(left.x + (high.x - left.x) * progress, left.y + 8.0f * scale),
		                    WARN_COLOR, 4.0f);
		drawLabel(ImVec2(size.x * 0.5f, size.y * 0.5f + 46.0f * scale), ImGui::GetFontSize() * 1.3f,
		          WHITE_TEXT, translate(Text::Reloading, language));
	}
}

void drawCrosshair(float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const ImVec2 middle(size.x * 0.5f, size.y * 0.5f);
	const float gap = 6.0f * scale;
	const float end = 16.0f * scale;
	const ImVec2 arms[4] = {ImVec2(1.0f, 0.0f), ImVec2(-1.0f, 0.0f), ImVec2(0.0f, 1.0f),
	                        ImVec2(0.0f, -1.0f)};
	for (const ImVec2& arm : arms) {
		const ImVec2 from(middle.x + arm.x * gap, middle.y + arm.y * gap);
		const ImVec2 to(middle.x + arm.x * end, middle.y + arm.y * end);
		list->AddLine(from, to, SHADOW, 5.0f * scale);
		list->AddLine(from, to, WHITE_TEXT, 2.0f * scale);
	}
	list->AddCircleFilled(middle, 2.0f * scale, ENEMY_COLOR);
}

// Black surround and fine cross lines.
// 黑色外框與細十字線。
void drawScope(float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const ImVec2 middle(size.x * 0.5f, size.y * 0.5f);
	const float radius = size.y * 0.42f;
	const ImU32 black = IM_COL32(4, 4, 8, 255);
	// The surround is a ring of quads reaching past the screen corners.
	// 外框用一圈四邊形拼成，超出螢幕角落。
	for (int i = 0; i < SCOPE_SEGMENTS; ++i) {
		const float from = 6.2831853f * i / SCOPE_SEGMENTS;
		const float to = 6.2831853f * (i + 1) / SCOPE_SEGMENTS;
		const ImVec2 first(std::cos(from), std::sin(from));
		const ImVec2 second(std::cos(to), std::sin(to));
		list->AddQuadFilled(ImVec2(middle.x + first.x * radius, middle.y + first.y * radius),
		                    ImVec2(middle.x + first.x * size.x, middle.y + first.y * size.x),
		                    ImVec2(middle.x + second.x * size.x, middle.y + second.y * size.x),
		                    ImVec2(middle.x + second.x * radius, middle.y + second.y * radius),
		                    black);
	}
	list->AddCircle(middle, radius, black, 128, 10.0f * scale);
	list->AddLine(ImVec2(middle.x - radius, middle.y), ImVec2(middle.x + radius, middle.y), black,
	              2.0f * scale);
	list->AddLine(ImVec2(middle.x, middle.y - radius), ImVec2(middle.x, middle.y + radius), black,
	              2.0f * scale);
	list->AddCircleFilled(middle, 3.0f * scale, ENEMY_COLOR);
}

// Result panel with a restart button.
// 勝敗面板與再玩一次按鈕。
void drawResult(core::Game& game, Language language, float scale) {
	const core::Combat& fight = game.combat();
	const char* message = pick(fight.loseText(), language);
	if (fight.phase() == core::CombatPhase::Won) {
		message = pick(fight.winText(), language);
	}
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.45f), ImGuiCond_Always,
	                        ImVec2(0.5f, 0.5f));
	ImGui::Begin("##result", nullptr,
	             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
	                 ImGuiWindowFlags_AlwaysAutoResize);
	const ImVec2 size = ImGui::CalcTextSize(message);
	const ImVec2 low = ImGui::GetCursorScreenPos();
	const ImVec2 high(low.x + size.x + 64.0f * scale, low.y + size.y + 36.0f * scale);
	drawFrame(ImGui::GetWindowDrawList(), low, high, scale);
	ImGui::GetWindowDrawList()->AddText(ImVec2(low.x + 32.0f * scale, low.y + 18.0f * scale),
	                                    theme().ink, message);
	ImGui::Dummy(ImVec2(high.x - low.x, high.y - low.y));
	if (pillButton("restart", ICON_RESTART, translate(Text::Restart, language), true, scale)) {
		game.handleRequest("POST", "/combat/restart", "");
	}
	ImGui::End();
}

}  // namespace

void CombatView::add(const std::vector<core::CombatEvent>& events) {
	const double now = ImGui::GetTime();
	for (const core::CombatEvent& event : events) {
		if (event.kind == core::CombatEventKind::HeroHit) {
			hurtTime = now;
			hurtFrom = event.from;
			continue;
		}
		if (event.kind == core::CombatEventKind::Supply) {
			supplyTime = now;
			continue;
		}
		if (event.kind == core::CombatEventKind::PowerCut) {
			railTime = now;
			continue;
		}
		// The other rail events show in the world itself.
		// 其餘軌道事件看場景就知道。
		if (event.kind == core::CombatEventKind::Explosion ||
		    event.kind == core::CombatEventKind::JumpGood ||
		    event.kind == core::CombatEventKind::JumpMiss ||
		    event.kind == core::CombatEventKind::ForkAhead ||
		    event.kind == core::CombatEventKind::Repair ||
		    event.kind == core::CombatEventKind::RepairMissed) {
			continue;
		}
		if (event.kind == core::CombatEventKind::PersonHit) {
			beachTime = now;
			continue;
		}
		if (event.kind == core::CombatEventKind::BossArrive) {
			bossTime = now;
			continue;
		}
		const bool isKill = event.kind == core::CombatEventKind::Kill;
		if (!isKill && event.kind != core::CombatEventKind::Hit) {
			continue;
		}
		numbers.push_back({event.position, event.damage, now, event.isCritical});
		if (!isKill) {
			continue;
		}
		int streak = 1;
		if (!kills.empty() && now - kills.back().born < STREAK_SECONDS) {
			streak = kills.back().streak + 1;
		}
		kills.push_back({event.type, now, event.isCritical, streak});
		if (kills.size() > MAX_KILL_LINES) {
			kills.erase(kills.begin());
		}
	}
}

// Damage numbers float up from where the hit landed.
// 傷害數字從命中處往上飄。
void CombatView::drawNumbers(const render::View& view, float scale) {
	const double now = ImGui::GetTime();
	const auto isOld = [now](const Number& number) { return now - number.born > NUMBER_SECONDS; };
	numbers.erase(std::remove_if(numbers.begin(), numbers.end(), isOld), numbers.end());
	for (const Number& number : numbers) {
		const float age = static_cast<float>(now - number.born);
		ImVec2 spot;
		if (!projectToScreen(view, number.position, spot)) {
			continue;
		}
		spot.y -= (30.0f + age * 70.0f) * scale;
		float size = ImGui::GetFontSize() * 1.5f;
		ImU32 color = WHITE_TEXT;
		if (number.isCritical) {
			size = ImGui::GetFontSize() * 2.2f;
			color = IM_COL32(255, 214, 72, 255);
		}
		drawLabel(spot, size, color, std::to_string(static_cast<int>(number.damage)));
	}
}

// "Killed X" lines beside the crosshair.
// 準星旁的「擊落 X」訊息。
void CombatView::drawKills(const core::Game& game, Language language, float scale) {
	const double now = ImGui::GetTime();
	const auto isOld = [now](const Kill& kill) { return now - kill.born > KILL_SECONDS; };
	kills.erase(std::remove_if(kills.begin(), kills.end(), isOld), kills.end());
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	float line = size.y * 0.58f;
	for (const Kill& kill : kills) {
		std::string text = std::string(translate(Text::Killed, language)) + " " +
		                   pick(game.combat().enemyTypes()[kill.type].name, language);
		if (kill.isCritical) {
			text += "  " + std::string(translate(Text::Headshot, language));
		}
		if (kill.streak > 1) {
			text += "  " + std::string(translate(Text::Streak, language)) + " x" +
			        std::to_string(kill.streak);
		}
		drawLabel(ImVec2(size.x * 0.5f + 190.0f * scale, line), ImGui::GetFontSize() * 1.1f,
		          IM_COL32(255, 238, 205, 255), text);
		line += 28.0f * scale;
	}
}

// Red edges when the hero is hit.
// 主角受傷時畫面邊緣泛紅。
void CombatView::drawFlash(float scale) {
	const float age = static_cast<float>(ImGui::GetTime() - hurtTime);
	if (age > 0.5f) {
		return;
	}
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const int alpha = static_cast<int>(110.0f * (1.0f - age * 2.0f));
	ImGui::GetBackgroundDrawList()->AddRect(ImVec2(0.0f, 0.0f), size, IM_COL32(220, 20, 30, alpha),
	                                        0.0f, 46.0f * scale);
}

void CombatView::drawHurtArrow(const render::View& view, Language language, float scale) {
	const float age = static_cast<float>(ImGui::GetTime() - hurtTime);
	if (age > ARROW_SECONDS) {
		return;
	}
	const glm::vec3 forward = glm::normalize(view.target - view.eye);
	const glm::vec3 right = glm::normalize(glm::cross(forward, view.up));
	const glm::vec3 to = hurtFrom - view.eye;
	// Up on the screen means ahead, down means behind.
	// 箭頭朝上代表前方、朝下代表背後。
	const float angle = std::atan2(glm::dot(to, right), glm::dot(to, forward));
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const ImVec2 middle(size.x * 0.5f, size.y * 0.5f);
	const float radius = size.y * 0.36f;
	const float fade = std::min((static_cast<float>(ARROW_SECONDS) - age) * 1.5f, 1.0f);
	const ImU32 red = IM_COL32(236, 40, 48, static_cast<int>(230.0f * fade));
	// Screen angles start at the right, ours start at the top.
	// 螢幕角度從右方起算，這裡從上方起算。
	const float centre = angle - 1.5707963f;
	ImDrawList* list = ImGui::GetForegroundDrawList();
	list->PathArcTo(middle, radius, centre - 0.45f, centre + 0.45f, 24);
	list->PathStroke(red, 0, 22.0f * scale);
	Text side = Text::DirectionAhead;
	if (std::fabs(angle) > 2.35f) {
		side = Text::DirectionBehind;
	} else if (angle > 0.6f) {
		side = Text::DirectionRight;
	} else if (angle < -0.6f) {
		side = Text::DirectionLeft;
	}
	const float inner = radius + 48.0f * scale;
	const ImVec2 spot(middle.x + std::cos(centre) * inner, middle.y + std::sin(centre) * inner);
	drawLabel(spot, ImGui::GetFontSize() * 1.7f, red, translate(side, language));
}

void CombatView::drawBossBanner() {
	const float age = static_cast<float>(ImGui::GetTime() - bossTime);
	if (age > BANNER_SECONDS) {
		return;
	}
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const float slide =
	    std::min(std::min(age, static_cast<float>(BANNER_SECONDS) - age) * 3.0f, 1.0f);
	const float height = size.y * 0.09f * slide;
	const ImU32 dark = IM_COL32(12, 10, 18, 235);
	ImDrawList* list = ImGui::GetBackgroundDrawList();
	list->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(size.x, height), dark);
	list->AddRectFilled(ImVec2(0.0f, size.y - height), size, dark);
}

// A lightning bolt over the side that leads to the broken box.
// 通往故障電箱那側的閃電。
void CombatView::drawRounds(const ImVec2& spot, float size, ImU32 color) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	for (int i = -1; i <= 1; ++i) {
		const float x = spot.x + i * 8.0f * size;
		list->AddRectFilled(ImVec2(x - 2.5f * size, spot.y - 4.0f * size),
		                    ImVec2(x + 2.5f * size, spot.y + 10.0f * size), color, 1.0f);
		list->AddTriangleFilled(ImVec2(x - 2.5f * size, spot.y - 5.0f * size),
		                        ImVec2(x + 2.5f * size, spot.y - 5.0f * size),
		                        ImVec2(x, spot.y - 11.0f * size), color);
	}
}

void CombatView::drawBolt(const ImVec2& spot, float size, ImU32 color) {
	const ImVec2 shape[] = {{13, 2}, {3, 14}, {12, 14}, {11, 22}, {21, 10}, {12, 10}};
	ImDrawList* list = ImGui::GetForegroundDrawList();
	for (const ImVec2& point : shape) {
		list->PathLineTo(
		    ImVec2(spot.x + (point.x - 12.0f) * size, spot.y + (point.y - 12.0f) * size));
	}
	list->PathStroke(color, ImDrawFlags_Closed, 2.5f * size);
}

// Burst ring and sparks that fly out from a tap.
// 敲擊時向外炸開的圓環與火花。
void CombatView::drawBurst(const ImVec2& spot, float done, float reach, ImU32 color, float scale) {
	ImDrawList* list = ImGui::GetForegroundDrawList();
	const int alpha = static_cast<int>((1.0f - done) * 255.0f);
	const ImU32 faded = (color & 0x00FFFFFF) | (static_cast<ImU32>(alpha) << 24);
	const float radius = (30.0f + reach * done) * scale;
	list->AddCircle(spot, radius, faded, 48, 8.0f * (1.0f - done) * scale + 1.0f);
	for (int i = 0; i < 12; ++i) {
		const float angle = i * 0.5235988f;
		const ImVec2 way(std::cos(angle), std::sin(angle));
		const ImVec2 near(spot.x + way.x * radius * 1.15f, spot.y + way.y * radius * 1.15f);
		const ImVec2 far(spot.x + way.x * radius * 1.5f, spot.y + way.y * radius * 1.5f);
		list->AddLine(near, far, faded, 4.0f * scale);
	}
}

// The fuse box is mashed: the cap jumps, heats up and bursts, then ticks off.
// 電箱連打：按鍵彈跳、越敲越熱、炸開，完成打勾。
void CombatView::drawRepair(const core::Game& game, const ImVec2& spot, float scale) {
	const double now = ImGui::GetTime();
	const int taps = game.fork().tapCount();
	if (taps > shownTaps) {
		tapTime = now;
	}
	shownTaps = taps;
	const float age = static_cast<float>(now - tapTime);
	ImU32 heat = WARN_COLOR;
	if (taps > core::Fork::TAPS * 2 / 3) {
		heat = IM_COL32(255, 80, 60, 255);
	} else if (taps > core::Fork::TAPS / 3) {
		heat = IM_COL32(255, 145, 40, 255);
	}
	const ImU32 done = IM_COL32(80, 230, 120, 255);
	const float left = game.repairPrompt();
	if (left > 0.0f) {
		const float pop = std::max(1.0f - age * 5.0f, 0.0f);
		ImDrawList* list = ImGui::GetForegroundDrawList();
		// Arrows squeeze inwards again and again: keep tapping.
		// 箭頭反覆向內擠：快連打。
		const float squeeze = static_cast<float>(std::fmod(now * 3.0, 1.0));
		const float out = (92.0f - 24.0f * squeeze) * scale;
		for (int way : {-1, 1}) {
			const float tip = spot.x + way * out;
			const float back = tip + way * 20.0f * scale;
			list->AddTriangleFilled(ImVec2(tip, spot.y), ImVec2(back, spot.y - 16.0f * scale),
			                        ImVec2(back, spot.y + 16.0f * scale), heat);
		}
		ImU32 fill = KEY_DARK;
		if (pop > 0.0f) {
			fill = heat;
		}
		drawKey(spot, "E", left, heat, fill, scale * (1.0f + 0.5f * pop));
		if (taps > 0) {
			drawLabel(ImVec2(spot.x, spot.y - 78.0f * scale), ImGui::GetFontSize() * (1.8f + pop),
			          heat, "x" + std::to_string(taps));
		}
		// One dot for each tap still to make.
		// 每下敲擊一顆點。
		for (int i = 0; i < core::Fork::TAPS; ++i) {
			const float place = i - (core::Fork::TAPS - 1) * 0.5f;
			const ImVec2 dot(spot.x + place * 22.0f * scale, spot.y + 68.0f * scale);
			ImU32 color = IM_COL32(90, 86, 100, 230);
			if (i < taps) {
				color = heat;
			}
			list->AddCircleFilled(dot, 8.0f * scale, color);
		}
	}
	if (taps >= core::Fork::TAPS && age < 0.7f) {
		drawBurst(spot, age / 0.7f, 200.0f, done, scale);
		ImDrawList* list = ImGui::GetForegroundDrawList();
		list->PathLineTo(ImVec2(spot.x - 28.0f * scale, spot.y));
		list->PathLineTo(ImVec2(spot.x - 8.0f * scale, spot.y + 20.0f * scale));
		list->PathLineTo(ImVec2(spot.x + 30.0f * scale, spot.y - 22.0f * scale));
		list->PathStroke(done, 0, 10.0f * scale);
	} else if (taps > 0 && age < 0.3f) {
		drawBurst(spot, age / 0.3f, 60.0f + 9.0f * taps, heat, scale);
	}
}

// A key cap inside a ring that empties as the time runs out.
// 按鍵帽外圈隨時間縮短。
void CombatView::drawKey(const ImVec2& spot, const char* key, float left, ImU32 color, ImU32 fill,
                         float scale) {
	ImFont* font = ImGui::GetFont();
	const float height = ImGui::GetFontSize() * 1.8f;
	const ImVec2 text = font->CalcTextSizeA(height, FLT_MAX, 0.0f, key);
	const float half = 30.0f * scale;
	const float wide = std::max(half, text.x * 0.5f + 14.0f * scale);
	ImDrawList* list = ImGui::GetForegroundDrawList();
	// Dark letters on a lit cap, white on a dark one.
	// 亮底用深色字、暗底用白字。
	ImU32 letter = IM_COL32(255, 255, 255, 255);
	if (fill != KEY_DARK) {
		letter = IM_COL32(18, 16, 26, 255);
	}
	const ImVec2 from(spot.x - wide, spot.y - half);
	const ImVec2 to(spot.x + wide, spot.y + half);
	list->AddRectFilled(from, to, fill, 10.0f * scale);
	list->AddRect(from, to, color, 10.0f * scale, 0, 3.0f * scale);
	list->AddText(font, height, ImVec2(spot.x - text.x * 0.5f, spot.y - text.y * 0.5f), letter,
	              key);
	// The ring starts at the top and runs clockwise.
	// 圓環從正上方順時針。
	const float top = -1.5707963f;
	list->PathArcTo(spot, wide + 14.0f * scale, top, top + 6.2831853f * left, 48);
	list->PathStroke(color, 0, 5.0f * scale);
}

// Key prompts only, no sentences; the circuit warning stays so the goal is known.
// 只提示按鍵、不用句子；保留停電訊息讓目的清楚。
void CombatView::drawRails(const core::Game& game, Language language, float scale) {
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const ImVec2 middle(size.x * 0.5f, size.y * 0.76f);
	const float jumping = game.jumpPrompt();
	if (jumping > 0.0f) {
		drawKey(middle, "SPACE", jumping, WARN_COLOR, KEY_DARK, scale);
	}
	const float low = game.duckPrompt();
	if (low > 0.0f) {
		drawKey(middle, "C", low, WARN_COLOR, KEY_DARK, scale);
	}
	drawRepair(game, middle, scale);
	// A burst over the ammunition panel when a box is taken.
	// 拿到彈藥箱時彈藥欄炸一圈。
	const float since = static_cast<float>(ImGui::GetTime() - supplyTime);
	if (since < 0.7f) {
		const ImVec2 panel(size.x - 144.0f * scale, size.y - 72.0f * scale);
		drawBurst(panel, since / 0.7f, 120.0f, IM_COL32(120, 210, 130, 255), scale);
		drawRounds(ImVec2(panel.x, panel.y - 90.0f * scale), 2.4f * scale,
		           IM_COL32(120, 210, 130, 255));
	}
	const float choosing = game.forkPrompt();
	if (choosing > 0.0f && choosing < 0.55f) {
		const core::Fork& fork = game.fork();
		for (int side : {core::FORK_LEFT, core::FORK_RIGHT}) {
			const char* key = "A";
			if (side == core::FORK_RIGHT) {
				key = "D";
			}
			const bool isFault = side == fork.faultSide();
			const bool isChosen = fork.isPicked() && side == fork.side();
			// Nothing is lit until a key is pressed; then only that cap.
			// 沒按之前都不亮；按哪邊就哪邊亮。
			ImU32 ring = IM_COL32(150, 146, 162, 255);
			if (isFault) {
				ring = WARN_COLOR;
			}
			ImU32 fill = KEY_DARK;
			float grow = scale;
			if (isChosen) {
				fill = IM_COL32(80, 230, 120, 255);
				ring = fill;
				grow = scale * 1.35f;
			}
			const ImVec2 spot(size.x * (0.5f + 0.22f * side), size.y * 0.76f);
			drawKey(spot, key, choosing / 0.55f, ring, fill, grow);
			if (isFault) {
				drawBolt(ImVec2(spot.x, spot.y - 72.0f * scale), 1.7f * scale, ring);
			} else {
				drawRounds(ImVec2(spot.x, spot.y - 72.0f * scale), 1.7f * scale,
				           IM_COL32(120, 210, 130, 255));
			}
		}
	}
	if (ImGui::GetTime() - railTime < 1.6) {
		drawLabel(ImVec2(size.x * 0.5f, size.y * 0.37f), ImGui::GetFontSize() * 1.8f, WARN_COLOR,
		          translate(Text::PowerCut, language));
	}
}

void CombatView::drawCombo(const core::Game& game, Language language, float scale) {
	const double now = ImGui::GetTime();
	const int combo = game.combat().combo();
	if (combo > shownCombo) {
		comboTime = now;
		if (combo / 5 > shownCombo / 5) {
			cheerTime = now;
		}
	}
	shownCombo = combo;
	if (combo < 2) {
		return;
	}
	// Hotter colours as the chain grows.
	// 連越多顏色越熱。
	ImU32 color = WARN_COLOR;
	if (combo >= 20) {
		color = IM_COL32(255, 90, 215, 255);
	} else if (combo >= 10) {
		color = IM_COL32(255, 80, 60, 255);
	} else if (combo >= 5) {
		color = IM_COL32(255, 145, 40, 255);
	}
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const float age = static_cast<float>(now - comboTime);
	const float pop = std::max(1.0f - age * 4.0f, 0.0f);
	const ImVec2 spot(size.x * 0.82f, size.y * 0.3f);
	const float grow = 2.2f + std::min(combo, 30) * 0.05f + pop * 1.4f;
	drawLabel(spot, ImGui::GetFontSize() * grow, color,
	          std::string(translate(Text::Combo, language)) + " x" + std::to_string(combo));
	// The chain breaks when this bar runs out.
	// 這條跑完連擊就斷。
	const float left = std::max(1.0f - age / 6.0f, 0.0f);
	drawHealthBar(ImVec2(spot.x, spot.y + 46.0f * scale), 180.0f * scale, left, color, scale);

	const float cheer = static_cast<float>(now - cheerTime);
	if (cheer > 0.9f) {
		return;
	}
	Text word = Text::CheerNice;
	if (combo >= 20) {
		word = Text::CheerUnstoppable;
	} else if (combo >= 10) {
		word = Text::CheerWild;
	}
	const float fade = 1.0f - cheer / 0.9f;
	const float burst = 1.0f + std::max(1.0f - cheer * 6.0f, 0.0f);
	drawLabel(ImVec2(size.x * 0.5f, size.y * 0.27f), ImGui::GetFontSize() * 2.8f * burst, color,
	          translate(word, language));
	// A thin glowing frame flashes round the screen.
	// 畫面四周閃一圈光框。
	const ImU32 glow = (color & 0x00FFFFFF) | (static_cast<ImU32>(fade * 190.0f) << 24);
	ImGui::GetBackgroundDrawList()->AddRect(ImVec2(0.0f, 0.0f), size, glow, 0.0f, 0,
	                                        26.0f * scale * fade);
}

void CombatView::draw(core::Game& game, const render::View& view, Language language, bool isAiming,
                      float scale) {
	if (view.isScoped) {
		drawScope(scale);
	}
	isSketch = static_cast<int>(game.renderStyle()) == PENCIL_STYLE;
	drawFlash(scale);
	drawHurtArrow(view, language, scale);
	drawBossBanner();
	drawRails(game, language, scale);
	drawCombo(game, language, scale);
	drawEnemyMarks(game, view, scale);
	drawPeopleBars(game, view, scale);
	if (ImGui::GetTime() - beachTime < 1.5) {
		const ImVec2 screen = ImGui::GetIO().DisplaySize;
		drawLabel(ImVec2(screen.x * 0.5f, screen.y * 0.23f), ImGui::GetFontSize() * 1.6f,
		          WARN_COLOR, translate(Text::BeachAttacked, language));
	}
	drawNumbers(view, scale);
	drawKills(game, language, scale);
	drawFriendBars(game, view, language, scale);
	drawStatus(game, language, scale);
	const core::CombatPhase phase = game.combat().phase();
	if (phase == core::CombatPhase::Won || phase == core::CombatPhase::Lost) {
		drawResult(game, language, scale);
		return;
	}
	if (!view.isScoped) {
		drawCrosshair(scale);
		drawSlots(game, language, scale);
		drawAmmoPanel(game, language, scale);
	}
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	Text hint = Text::ClickToAim;
	if (isAiming) {
		hint = Text::ShootHint;
	}
	drawLabel(ImVec2(size.x * 0.5f, size.y - 112.0f * scale), ImGui::GetFontSize(), WHITE_TEXT,
	          translate(hint, language));
}

}  // namespace ui
