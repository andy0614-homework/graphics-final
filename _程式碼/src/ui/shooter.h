// c++17 + glfw 3.5.1
// Mouse-look controls of the shooting mode: capture, aim, fire and scope.
// 射擊模式的滑鼠操作：鎖定游標、瞄準、開火與開鏡。
#pragma once

#include "core/game.h"
#include "ui/camera.h"

struct GLFWwindow;

namespace ui {

class Shooter {
public:
	// Show or hide the cursor (Esc).
	// 顯示或隱藏游標（Esc）。
	void toggleRelease();

	// Read the mouse for one frame; canCapture is false while a panel needs the cursor.
	// 讀取本幀滑鼠；有面板需要游標時 canCapture 為 false。
	void update(GLFWwindow* window, core::Game& game, Camera& camera, bool canCapture);

	bool isCaptured() const;

private:
	void capture(GLFWwindow* window, bool isWanted);
	void fire(GLFWwindow* window, core::Game& game, Camera& camera);

	double lastX = 0.0;
	double lastY = 0.0;
	bool isLocked = false;
	bool isReleased = false;
	bool wasShooting = false;
	bool wasPressed = false;
};

}  // namespace ui
