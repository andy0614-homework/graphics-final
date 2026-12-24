// c++17 + glm 1.0.3
// Track data and coordinate frames.
// 軌道資料與座標框。
#include "core/track.h"

namespace core {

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
