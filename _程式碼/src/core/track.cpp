// c++17 + glm 1.0.3
// Track data and coordinate frames.
// 軌道資料與座標框。
#include "core/track.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

// Repeatable random number in [0, 1) for one step of one seed.
// 指定種子與步數的可重現亂數，介於 [0, 1)。
float seededNoise(unsigned int seed, int step) {
	const float value = std::sin(static_cast<float>(seed % 9973 + step * 37) * 12.9898f);
	const float scaled = value * 43758.5453f;
	return scaled - std::floor(scaled);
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
	arcTable.build(controlPoints, splineType);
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
	frame.forward = glm::normalize(evaluateTangent(controlPoints, splineType, u));
	frame.right = glm::normalize(glm::cross(frame.forward, glm::vec3(0.0f, 1.0f, 0.0f)));
	frame.up = glm::cross(frame.right, frame.forward);
	return frame;
}

}  // namespace core
