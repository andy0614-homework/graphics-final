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
	arcTable.build(controlPoints, splineType);
}

void Track::randomize(unsigned int seed) {
	const glm::vec3 centre(0.0f, 0.0f, -8.0f);
	const int count = 16;
	// Islands the rails must clear: position x, z and radius.
	// 軌道要避開的島：x、z 與半徑。
	const glm::vec3 islands[5] = {
	    {6.0f, 12.0f, 13.0f},    {-24.0f, 14.0f, 9.0f},  {26.0f, 16.0f, 9.5f},
	    {-62.0f, -34.0f, 12.0f}, {-4.0f, -34.0f, 13.0f},
	};
	int step = 0;
	controlPoints.clear();
	float height = 8.0f;
	for (int i = 0; i < count; ++i) {
		const float angle = 6.2831853f * i / count;
		float radius = 66.0f + seededNoise(seed, ++step) * 34.0f;
		// The north side passes close to the lighthouse.
		// 北側靠近燈塔通過。
		if (std::sin(angle) < -0.9f) {
			radius = 52.0f + seededNoise(seed, ++step) * 6.0f;
		}
		height = 0.35f * height + 0.65f * (3.0f + seededNoise(seed, ++step) * 25.0f);
		glm::vec3 point = centre + glm::vec3(std::cos(angle), 0.0f, std::sin(angle)) * radius;
		point.y = height;
		for (const glm::vec3& island : islands) {
			const float gap = glm::length(glm::vec2(point.x - island.x, point.z - island.y));
			if (gap < island.z + 14.0f) {
				point.y = std::max(point.y, 15.0f);
			}
		}
		controlPoints.push_back(point);
	}
	arcTable.build(controlPoints, splineType);
}

void Track::setType(SplineType newType) {
	splineType = newType;
	rebuild();
}

void Track::rebuild() {
	arcTable.build(controlPoints, splineType);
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
	rebuild();
	return true;
}

bool Track::removePoint(int index) {
	if (!hasPoint(index) || static_cast<int>(controlPoints.size()) <= MIN_POINTS) {
		return false;
	}
	controlPoints.erase(controlPoints.begin() + index);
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
	for (const glm::vec3& point : controlPoints) {
		output << point.x << " " << point.y << " " << point.z << "\n";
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
	for (int i = 0; i < count; ++i) {
		glm::vec3 point(0.0f);
		// Extra numbers on a line (orientation in other formats) are ignored.
		// 行尾多出的數字（其他格式的方向向量）忽略。
		if (!nextLine(input, line) || !(line >> point.x >> point.y >> point.z)) {
			return false;
		}
		loaded.push_back(keepInside(point));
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
	// 編輯後的點可能重疊或垂直，避免零長度向量。
	const glm::vec3 tangent = evaluateTangent(controlPoints, splineType, u);
	frame.forward = glm::vec3(0.0f, 0.0f, 1.0f);
	if (glm::length(tangent) > TINY_LENGTH) {
		frame.forward = glm::normalize(tangent);
	}
	const glm::vec3 side = glm::cross(frame.forward, glm::vec3(0.0f, 1.0f, 0.0f));
	frame.right = glm::vec3(1.0f, 0.0f, 0.0f);
	if (glm::length(side) > TINY_LENGTH) {
		frame.right = glm::normalize(side);
	}
	frame.up = glm::cross(frame.right, frame.forward);
	return frame;
}

}  // namespace core
