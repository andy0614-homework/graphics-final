// c++17 + nlohmann/json 3.12.0
// Train motion and request routing.
// 列車運動與請求分派。
#include "core/game.h"

#include "core/log.h"

#include <cmath>
#include <nlohmann/json.hpp>

namespace core {

using Json = nlohmann::json;

void Game::update(float seconds) {
	if (!isRunning) {
		return;
	}

	const float step = speed * seconds;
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
