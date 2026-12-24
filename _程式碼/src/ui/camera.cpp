// c++17 + glm 1.0.3
// Camera placement.
// 攝影機定位。
#include "ui/camera.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace ui {
namespace {

// Higher is snappier; comfort follows more slowly.
// 數值越大越跟手；防暈模式跟得較慢。
constexpr float COMFORT_FOLLOW = 3.0f;
constexpr float WILD_FOLLOW = 12.0f;
constexpr float LOOK_SPEED = 0.0022f;
constexpr float NORMAL_FIELD = 66.0f;
constexpr float SCOPE_FIELD = 17.0f;
// Wider view while shooting shows more around and feels steadier.
// 射擊時視野較寬，看得到四周也較穩。
constexpr float AIM_FIELD = 72.0f;
// Below this the car is in a loop and comfort cameras hold their direction.
// 低於此值代表正在迴圈中，防暈鏡頭維持原方向。
constexpr float UPRIGHT = 0.6f;
const glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);

// Bank into the turn (only when comfort is off).
// 轉彎時側傾（僅關閉防暈時）。
glm::vec3 bankedUp(const core::Game& game, const glm::vec3& forward) {
	const core::Frame ahead = game.trainFrame(-10.0f);
	const float turn = glm::cross(forward, ahead.forward).y;
	const float roll = std::clamp(-turn * 0.9f, -0.6f, 0.6f);
	const glm::mat4 tilt = glm::rotate(glm::mat4(1.0f), roll, forward);
	return glm::vec3(tilt * glm::vec4(WORLD_UP, 0.0f));
}

}  // namespace

void Camera::orbit(float deltaX, float deltaY) {
	yaw += deltaX * 0.006f;
	pitch = std::clamp(pitch + deltaY * 0.006f, 0.05f, 1.45f);
}

void Camera::zoom(float wheel) {
	radius = std::clamp(radius * (1.0f - wheel * 0.1f), 20.0f, 340.0f);
}

void Camera::follow(const glm::vec3& wanted, float seconds, bool isComfort) {
	if (glm::length(heading) < 0.5f) {
		heading = wanted;
		return;
	}
	float rate = WILD_FOLLOW;
	if (isComfort) {
		rate = COMFORT_FOLLOW;
	}
	const float blend = 1.0f - std::exp(-rate * seconds);
	heading = glm::normalize(glm::mix(heading, wanted, blend));
}

// Look forward from just above the hero's head.
// 從主角頭頂往前看。
render::View Camera::rideView(const core::Game& game, float seconds) {
	const core::Frame head = game.trainFrame(0.3f);
	const bool isComfort = game.isComfort();
	glm::vec3 up = WORLD_UP;
	float field = 66.0f;
	if (isComfort) {
		// Less pitch keeps the horizon calm, and loops do not turn the view.
		// 俯仰減小，地平線較穩；迴圈不轉動視角。
		if (head.up.y > UPRIGHT) {
			const glm::vec3 level(head.forward.x, head.forward.y * 0.4f, head.forward.z);
			follow(glm::normalize(level), seconds, true);
		} else if (glm::length(heading) < 0.5f) {
			heading = glm::vec3(0.0f, 0.0f, 1.0f);
		}
	} else {
		// Full ride: the view goes round the loop with the car.
		// 完整體驗：視角跟著車身繞迴圈。
		heading = head.forward;
		up = head.up;
		if (head.up.y > 0.9f) {
			up = bankedUp(game, head.forward);
		}
		field = std::clamp(64.0f + game.currentSpeed() * 1.5f, 66.0f, 96.0f);
	}
	const glm::vec3 eye = head.position + head.up * 2.8f;
	return {eye, eye + heading * 10.0f - WORLD_UP, up, field, true, false};
}

// Follow from behind and to the side.
// 從後方側邊跟車。
render::View Camera::chaseView(const core::Game& game, float seconds) {
	const core::Frame middle = game.trainFrame(3.0f);
	const glm::vec3 level(middle.forward.x, 0.0f, middle.forward.z);
	if (middle.up.y > UPRIGHT && glm::length(level) > 0.3f) {
		follow(glm::normalize(level), seconds, game.isComfort());
	} else if (glm::length(heading) < 0.5f) {
		heading = glm::vec3(0.0f, 0.0f, 1.0f);
	}

	const glm::vec3 side = glm::normalize(glm::cross(heading, WORLD_UP));
	const glm::vec3 eye = middle.position - heading * 15.0f + side * 9.0f + WORLD_UP * 6.5f;
	float field = 55.0f;
	if (!game.isComfort()) {
		field = std::clamp(46.0f + game.currentSpeed() * 1.2f, 52.0f, 76.0f);
	}
	return {eye, middle.position + heading * 5.0f + WORLD_UP, WORLD_UP, field, false, false};
}

void Camera::startAiming(const core::Game& game) {
	const glm::vec3 forward = game.trainFrame(0.0f).forward;
	aimYaw = std::atan2(forward.x, forward.z);
	aimPitch = 0.1f;
	isScoped = false;
}

void Camera::look(float deltaX, float deltaY) {
	float speed = LOOK_SPEED;
	if (isScoped) {
		speed = LOOK_SPEED * SCOPE_FIELD / NORMAL_FIELD;
	}
	aimYaw -= deltaX * speed;
	aimPitch = std::clamp(aimPitch - deltaY * speed, -1.0f, 1.3f);
}

void Camera::aimAt(const core::Game& game, const glm::vec3& point) {
	const glm::vec3 to = glm::normalize(point - shootingView(game).eye);
	aimYaw = std::atan2(to.x, to.z);
	aimPitch = std::asin(to.y);
}

void Camera::setScoped(bool isOn) {
	isScoped = isOn;
}

// Through the hero's eyes, aimed only by the mouse.
// 主角第一人稱，只由滑鼠控制方向。
render::View Camera::shootingView(const core::Game& game) const {
	const glm::vec3 eye =
	    game.heroPosition() + game.trainFrame(core::SEAT_SPACING * game.seat()).up * 0.8f;
	const glm::vec3 aim(std::sin(aimYaw) * std::cos(aimPitch), std::sin(aimPitch),
	                    std::cos(aimYaw) * std::cos(aimPitch));
	float field = AIM_FIELD;
	if (isScoped) {
		field = SCOPE_FIELD;
	}
	return {eye, eye + aim * 10.0f, WORLD_UP, field, true, isScoped};
}

render::View Camera::view(const core::Game& game, float seconds) {
	if (game.mode() == core::GameMode::Shooting) {
		return shootingView(game);
	}
	if (mode == CameraMode::Ride) {
		return rideView(game, seconds);
	}
	if (mode == CameraMode::Chase) {
		return chaseView(game, seconds);
	}
	if (mode == CameraMode::Top) {
		return {
		    {0.0f, 280.0f, -8.0f}, {0.0f, 0.0f, -8.0f}, {0.0f, 0.0f, -1.0f}, 45.0f, false, false};
	}
	const glm::vec3 center(0.0f, 8.0f, -8.0f);
	const glm::vec3 offset(std::sin(yaw) * std::cos(pitch), std::sin(pitch),
	                       std::cos(yaw) * std::cos(pitch));
	return {center + offset * radius, center, WORLD_UP, 48.0f, false, false};
}

}  // namespace ui
