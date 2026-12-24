// c++17 + glm 1.0.3
// Camera placement.
// 攝影機定位。
#include "ui/camera.h"

#include <algorithm>
#include <cmath>

namespace ui {
namespace {

// Look forward from just above the head car.
// 從車頭上方往前看。
render::View rideView(const core::Game& game) {
	const core::Frame head = game.trainFrame(0.3f);
	const core::Frame ahead = game.trainFrame(-9.0f);
	const glm::vec3 eye = head.position + head.up * 2.5f;
	return {eye, ahead.position + ahead.up * 1.3f, head.up, 72.0f};
}

// Follow from behind and to the side.
// 從後方側邊跟車。
render::View chaseView(const core::Game& game) {
	const core::Frame middle = game.trainFrame(3.0f);
	const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
	const glm::vec3 eye =
	    middle.position - middle.forward * 15.0f + middle.right * 9.0f + worldUp * 6.0f;
	return {eye, middle.position + middle.forward * 5.0f + worldUp, worldUp, 55.0f};
}

}  // namespace

void Camera::orbit(float deltaX, float deltaY) {
	yaw += deltaX * 0.006f;
	pitch = std::clamp(pitch + deltaY * 0.006f, 0.05f, 1.45f);
}

void Camera::zoom(float wheel) {
	radius = std::clamp(radius * (1.0f - wheel * 0.1f), 20.0f, 260.0f);
}

render::View Camera::view(const core::Game& game) const {
	if (mode == CameraMode::Ride) {
		return rideView(game);
	}
	if (mode == CameraMode::Chase) {
		return chaseView(game);
	}
	if (mode == CameraMode::Top) {
		return {{0.0f, 190.0f, -5.0f}, {0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, -1.0f}, 45.0f};
	}
	const glm::vec3 center(0.0f, 8.0f, -8.0f);
	const glm::vec3 offset(std::sin(yaw) * std::cos(pitch), std::sin(pitch),
	                       std::cos(yaw) * std::cos(pitch));
	return {center + offset * radius, center, {0.0f, 1.0f, 0.0f}, 48.0f};
}

}  // namespace ui
