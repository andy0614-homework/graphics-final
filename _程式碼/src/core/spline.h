// c++17 + glm 1.0.3
// Closed cubic splines and the arc-length table.
// 封閉的三次曲線與弧長對照表。
#pragma once

#include <glm/glm.hpp>
#include <vector>

namespace core {

// CatmullRom passes through the points (C1); BSpline approximates them (C2).
// CatmullRom 通過控制點（C1）；BSpline 逼近控制點（C2）。
enum class SplineType { CatmullRom, BSpline };

// Position on the closed curve; u in [0, point count).
// 封閉曲線上的位置；u 介於 [0, 控制點數)。
glm::vec3 evaluateSpline(const std::vector<glm::vec3>& points, SplineType type, float u);

// Derivative of the curve with respect to u.
// 曲線對 u 的微分（切線）。
glm::vec3 evaluateTangent(const std::vector<glm::vec3>& points, SplineType type, float u);

// Maps travelled distance to curve parameter.
// 把行走距離換算成曲線參數。
class ArcTable {
public:
	// Sample the curve and store accumulated lengths.
	// 取樣曲線並記錄累積長度。
	void build(const std::vector<glm::vec3>& points, SplineType type);

	// Total length of the loop.
	// 整圈總長。
	float totalLength() const;

	// Curve parameter at a distance along the loop.
	// 沿軌道走某距離時的曲線參數。
	float parameterAt(float distance) const;

private:
	std::vector<float> lengths;
};

}  // namespace core
