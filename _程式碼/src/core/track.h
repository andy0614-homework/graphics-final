// c++17 + glm 1.0.3
// The roller coaster track: control points and moving frames.
// 雲霄飛車軌道：控制點與沿線座標框。
#pragma once

#include "core/spline.h"

#include <string>

namespace core {

// A closed cubic spline needs four points; the upper limit keeps frames cheap.
// 封閉三次曲線至少需要四個點；上限讓每幀負擔可控。
constexpr int MIN_POINTS = 4;
constexpr int MAX_POINTS = 64;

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

	// Add a control point in the middle of the segment after this one.
	// 在此控制點之後的線段中央新增控制點。
	bool insertPoint(int after);

	bool removePoint(int index);
	bool movePoint(int index, const glm::vec3& position);

	// Text form: the point count, then one "x y z" line per point.
	// 文字格式：第一行點數，之後每行一個「x y z」。
	std::string toText() const;

	// Replace all points; the track is unchanged when the text is bad.
	// 整批換掉控制點；內容有誤時軌道不變。
	bool fromText(const std::string& text);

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
	bool hasPoint(int index) const;
	void rebuild();

	std::vector<glm::vec3> controlPoints;
	SplineType splineType = SplineType::CatmullRom;
	ArcTable arcTable;
};

}  // namespace core
