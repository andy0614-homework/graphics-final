// c++17 + glm 1.0.3
// Four camera modes driven by player input, with motion comfort.
// 由玩家操作的四種攝影機模式，含防暈處理。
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

	// First-person aiming in the shooting mode; the train never turns the head.
	// 射擊模式的第一人稱瞄準；列車轉彎不會帶動視角。
	void startAiming(const core::Game& game);
	void look(float deltaX, float deltaY);
	void setScoped(bool isOn);

	// Turn toward a world point (screenshots).
	// 轉向某個世界座標（截圖用）。
	void aimAt(const core::Game& game, const glm::vec3& point);

	// Camera placement for this frame; seconds drives the smoothing.
	// 本幀的攝影機位置；seconds 供平滑運算。
	render::View view(const core::Game& game, float seconds);

private:
	// Ease the travel direction so turns do not snap.
	// 緩和行進方向，避免轉彎時猛甩。
	void follow(const glm::vec3& wanted, float seconds, bool isComfort);

	render::View rideView(const core::Game& game, float seconds);
	render::View chaseView(const core::Game& game, float seconds);
	render::View shootingView(const core::Game& game) const;

	float aimYaw = 0.0f;
	float aimPitch = 0.1f;
	bool isScoped = false;

	glm::vec3 heading{0.0f};
	float yaw = 0.7f;
	float pitch = 0.3f;
	float radius = 180.0f;
};

}  // namespace ui
