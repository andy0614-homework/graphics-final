// c++17 + glm 1.0.3
// Track data and coordinate frames.
// 軌道資料與座標框。
#include "core/track.h"

#include <algorithm>
#include <cmath>
#include <locale>
#include <sstream>

namespace core {
namespace {

// Repeatable random number in [0, 1) for one step of one seed.
// 指定種子與步數的可重現亂數，介於 [0, 1)。
float seededNoise(unsigned int seed, int step) {
	const float value = std::sin(static_cast<float>(seed % 9973 + step * 37) * 12.9898f);
	const float scaled = value * 43758.5453f;
	return scaled - std::floor(scaled);
}

// Edited points stay above the water and inside the world.
// 編輯後的控制點保持在水面上、場景範圍內。
constexpr float EDGE = 150.0f;
constexpr float LOWEST = 1.0f;
constexpr float HIGHEST = 60.0f;
constexpr float TINY_LENGTH = 0.0001f;
constexpr int UP_SAMPLES = 32;
// How fast the up vector returns to the sky on upright track.
// 正向軌道上，上方向回正的速度。
constexpr float UPRIGHT_PULL = 0.12f;
constexpr float TURN = 6.2831853f;
constexpr float LOOP_RADIUS = 8.0f;
const glm::vec3 SKY(0.0f, 1.0f, 0.0f);

// One place on the ring where a special piece is built.
// 環線上放特殊段落的位置。
struct Spot {
	glm::vec3 base;
	glm::vec3 along;
	glm::vec3 side;
};

struct Layout {
	std::vector<glm::vec3> points;
	std::vector<bool> gaps;

	void add(const glm::vec3& point, bool isGap = false) {
		points.push_back(point);
		gaps.push_back(isGap);
	}
};

// Point relative to a spot: forward, sideways and height above it.
// 相對於段落基準的點：前後、左右、高度。
glm::vec3 offsetFrom(const Spot& spot, float forward, float sideways, float height) {
	return spot.base + spot.along * forward + spot.side * sideways + glm::vec3(0.0f, height, 0.0f);
}

// Vertical loop; it drifts sideways so entry and exit do not collide.
// 垂直迴圈；同時側移，入口與出口才不相撞。
void addLoop(Layout& layout, const Spot& spot) {
	layout.add(offsetFrom(spot, -15.0f, -3.0f, 0.0f));
	for (int step = 0; step <= 6; ++step) {
		const float done = step / 6.0f;
		const float angle = TURN * done;
		const float forward = std::sin(angle) * LOOP_RADIUS + (done - 0.5f) * 8.0f;
		const float height = (1.0f - std::cos(angle)) * LOOP_RADIUS;
		layout.add(offsetFrom(spot, forward, (done - 0.5f) * 6.0f, height));
	}
	layout.add(offsetFrom(spot, 15.0f, 3.0f, 0.0f));
}

// A ramp, a missing piece of rail, then the landing.
// 坡道、一段斷軌，然後落地。
void addJump(Layout& layout, const Spot& spot) {
	layout.add(offsetFrom(spot, -15.0f, 0.0f, 0.0f));
	layout.add(offsetFrom(spot, -6.0f, 0.0f, 6.0f), true);
	layout.add(offsetFrom(spot, 7.0f, 0.0f, 5.0f));
	layout.add(offsetFrom(spot, 16.0f, 0.0f, 0.0f));
}

// A full turn that climbs, like a spiral ramp.
// 一邊爬升的整圈，像螺旋坡道。
void addSpiral(Layout& layout, const Spot& spot) {
	const float radius = 9.0f;
	for (int step = 0; step <= 4; ++step) {
		const float angle = TURN * step / 4.0f;
		const float forward = std::sin(angle) * radius + (step - 2) * 3.0f;
		const float sideways = (std::cos(angle) - 1.0f) * radius;
		layout.add(offsetFrom(spot, forward, sideways, step * 2.5f));
	}
}

// Two quick hills in a row.
// 連續兩個小丘。
void addHumps(Layout& layout, const Spot& spot) {
	const float heights[5] = {0.0f, 9.0f, 1.0f, 8.0f, 0.0f};
	for (int step = 0; step < 5; ++step) {
		layout.add(offsetFrom(spot, (step - 2) * 8.0f, 0.0f, heights[step]));
	}
}

void addFeature(Layout& layout, const Spot& spot, int kind) {
	if (kind == 0) {
		addLoop(layout, spot);
	} else if (kind == 1) {
		addJump(layout, spot);
	} else if (kind == 2) {
		addSpiral(layout, spot);
	} else {
		addHumps(layout, spot);
	}
}

glm::vec3 keepInside(const glm::vec3& position) {
	return glm::clamp(position, glm::vec3(-EDGE, LOWEST, -EDGE), glm::vec3(EDGE, HIGHEST, EDGE));
}

// Next line that is neither empty nor a comment.
// 下一個非空白、非註解的行。
bool nextLine(std::istringstream& input, std::istringstream& line) {
	std::string text;
	while (std::getline(input, text)) {
		const size_t start = text.find_first_not_of(" \t\r");
		if (start == std::string::npos || text[start] == '#') {
			continue;
		}
		line.clear();
		line.str(text);
		return true;
	}
	return false;
}

}  // namespace

Track::Track() {
	// A loop over the sea that climbs past the lighthouse at the north.
	// 海上環線，往北爬升繞過燈塔。
	controlPoints = {
	    {0.0f, 4.0f, 46.0f},    {30.0f, 5.0f, 40.0f},    {50.0f, 10.0f, 18.0f},
	    {44.0f, 18.0f, -10.0f}, {22.0f, 9.0f, -22.0f},   {18.0f, 6.0f, -48.0f},
	    {-6.0f, 14.0f, -60.0f}, {-32.0f, 22.0f, -46.0f}, {-36.0f, 8.0f, -18.0f},
	    {-54.0f, 3.0f, 4.0f},   {-46.0f, 12.0f, 30.0f},  {-24.0f, 7.0f, 42.0f},
	};
	gaps.assign(controlPoints.size(), false);
	rebuild();
}

void Track::randomize(unsigned int seed) {
	const glm::vec3 centre(0.0f, 0.0f, -8.0f);
	const int count = 16;
	// Ring places that get a special piece; the north stays near the lighthouse.
	// 放特殊段落的環線位置；北側保留給燈塔。
	const int places[4] = {2, 6, 9, 15};
	const int shift = static_cast<int>(seed % 4);
	// Islands the rails must clear: position x, z and radius.
	// 軌道要避開的島：x、z 與半徑。
	const glm::vec3 islands[5] = {
	    {6.0f, 12.0f, 13.0f},    {-24.0f, 14.0f, 9.0f},  {26.0f, 16.0f, 9.5f},
	    {-62.0f, -34.0f, 12.0f}, {-4.0f, -34.0f, 13.0f},
	};
	int step = 0;
	Layout layout;
	float height = 8.0f;
	for (int i = 0; i < count; ++i) {
		const float angle = TURN * i / count;
		float radius = 68.0f + seededNoise(seed, ++step) * 30.0f;
		// The north side passes close to the lighthouse.
		// 北側靠近燈塔通過。
		if (std::sin(angle) < -0.9f) {
			radius = 52.0f + seededNoise(seed, ++step) * 6.0f;
		}
		height = 0.35f * height + 0.65f * (3.0f + seededNoise(seed, ++step) * 22.0f);
		const glm::vec3 outward(std::cos(angle), 0.0f, std::sin(angle));
		glm::vec3 point = centre + outward * radius;
		point.y = height;
		for (const glm::vec3& island : islands) {
			const float gap = glm::length(glm::vec2(point.x - island.x, point.z - island.y));
			if (gap < island.z + 14.0f) {
				point.y = std::max(point.y, 15.0f);
			}
		}
		int feature = -1;
		for (int slot = 0; slot < 4; ++slot) {
			if (places[slot] == i) {
				feature = (slot + shift) % 4;
			}
		}
		if (feature < 0) {
			layout.add(point);
			continue;
		}
		point.y = std::clamp(point.y, 6.0f, 15.0f);
		const glm::vec3 along(-std::sin(angle), 0.0f, std::cos(angle));
		addFeature(layout, {point, along, outward}, feature);
	}
	controlPoints = layout.points;
	gaps = layout.gaps;
	rebuild();
}

void Track::setType(SplineType newType) {
	splineType = newType;
	rebuild();
}

void Track::rebuild() {
	arcTable.build(controlPoints, splineType);
	buildUps();
}

void Track::buildUps() {
	const int samples = static_cast<int>(controlPoints.size()) * UP_SAMPLES;
	ups.assign(samples, SKY);
	glm::vec3 up = SKY;
	// The second round starts from where the first ended, closing the loop.
	// 第二圈接續第一圈結尾，讓首尾一致。
	for (int i = 0; i < samples * 2; ++i) {
		const float u = static_cast<float>(i % samples) / UP_SAMPLES;
		glm::vec3 forward = evaluateTangent(controlPoints, splineType, u);
		if (glm::length(forward) <= TINY_LENGTH) {
			ups[i % samples] = up;
			continue;
		}
		forward = glm::normalize(forward);
		const glm::vec3 carried = up - forward * glm::dot(up, forward);
		if (glm::length(carried) > TINY_LENGTH) {
			up = glm::normalize(carried);
		}
		// Upside down inside a loop is intended, so only upright track is corrected.
		// 迴圈中倒過來是刻意的，只修正正向的軌道。
		const glm::vec3 level = SKY - forward * forward.y;
		if (up.y > 0.0f && std::abs(forward.y) < 0.9f && glm::length(level) > TINY_LENGTH) {
			up = glm::normalize(glm::mix(up, glm::normalize(level), UPRIGHT_PULL));
		}
		ups[i % samples] = up;
	}
}

bool Track::isGapAt(float u) const {
	const int count = static_cast<int>(controlPoints.size());
	const int segment = static_cast<int>(std::floor(u - std::floor(u / count) * count)) % count;
	return gaps[segment];
}

bool Track::hasPoint(int index) const {
	return index >= 0 && index < static_cast<int>(controlPoints.size());
}

bool Track::insertPoint(int after) {
	if (!hasPoint(after) || static_cast<int>(controlPoints.size()) >= MAX_POINTS) {
		return false;
	}
	const float middle = static_cast<float>(after) + 0.5f;
	const glm::vec3 position = evaluateSpline(controlPoints, splineType, middle);
	controlPoints.insert(controlPoints.begin() + after + 1, keepInside(position));
	const bool isGap = gaps[after];
	gaps.insert(gaps.begin() + after + 1, isGap);
	rebuild();
	return true;
}

bool Track::removePoint(int index) {
	if (!hasPoint(index) || static_cast<int>(controlPoints.size()) <= MIN_POINTS) {
		return false;
	}
	controlPoints.erase(controlPoints.begin() + index);
	gaps.erase(gaps.begin() + index);
	rebuild();
	return true;
}

bool Track::movePoint(int index, const glm::vec3& position) {
	if (!hasPoint(index)) {
		return false;
	}
	controlPoints[index] = keepInside(position);
	rebuild();
	return true;
}

std::string Track::toText() const {
	std::ostringstream output;
	output.imbue(std::locale::classic());
	output << controlPoints.size() << "\n";
	for (size_t i = 0; i < controlPoints.size(); ++i) {
		const glm::vec3& point = controlPoints[i];
		output << point.x << " " << point.y << " " << point.z;
		if (gaps[i]) {
			output << " gap";
		}
		output << "\n";
	}
	return output.str();
}

bool Track::fromText(const std::string& text) {
	std::istringstream input(text);
	std::istringstream line;
	line.imbue(std::locale::classic());
	int count = 0;
	if (!nextLine(input, line) || !(line >> count) || count < MIN_POINTS || count > MAX_POINTS) {
		return false;
	}
	std::vector<glm::vec3> loaded;
	std::vector<bool> broken;
	for (int i = 0; i < count; ++i) {
		glm::vec3 point(0.0f);
		// Extra numbers on a line (orientation in other formats) are ignored.
		// 行尾多出的數字（其他格式的方向向量）忽略。
		if (!nextLine(input, line) || !(line >> point.x >> point.y >> point.z)) {
			return false;
		}
		loaded.push_back(keepInside(point));
		std::string flag;
		broken.push_back((line >> flag) && flag == "gap");
	}
	// Identical points everywhere would leave the curve without a direction.
	// 全部重疊的點會讓曲線沒有方向。
	float spread = 0.0f;
	for (const glm::vec3& point : loaded) {
		spread = std::max(spread, glm::length(point - loaded.front()));
	}
	if (spread < TINY_LENGTH) {
		return false;
	}
	controlPoints = loaded;
	gaps = broken;
	rebuild();
	return true;
}

SplineType Track::type() const {
	return splineType;
}

const std::vector<glm::vec3>& Track::points() const {
	return controlPoints;
}

float Track::length() const {
	return arcTable.totalLength();
}

float Track::parameterAt(float distance) const {
	return arcTable.parameterAt(distance);
}

Frame Track::frameAt(float u) const {
	Frame frame;
	frame.position = evaluateSpline(controlPoints, splineType, u);
	// Edited points can stack up, so guard against zero-length vectors.
	// 編輯後的點可能重疊，避免零長度向量。
	const glm::vec3 tangent = evaluateTangent(controlPoints, splineType, u);
	frame.forward = glm::vec3(0.0f, 0.0f, 1.0f);
	if (glm::length(tangent) > TINY_LENGTH) {
		frame.forward = glm::normalize(tangent);
	}
	const int samples = static_cast<int>(ups.size());
	const float count = static_cast<float>(controlPoints.size());
	const float spot = (u - std::floor(u / count) * count) * UP_SAMPLES;
	const int index = static_cast<int>(spot) % samples;
	const glm::vec3 near =
	    glm::mix(ups[index], ups[(index + 1) % samples], spot - std::floor(spot));
	glm::vec3 side = glm::cross(frame.forward, near);
	if (glm::length(side) <= TINY_LENGTH) {
		side = glm::vec3(1.0f, 0.0f, 0.0f);
	}
	frame.right = glm::normalize(side);
	frame.up = glm::cross(frame.right, frame.forward);
	return frame;
}

}  // namespace core
