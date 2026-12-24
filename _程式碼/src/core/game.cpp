// c++17 + nlohmann/json 3.12.0
// Train motion and request routing.
// 列車運動與請求分派。
#include "core/game.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

namespace core {

using Json = nlohmann::json;

namespace {

constexpr float LAMP_REACH = 13.0f;
constexpr float LAMP_SIDE = 3.4f;

}  // namespace

void Game::update(float seconds) {
	tale.setNearbyLamp(nearbyLamp());
	updateThrottle(seconds);
	if (!isRunning) {
		return;
	}

	const float step = speed * throttle * seconds;
	if (isArcLength) {
		distance = std::fmod(distance + step, coaster.length());
		parameter = coaster.parameterAt(distance);
		return;
	}

	// Without arc-length, the parameter advances evenly instead.
	// 關閉弧長時，改為參數等速前進。
	const float count = static_cast<float>(coaster.points().size());
	parameter = std::fmod(parameter + step * count / coaster.length(), count);
}

const Track& Game::track() const {
	return coaster;
}

void Game::updateThrottle(float seconds) {
	float wanted = 1.0f;
	if (tale.canLight()) {
		wanted = 0.45f;
	}
	if (tale.line() != nullptr) {
		wanted = 0.0f;
	}
	const float change = 1.6f * seconds;
	throttle += std::clamp(wanted - throttle, -change, change);
}

int Game::nearbyLamp() const {
	const glm::vec3 head = trainFrame(0.0f).position;
	for (int i = 0; i < tale.lampCount(); ++i) {
		if (glm::length(lampPosition(i) - head) < LAMP_REACH) {
			return i;
		}
	}
	return -1;
}

glm::vec3 Game::lampPosition(int index) const {
	const float travelled = tale.lampSpot(index) * coaster.length();
	const Frame frame = coaster.frameAt(coaster.parameterAt(travelled));
	return frame.position + frame.right * LAMP_SIDE + glm::vec3(0.0f, 1.2f, 0.0f);
}

RenderStyle Game::renderStyle() const {
	return style;
}

const Story& Game::story() const {
	return tale;
}

Response Game::storyResponse() const {
	Json state = {
	    {"talking", tale.line() != nullptr},
	    {"canLight", tale.canLight()},
	    {"lit", tale.litCount()},
	    {"total", tale.lampCount()},
	    {"goal", {{"zh", tale.goal().chinese}, {"en", tale.goal().english}}},
	    {"complete", tale.isComplete()},
	};
	const DialogLine* line = tale.line();
	if (line != nullptr) {
		state["portrait"] = line->portrait;
		state["line"] = tale.lineSerial();
		state["speaker"] = {{"zh", line->speakerChinese}, {"en", line->speakerEnglish}};
		state["text"] = {{"zh", line->textChinese}, {"en", line->textEnglish}};
	}
	return {200, state.dump()};
}

bool Game::loadStory(const std::string& content) {
	return tale.load(content);
}

QualitySettings Game::quality() const {
	return governor.settings();
}

void Game::addFrameTiming(float gpuMilliseconds, float frameMilliseconds) {
	const int previous = governor.level();
	governor.addSample(gpuMilliseconds, frameMilliseconds);
	if (governor.level() != previous) {
		LOG_INFO("quality level " + std::to_string(governor.level()) + ", gpu ms " +
		         std::to_string(governor.gpuMilliseconds()) + ", frame ms " +
		         std::to_string(frameMilliseconds));
	}
}

Frame Game::trainFrame(float offsetBehind) const {
	if (isArcLength) {
		return coaster.frameAt(coaster.parameterAt(distance - offsetBehind));
	}
	const float count = static_cast<float>(coaster.points().size());
	return coaster.frameAt(parameter - offsetBehind * count / coaster.length());
}

Response Game::handleRequest(const std::string& method, const std::string& path,
                             const std::string& body) {
	if (method == "GET" && path == "/state") {
		return stateResponse();
	}
	if (method == "PUT" && path == "/settings") {
		return applySettings(body);
	}
	if (method == "GET" && path == "/story") {
		return storyResponse();
	}
	if (method == "POST" && path == "/story/advance") {
		tale.advance();
		return storyResponse();
	}
	if (method == "POST" && path == "/story/light") {
		if (!tale.lightNearbyLamp()) {
			return {409, Json{{"error", "no lamp in reach"}}.dump()};
		}
		return storyResponse();
	}
	if (method == "POST" && path == "/story/finale") {
		tale.finish();
		return storyResponse();
	}
	return {404, Json{{"error", "endpoint not found: " + path}}.dump()};
}

Response Game::stateResponse() const {
	const Json state = {
	    {"running", isRunning},
	    {"arcLength", isArcLength},
	    {"speed", speed},
	    {"bspline", coaster.type() == SplineType::BSpline},
	    {"length", coaster.length()},
	    {"quality", governor.level()},
	    {"style", static_cast<int>(style)},
	    {"autoQuality", governor.isAuto()},
	    {"gpuMs", governor.gpuMilliseconds()},
	};
	return {200, state.dump()};
}

Response Game::applySettings(const std::string& body) {
	try {
		const Json settings = Json::parse(body);
		isRunning = settings.value("running", isRunning);
		isArcLength = settings.value("arcLength", isArcLength);
		speed = settings.value("speed", speed);
		if (settings.contains("autoQuality")) {
			governor.setAuto(settings.at("autoQuality").get<bool>());
		}
		if (settings.contains("style")) {
			const int wanted = std::clamp(settings.at("style").get<int>(), 0, STYLE_COUNT - 1);
			style = static_cast<RenderStyle>(wanted);
		}
		if (settings.contains("quality")) {
			governor.setLevel(settings.at("quality").get<int>());
		}
		if (settings.contains("bspline")) {
			SplineType type = SplineType::CatmullRom;
			if (settings.at("bspline").get<bool>()) {
				type = SplineType::BSpline;
			}
			coaster.setType(type);
		}
	} catch (const Json::exception& error) {
		LOG_ERROR("bad settings body '" + body + "': " + error.what());
		return {400, Json{{"error", "bad body"}}.dump()};
	}
	return stateResponse();
}

}  // namespace core
