// c++17 + glfw 3.5.1 + dear imgui 1.93.1
// Mouse handling of the shooting mode.
// 射擊模式的滑鼠處理。
#include "ui/shooter.h"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <nlohmann/json.hpp>

namespace ui {
namespace {

using Json = nlohmann::json;

constexpr int SNIPER = 1;

}  // namespace

void Shooter::toggleRelease() {
	isReleased = !isReleased;
}

bool Shooter::isCaptured() const {
	return isLocked;
}

void Shooter::capture(GLFWwindow* window, bool isWanted) {
	if (isWanted == isLocked) {
		return;
	}
	isLocked = isWanted;
	ImGuiIO& io = ImGui::GetIO();
	if (isLocked) {
		glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
		// The hidden cursor must not click interface buttons.
		// 隱藏的游標不可點到介面按鈕。
		io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
		glfwGetCursorPos(window, &lastX, &lastY);
		return;
	}
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
}

void Shooter::fire(GLFWwindow* window, core::Game& game, Camera& camera) {
	const bool isPressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
	const core::Combat& fight = game.combat();
	const bool isAutomatic = fight.weapons()[fight.weaponIndex()].isAutomatic;
	const bool isTriggered = isPressed && (isAutomatic || !wasPressed);
	wasPressed = isPressed;
	if (!isTriggered) {
		return;
	}
	const render::View view = camera.view(game, 0.0f);
	const glm::vec3 aim = view.target - view.eye;
	const Json body = {{"origin", {view.eye.x, view.eye.y, view.eye.z}},
	                   {"direction", {aim.x, aim.y, aim.z}}};
	game.handleRequest("POST", "/combat/fire", body.dump());
}

void Shooter::update(GLFWwindow* window, core::Game& game, Camera& camera, bool canCapture) {
	const bool isShooting = game.mode() == core::GameMode::Shooting;
	if (isShooting && !wasShooting) {
		camera.startAiming(game);
		isReleased = false;
		// The click that chose the mode is not a shot.
		// 選模式的那一下點擊不算開火。
		wasPressed = true;
	}
	wasShooting = isShooting;

	const bool isPressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
	if (isShooting && isReleased && isPressed && !ImGui::GetIO().WantCaptureMouse) {
		isReleased = false;
		wasPressed = true;
	}
	const bool isFocused = glfwGetWindowAttrib(window, GLFW_FOCUSED) != 0;
	capture(window, isShooting && !isReleased && canCapture && isFocused);
	const bool isScoping = isLocked && game.combat().weaponIndex() == SNIPER &&
	                       glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
	camera.setScoped(isScoping);
	if (!isLocked) {
		return;
	}
	double x = 0.0;
	double y = 0.0;
	glfwGetCursorPos(window, &x, &y);
	camera.look(static_cast<float>(x - lastX), static_cast<float>(y - lastY));
	lastX = x;
	lastY = y;
	fire(window, game, camera);
}

}  // namespace ui
