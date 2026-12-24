// c++17 + glm 1.0.3
// Spline evaluation and arc-length parameterization.
// 曲線求值與弧長參數化。
#include "core/spline.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

constexpr int SAMPLES_PER_SEGMENT = 64;

// Four weights applied to the four neighbouring control points.
// 套用在相鄰四個控制點的權重。
glm::vec4 basisWeights(SplineType type, float t, bool isDerivative) {
	glm::vec4 powers(t * t * t, t * t, t, 1.0f);
	if (isDerivative) {
		powers = glm::vec4(3.0f * t * t, 2.0f * t, 1.0f, 0.0f);
	}

	if (type == SplineType::CatmullRom) {
		return glm::vec4(glm::dot(powers, glm::vec4(-1.0f, 2.0f, -1.0f, 0.0f)),
		                 glm::dot(powers, glm::vec4(3.0f, -5.0f, 0.0f, 2.0f)),
		                 glm::dot(powers, glm::vec4(-3.0f, 4.0f, 1.0f, 0.0f)),
		                 glm::dot(powers, glm::vec4(1.0f, -1.0f, 0.0f, 0.0f))) *
		       0.5f;
	}
	return glm::vec4(glm::dot(powers, glm::vec4(-1.0f, 3.0f, -3.0f, 1.0f)),
	                 glm::dot(powers, glm::vec4(3.0f, -6.0f, 0.0f, 4.0f)),
	                 glm::dot(powers, glm::vec4(-3.0f, 3.0f, 3.0f, 1.0f)),
	                 glm::dot(powers, glm::vec4(1.0f, 0.0f, 0.0f, 0.0f))) /
	       6.0f;
}

// Blend the four control points of the segment that contains u.
// 混合 u 所在線段的四個控制點。
glm::vec3 blendSegment(const std::vector<glm::vec3>& points, SplineType type, float u,
                       bool isDerivative) {
	const int count = static_cast<int>(points.size());
	const float wrapped = u - std::floor(u / count) * count;
	const int segment = static_cast<int>(wrapped) % count;
	const float t = wrapped - std::floor(wrapped);
	const glm::vec4 weights = basisWeights(type, t, isDerivative);

	glm::vec3 result(0.0f);
	for (int i = 0; i < 4; ++i) {
		result += points[(segment + i + count - 1) % count] * weights[i];
	}
	return result;
}

}  // namespace

glm::vec3 evaluateSpline(const std::vector<glm::vec3>& points, SplineType type, float u) {
	return blendSegment(points, type, u, false);
}

glm::vec3 evaluateTangent(const std::vector<glm::vec3>& points, SplineType type, float u) {
	return blendSegment(points, type, u, true);
}

void ArcTable::build(const std::vector<glm::vec3>& points, SplineType type) {
	const int sampleCount = static_cast<int>(points.size()) * SAMPLES_PER_SEGMENT;
	lengths.assign(1, 0.0f);
	glm::vec3 previous = evaluateSpline(points, type, 0.0f);
	for (int i = 1; i <= sampleCount; ++i) {
		const float u = static_cast<float>(i) / SAMPLES_PER_SEGMENT;
		const glm::vec3 current = evaluateSpline(points, type, u);
		lengths.push_back(lengths.back() + glm::length(current - previous));
		previous = current;
	}
}

float ArcTable::totalLength() const {
	return lengths.back();
}

float ArcTable::parameterAt(float distance) const {
	const float total = totalLength();
	const float wrapped = distance - std::floor(distance / total) * total;

	// Find the two samples around the distance, then interpolate.
	// 找出距離前後兩個取樣點再內插。
	const auto upper = std::upper_bound(lengths.begin(), lengths.end(), wrapped);
	const int last = static_cast<int>(lengths.size()) - 1;
	const int index = std::min(static_cast<int>(upper - lengths.begin()), last);
	const float span = lengths[index] - lengths[index - 1];
	float fraction = 0.0f;
	if (span > 0.0f) {
		fraction = (wrapped - lengths[index - 1]) / span;
	}
	return (index - 1 + fraction) / SAMPLES_PER_SEGMENT;
}

}  // namespace core
