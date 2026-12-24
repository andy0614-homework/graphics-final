// c++17 + glm 1.0.3
// Four camera modes driven by player input.
// 由玩家操作的四種攝影機模式。
#pragma once

#include "render/renderer.h"

namespace ui {

enum class CameraMode { Ride, Chase, Free, Top };

class Camera {
public:
	CameraMode mode = CameraMode::Chase;

	// Rotate and zoom the free view.
	// 旋轉與縮放自由視角。
	void orbit(float deltaX, float deltaY);
	void zoom(float wheel);

	// Camera placement for this frame.
	// 本幀的攝影機位置。
	render::View view(const core::Game& game) const;

private:
	float yaw = 0.7f;
	float pitch = 0.3f;
	float radius = 120.0f;
};

}  // namespace ui
