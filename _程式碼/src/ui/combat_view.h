// c++17 + dear imgui 1.93.1
// Shooting mode interface: crosshair, scope, health bars, damage numbers and result.
// 射擊模式介面：準星、瞄準鏡、血條、傷害數字與結果。
#pragma once

#include "render/renderer.h"
#include "ui/i18n.h"

#include <imgui.h>

#include <string>
#include <vector>

namespace ui {

class CombatView {
public:
	// Remember events to show as numbers, kill messages and a red flash.
	// 記下事件，顯示傷害數字、擊殺訊息與紅色閃光。
	void add(const std::vector<core::CombatEvent>& events);

	void draw(core::Game& game, const render::View& view, Language language, bool isAiming,
	          float scale);

private:
	struct Number {
		glm::vec3 position;
		float damage;
		double born;
		bool isCritical;
	};
	struct Kill {
		int type;
		double born;
		bool isCritical;
		int streak;
	};

	void drawNumbers(const render::View& view, float scale);
	void drawKills(const core::Game& game, Language language, float scale);
	void drawFlash(float scale);
	// A big red arrow that stays a while, pointing at whoever struck.
	// 停留一段時間的大紅箭頭，指向打你的敵人。
	void drawHurtArrow(const render::View& view, Language language, float scale);
	void drawBossBanner();

	std::vector<Number> numbers;
	std::vector<Kill> kills;
	double hurtTime = -10.0;
	glm::vec3 hurtFrom{0.0f};
	double bossTime = -10.0;
	double beachTime = -10.0;
	// Latest rail message and when it appeared.
	// 最近的軌道訊息與出現時間。
	// Pops the combo number, and cheers at every fifth.
	// 連擊數字彈跳，每逢五次喝采。
	void drawCombo(const core::Game& game, Language language, float scale);

	int shownCombo = 0;
	double comboTime = -10.0;
	double cheerTime = -10.0;
	double railTime = -10.0;

	void drawRails(const core::Game& game, Language language, float scale);
	static void drawKey(const ImVec2& spot, const char* key, float left, ImU32 color, ImU32 fill,
	                    float scale);
	static void drawRounds(const ImVec2& spot, float size, ImU32 color);
	double supplyTime = -10.0;
	static void drawBolt(const ImVec2& spot, float size, ImU32 color);
	static void drawBurst(const ImVec2& spot, float done, float reach, ImU32 color, float scale);
	void drawRepair(const core::Game& game, const ImVec2& spot, float scale);
	int shownTaps = 0;
	double tapTime = -10.0;
};

}  // namespace ui
