// c++17 + glm 1.0.3
// Checks of the curve maths: C1 joints, constant speed and the request interface.
// 曲線數學檢查：C1 接點、等速與請求接口。
#include "core/game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {

int failures = 0;

// Report one failed expectation.
// 回報一個未通過的檢查。
void expect(bool isTrue, const char* what) {
	if (!isTrue) {
		std::printf("FAIL: %s\n", what);
		++failures;
	}
}

// Tangent just before and after every control point must agree.
// 每個控制點前後的切線必須一致。
void testContinuity(core::SplineType type) {
	core::Track track;
	track.setType(type);
	const int count = static_cast<int>(track.points().size());
	for (int i = 0; i < count; ++i) {
		const float u = static_cast<float>(i);
		const glm::vec3 before = track.frameAt(u - 0.0005f).forward;
		const glm::vec3 after = track.frameAt(u + 0.0005f).forward;
		expect(glm::dot(before, after) > 0.999f, "tangent continuity at a control point");
	}
}

// Equal distances must give equal spacing along the curve.
// 相同距離應得到相同的實際間隔。
void testArcLength() {
	const core::Track track;
	const float step = 2.0f;
	for (float distance = 0.0f; distance < track.length(); distance += step) {
		const glm::vec3 from = track.frameAt(track.parameterAt(distance)).position;
		const glm::vec3 to = track.frameAt(track.parameterAt(distance + step)).position;
		expect(std::abs(glm::length(to - from) - step) < 0.1f, "arc-length spacing");
	}
}

void testRequests() {
	core::Game game;
	expect(game.handleRequest("GET", "/state", "").code == 200, "state");
	expect(game.handleRequest("PUT", "/settings", "{\"speed\":5}").code == 200, "settings");
	expect(game.handleRequest("PUT", "/settings", "not json").code == 400, "bad body");
	expect(game.handleRequest("GET", "/none", "").code == 404, "unknown path");
}

// Slow frames lower the level; a calm GPU raises it again.
// 慢幀會降級；GPU 輕鬆時再升級。
void testQuality() {
	core::QualityGovernor governor;
	for (int i = 0; i < 400; ++i) {
		governor.addSample(25.0f, 30.0f);
	}
	expect(governor.level() == 0, "slow frames reach the lowest level");
	for (int i = 0; i < 3000; ++i) {
		governor.addSample(3.0f, 16.7f);
	}
	expect(governor.level() == core::QUALITY_LEVEL_COUNT - 1, "a fast GPU reaches the top level");
	governor.setAuto(false);
	governor.setLevel(1);
	for (int i = 0; i < 600; ++i) {
		governor.addSample(30.0f, 40.0f);
	}
	expect(governor.level() == 1, "manual level is kept");
}

// Load the real story file, talk through it and finish.
// 載入實際劇情檔，走完對話與點燈。
void testStory() {
	std::ifstream file(std::filesystem::u8path(STORY_FILE), std::ios::binary);
	const std::string text((std::istreambuf_iterator<char>(file)),
	                       std::istreambuf_iterator<char>());
	core::Story story;
	expect(story.load(text), "story.json is valid");
	expect(story.line() != nullptr, "story opens with dialogue");
	expect(!story.lightNearbyLamp(), "no lamp while talking");
	while (story.line() != nullptr) {
		story.advance();
	}
	for (int i = 0; i < story.lampCount(); ++i) {
		story.setNearbyLamp(i);
		expect(story.lightNearbyLamp(), "lamp can be lit");
		while (story.line() != nullptr) {
			story.advance();
		}
	}
	expect(story.isComplete(), "all lamps lit");
	expect(!story.load("{broken"), "broken file is rejected");
	expect(story.line() != nullptr, "broken file explains itself");
}

// Gulls peck the hero; aimed orbs chase them away.
// 海鷗會啄主角；瞄準的光彈能把牠們趕走。
void testCombat() {
	core::Combat idle;
	for (int i = 0; i < 60 * 120; ++i) {
		idle.update(1.0f / 60.0f);
	}
	expect(idle.isHeroHurt() && idle.isLost(), "unopposed gulls win");

	core::Combat fight;
	for (int i = 0; i < 60 * 120; ++i) {
		fight.update(1.0f / 60.0f);
		if (!fight.gulls().empty()) {
			const glm::vec3 spot = fight.gulls().back().offset;
			fight.shoot(glm::vec3(0.0f), spot);
		}
	}
	expect(fight.isWon(), "aimed shots win");
	expect(!fight.configure("{broken"), "broken combat block is rejected");
}

// The speed follows the slope and stays in a safe range.
// 速度隨坡度變化且在合理範圍。
void testSpeed() {
	core::Game game;
	float slowest = 1000.0f;
	float fastest = 0.0f;
	for (int i = 0; i < 60 * 60; ++i) {
		game.update(1.0f / 60.0f);
		if (i > 600) {
			slowest = std::min(slowest, game.currentSpeed());
			fastest = std::max(fastest, game.currentSpeed());
		}
	}
	expect(slowest > 4.0f && fastest < 25.0f, "speed stays in range");
	expect(fastest - slowest > 4.0f, "speed changes with the slope");
	expect(game.handleRequest("POST", "/combat/shoot", "{}").code == 409, "no shot in story mode");
	expect(game.handleRequest("PUT", "/settings", "{\"mode\":1}").code == 200, "mode");
	expect(game.handleRequest("POST", "/combat/shoot", "{}").code == 400, "bad shot body");
}

}  // namespace

int main() {
	testCombat();
	testSpeed();
	testStory();
	testQuality();
	testContinuity(core::SplineType::CatmullRom);
	testContinuity(core::SplineType::BSpline);
	testArcLength();
	testRequests();
	std::printf("failures: %d\n", failures);
	if (failures > 0) {
		return 1;
	}
	return 0;
}
