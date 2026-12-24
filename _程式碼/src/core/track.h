// c++17 + glm 1.0.3
// The roller coaster track: control points and moving frames.
// 雲霄飛車軌道：控制點與沿線座標框。
#pragma once

#include "core/spline.h"

namespace core {

// Local coordinate system at one place on the track.
// 軌道上某一點的區域座標系。
struct Frame {
	glm::vec3 position;
	glm::vec3 forward;
	glm::vec3 right;
	glm::vec3 up;
};

class Track {
public:
	// Start with the default island loop.
	// 以預設的海島環線開始。
	Track();

	// Replace the loop with a large random one around the islands.
	// 換成環繞群島的隨機大環線。
	void randomize(unsigned int seed);

	// Switch the curve type and rebuild the length table.
	// 切換曲線類型並重建弧長表。
	void setType(SplineType newType);

	SplineType type() const;
	const std::vector<glm::vec3>& points() const;
	float length() const;

	// Curve parameter for a travelled distance (arc-length).
	// 由行走距離取得曲線參數（弧長）。
	float parameterAt(float distance) const;

	// Coordinate frame at curve parameter u.
	// 曲線參數 u 處的座標框。
	Frame frameAt(float u) const;

private:
	std::vector<glm::vec3> controlPoints;
	SplineType splineType = SplineType::CatmullRom;
	ArcTable arcTable;
};

}  // namespace core
