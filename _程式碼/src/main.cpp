// c++17 + opengl 3.3 + glfw 3.5.1 + dear imgui 1.93.1
// Entry point: window, input and the frame loop.
// 程式入口：視窗、輸入與主迴圈。
// Performance check: --run seconds (prints FPS, then quits)
// 效能檢查：--run 秒數（印出 FPS 後結束）
// Test options: --shot file.ppm --view 0..3 --time seconds --advanced --style-menu
// 測試參數：--shot 檔名.ppm --view 0..3 --time 秒數 --advanced --style-menu
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include "core/log.h"
#include "ui/hud.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
// Ask laptops with two GPUs to use the fast one.
// 要求雙顯卡筆電使用高效能顯卡。
extern "C" __declspec(dllexport) unsigned long NvOptimusEnablement = 1;
extern "C" __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
// 1 ms timer resolution so the frame limiter does not oversleep.
// 計時器精度設為 1 ms，避免限幀睡過頭。
extern "C" __declspec(dllimport) unsigned int __stdcall timeBeginPeriod(unsigned int);
// A Chinese input method would swallow letter keys such as E and R.
// 中文輸入法會吃掉 E、R 等字母鍵。
extern "C" __declspec(dllimport) int __stdcall ImmDisableIME(unsigned long);
// Physical key state, which no input method can swallow.
// 實體按鍵狀態，輸入法攔不到。
extern "C" __declspec(dllimport) short __stdcall GetAsyncKeyState(int);
extern "C" __declspec(dllimport) unsigned long __stdcall GetModuleFileNameW(void*, wchar_t*,
                                                                            unsigned long);
#endif

namespace {

struct Options {
	std::string shotPath;
	float time = 0.0f;
	int view = -1;
	int quality = -1;
	float runSeconds = 0.0f;
	bool isAdvanced = false;
	bool isFinale = false;
	int style = -1;
	bool isStorySkipped = false;
	bool isStyleMenuOpen = false;
	int mode = 1;
	float fightSeconds = 0.0f;
	int seed = -1;
	int weapon = 0;
	bool isHosting = false;
	std::string joinAddress;
	bool isScoped = false;
	// Screenshot a reload at this fraction.
	// 截取換彈到這個進度的畫面。
	float reloadAt = 0.0f;
	// Screenshot facing the newest enemy.
	// 截圖時面向最新出現的敵人。
	bool isLooking = false;
};

// Everything the GLFW callbacks need.
// GLFW 回呼需要的全部物件。
struct App {
	core::Game game;
	ui::Camera camera;
	ui::Hud hud;
	render::Renderer renderer;
	// Screenshot and speed tests leave the real cursor alone.
	// 截圖與效能測試不鎖定真正的游標。
	bool isAutomated = false;
	bool isScopeForced = false;
};

// Screenshot fights shoot once every this many frames.
// 截圖模擬時每隔幾幀開一槍。
constexpr int SHOT_EVERY = 24;

struct KeyBinding {
	int key;
	ui::Action action;
};

// Physical keys mapped to abstract actions.
// 實體按鍵對應到抽象動作。
const KeyBinding KEY_MAP[] = {
    {GLFW_KEY_SPACE, ui::Action::Jump},        {GLFW_KEY_1, ui::Action::ViewRide},
    {GLFW_KEY_2, ui::Action::ViewChase},       {GLFW_KEY_3, ui::Action::ViewFree},
    {GLFW_KEY_4, ui::Action::ViewTop},         {GLFW_KEY_TAB, ui::Action::ToggleAdvanced},
    {GLFW_KEY_L, ui::Action::ToggleLanguage},  {GLFW_KEY_E, ui::Action::Interact},
    {GLFW_KEY_V, ui::Action::NextStyle},       {GLFW_KEY_ENTER, ui::Action::Interact},
    {GLFW_KEY_M, ui::Action::NextMode},        {GLFW_KEY_ESCAPE, ui::Action::ReleaseCursor},
    {GLFW_KEY_Q, ui::Action::LastWeapon},      {GLFW_KEY_C, ui::Action::Duck},
    {GLFW_KEY_P, ui::Action::ToggleRun},       {GLFW_KEY_A, ui::Action::SwitchLeft},
    {GLFW_KEY_D, ui::Action::SwitchRight},     {GLFW_KEY_LEFT, ui::Action::SwitchLeft},
    {GLFW_KEY_RIGHT, ui::Action::SwitchRight}, {GLFW_KEY_R, ui::Action::Reload},
    {GLFW_KEY_N, ui::Action::ToggleMute},
};

Options parseOptions(int argc, char** argv) {
	Options options;
	for (int i = 1; i < argc; ++i) {
		const std::string name = argv[i];
		if (name == "--style-menu") {
			options.isStyleMenuOpen = true;
		} else if (name == "--mode" && i + 1 < argc) {
			options.mode = std::atoi(argv[++i]);
		} else if (name == "--fight" && i + 1 < argc) {
			options.fightSeconds = std::strtof(argv[++i], nullptr);
		} else if (name == "--seed" && i + 1 < argc) {
			options.seed = std::atoi(argv[++i]);
		} else if (name == "--weapon" && i + 1 < argc) {
			options.weapon = std::atoi(argv[++i]);
		} else if (name == "--reload" && i + 1 < argc) {
			options.reloadAt = std::strtof(argv[++i], nullptr);
		} else if (name == "--look") {
			options.isLooking = true;
		} else if (name == "--scope") {
			options.isScoped = true;
		} else if (name == "--skip-story") {
			options.isStorySkipped = true;
		} else if (name == "--style" && i + 1 < argc) {
			options.style = std::atoi(argv[++i]);
		} else if (name == "--host") {
			options.isHosting = true;
		} else if (name == "--join" && i + 1 < argc) {
			options.joinAddress = argv[++i];
		} else if (name == "--finale") {
			options.isFinale = true;
		} else if (name == "--advanced") {
			options.isAdvanced = true;
		} else if (name == "--shot" && i + 1 < argc) {
			options.shotPath = argv[++i];
		} else if (name == "--time" && i + 1 < argc) {
			options.time = std::strtof(argv[++i], nullptr);
		} else if (name == "--run" && i + 1 < argc) {
			options.runSeconds = std::strtof(argv[++i], nullptr);
		} else if (name == "--quality" && i + 1 < argc) {
			options.quality = std::atoi(argv[++i]);
		} else if (name == "--view" && i + 1 < argc) {
			options.view = std::atoi(argv[++i]);
		}
	}
	return options;
}

// Folder that holds the executable and its assets.
// 執行檔與素材所在資料夾。
std::filesystem::path executableFolder(const char* argument) {
#ifdef _WIN32
	wchar_t buffer[1024] = L"";
	GetModuleFileNameW(nullptr, buffer, 1024);
	(void)argument;
	return std::filesystem::path(buffer).parent_path();
#else
	return std::filesystem::absolute(argument).parent_path();
#endif
}

#ifdef _WIN32
// Windows virtual key of a GLFW key; letters, digits and space already match.
// GLFW 按鍵對應的 Windows 虛擬鍵；字母、數字與空白鍵本來就相同。
int virtualKey(int key) {
	if (key == GLFW_KEY_TAB) {
		return 0x09;
	}
	if (key == GLFW_KEY_ENTER) {
		return 0x0D;
	}
	if (key == GLFW_KEY_ESCAPE) {
		return 0x1B;
	}
	return key;
}

// Read the keyboard directly so a Chinese input method cannot block the keys.
// 直接讀鍵盤，中文輸入法擋不住。
void pollKeys(GLFWwindow* window, App& app) {
	static bool wasDown[std::size(KEY_MAP)] = {};
	const bool isFocused = glfwGetWindowAttrib(window, GLFW_FOCUSED) != 0;
	for (size_t i = 0; i < std::size(KEY_MAP); ++i) {
		const bool isDown = isFocused && GetAsyncKeyState(virtualKey(KEY_MAP[i].key)) < 0;
		if (isDown && !wasDown[i] && !ImGui::GetIO().WantTextInput) {
			app.hud.apply(KEY_MAP[i].action, app.game, app.camera);
		}
		wasDown[i] = isDown;
	}
}
#else
void onKey(GLFWwindow* window, int key, int, int action, int) {
	if (action != GLFW_PRESS || ImGui::GetIO().WantTextInput) {
		return;
	}
	App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
	for (const KeyBinding& binding : KEY_MAP) {
		if (binding.key == key) {
			app->hud.apply(binding.action, app->game, app->camera);
		}
	}
}
#endif

void onScroll(GLFWwindow* window, double, double offsetY) {
	if (ImGui::GetIO().WantCaptureMouse) {
		return;
	}
	App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
	if (app->game.mode() != core::GameMode::Shooting) {
		app->camera.zoom(static_cast<float>(offsetY));
		return;
	}
	// The wheel cycles weapons while shooting.
	// 射擊時滾輪切換武器。
	int step = 1;
	if (offsetY > 0.0) {
		step = -1;
	}
	const std::string index = std::to_string(app->game.combat().weaponIndex() + step);
	app->game.handleRequest("POST", "/combat/weapon", "{\"index\":" + index + "}");
}

// Open a window with an OpenGL 3.3 core context.
// 開啟 OpenGL 3.3 core 視窗。
GLFWwindow* createWindow() {
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
	GLFWwindow* window = glfwCreateWindow(1280, 720, "The Last Lighthouse Line", nullptr, nullptr);
	if (window == nullptr) {
		LOG_ERROR("cannot create an OpenGL 3.3 window");
		return nullptr;
	}
	glfwMakeContextCurrent(window);
	// The limiter paces the loop; the compositor prevents tearing in a window.
	// 由限幀器控制節奏；視窗模式下由合成器避免畫面撕裂。
	glfwSwapInterval(0);
	if (gladLoadGL(glfwGetProcAddress) == 0) {
		LOG_ERROR("cannot load OpenGL functions");
		return nullptr;
	}
	LOG_INFO(std::string("GPU: ") + reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
	return window;
}

// Start Dear ImGui; our callbacks are installed first so it can chain them.
// 啟動 Dear ImGui；先裝自己的回呼，讓它串接。
void startInterface(GLFWwindow* window, App& app, const std::filesystem::path& assets) {
	glfwSetWindowUserPointer(window, &app);
#ifndef _WIN32
	glfwSetKeyCallback(window, onKey);
#endif
	glfwSetScrollCallback(window, onScroll);

	ImGui::CreateContext();
	ImGui::GetIO().IniFilename = nullptr;
	float scale = 1.0f;
	glfwGetWindowContentScale(window, &scale, nullptr);
	app.hud.init(assets, scale);
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330 core");
}

// Save the window content as a PPM image.
// 把視窗畫面存成 PPM 影像。
void saveScreenshot(const std::string& path, int width, int height) {
	std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	std::ofstream file(std::filesystem::u8path(path), std::ios::binary);
	file << "P6\n" << width << " " << height << "\n255\n";
	for (int row = height - 1; row >= 0; --row) {
		file.write(
		    reinterpret_cast<const char*>(pixels.data()) + static_cast<size_t>(row) * width * 3,
		    static_cast<std::streamsize>(width) * 3);
	}
}

// Drag on empty space rotates the free view.
// 在空白處拖曳可旋轉自由視角。
void handleDrag(ui::Camera& camera) {
	const ImGuiIO& io = ImGui::GetIO();
	if (io.WantCaptureMouse || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
		return;
	}
	camera.orbit(-io.MouseDelta.x, io.MouseDelta.y);
}

// Hold the loop to 60 frames per second on faster screens.
// 在高更新率螢幕上也把迴圈限制在每秒 60 幀。
void waitForNextFrame(std::chrono::steady_clock::time_point& deadline) {
	const auto frame = std::chrono::microseconds(16667);
	const auto margin = std::chrono::milliseconds(2);
	if (deadline - std::chrono::steady_clock::now() > margin) {
		std::this_thread::sleep_until(deadline - margin);
	}
	while (std::chrono::steady_clock::now() < deadline) {
		std::this_thread::yield();
	}
	// A late frame restarts the schedule instead of catching up.
	// 落後時重新排程，不追趕。
	deadline = std::max(deadline, std::chrono::steady_clock::now() - margin) + frame;
}

// Update, draw the world, then draw the interface.
// 更新、畫場景、再畫介面。
void runFrame(App& app, GLFWwindow* window, float seconds, float time) {
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
	const bool isShooting = app.game.mode() == core::GameMode::Shooting;
	// Dragging a control point must not turn the camera too.
	// 拖曳控制點時不同時旋轉攝影機。
	if (!isShooting && !app.hud.editor.isGrabbing()) {
		handleDrag(app.camera);
	}
	// The advanced panel and the result screen need the cursor.
	// 進階面板與結算畫面需要游標。
	const core::CombatPhase phase = app.game.combat().phase();
	const bool isOver = phase == core::CombatPhase::Won || phase == core::CombatPhase::Lost;
	const bool canCapture = !app.hud.isAdvancedOpen && !isOver && !app.isAutomated;
	app.hud.shooter.update(window, app.game, app.camera, canCapture);
	if (app.isScopeForced) {
		app.camera.setScoped(true);
	}
	app.game.update(seconds);
	app.hud.lan.update(app.game);
	// The track may arrive from the host.
	// 軌道可能由房主傳來。
	const render::View view = app.camera.view(app.game, seconds);
	const std::vector<core::CombatEvent> events = app.game.takeCombatEvents();
	app.renderer.addEvents(events, view);
	app.renderer.updateEffects(seconds, app.game.mode() == core::GameMode::Shooting);
	app.hud.combatView.add(events);
	app.hud.audio.playEvents(events);
	app.hud.audio.update(app.game, view, seconds);
	if (app.hud.draw(app.game, app.camera, view)) {
		app.renderer.rebuildTrack(app.game);
	}
	ImGui::Render();

	int width = 0;
	int height = 0;
	glfwGetFramebufferSize(window, &width, &height);
	if (width > 0 && height > 0) {
		app.renderer.draw(app.game, view, width, height, time, app.hud.isPointsVisible);
	}
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// Log the average frame rate, quality level and GPU time.
// 記錄平均幀率、畫質等級與 GPU 時間。
void reportPerformance(App& app, double seconds, int frames) {
	LOG_INFO("fps " + std::to_string(frames / seconds) + ", " +
	         app.game.handleRequest("GET", "/state", "").body);
}

// Used by screenshots only.
// 僅供截圖模式使用。
void shootAtFirstEnemy(App& app) {
	const glm::vec3 target = app.game.combat().enemies().front().position;
	app.camera.aimAt(app.game, target);
	const render::View view = app.camera.view(app.game, 0.0f);
	const glm::vec3 aim = view.target - view.eye;
	const std::string body = "{\"origin\":[" + std::to_string(view.eye.x) + "," +
	                         std::to_string(view.eye.y) + "," + std::to_string(view.eye.z) +
	                         "],\"direction\":[" + std::to_string(aim.x) + "," +
	                         std::to_string(aim.y) + "," + std::to_string(aim.z) + "]}";
	app.game.handleRequest("POST", "/combat/fire", body);
}

void runLoop(App& app, GLFWwindow* window, const Options& options) {
	const bool isShot = !options.shotPath.empty();
	double previous = glfwGetTime();
	double previousStamp = previous;
	int frame = 0;
	auto deadline = std::chrono::steady_clock::now();
	const double start = previous;
	int frames = 0;
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
#ifdef _WIN32
		if (!app.isAutomated) {
			pollKeys(window, app);
		}
#endif
		const double now = glfwGetTime();
		float seconds = std::min(static_cast<float>(now - previous), 0.05f);
		float time = static_cast<float>(now);
		previous = now;
		if (isShot) {
			seconds = 0.0f;
			time = options.time;
		}
		if (!isShot) {
			app.game.addFrameTiming(app.renderer.gpuMilliseconds(),
			                        static_cast<float>(now - previousStamp) * 1000.0f);
		}
		previousStamp = now;
		// Aim after the first frame, which resets the view on entering the mode.
		// 第一幀進入模式會重設視角，之後才瞄準。
		if (isShot && options.isLooking && !app.game.combat().enemies().empty()) {
			app.camera.aimAt(app.game, app.game.combat().enemies().back().position);
		}
		runFrame(app, window, seconds, time);

		// A few frames let the interface settle before the capture.
		// 先跑幾幀讓介面排版穩定再截圖。
		if (isShot && ++frame == 5) {
			int width = 0;
			int height = 0;
			glfwGetFramebufferSize(window, &width, &height);
			saveScreenshot(options.shotPath, width, height);
			return;
		}
		glfwSwapBuffers(window);
		waitForNextFrame(deadline);
		++frames;
		if (options.runSeconds > 0.0f && glfwGetTime() - start >= options.runSeconds) {
			reportPerformance(app, glfwGetTime() - start, frames);
			return;
		}
	}
}

}  // namespace

int main(int argc, char** argv) {
	const Options options = parseOptions(argc, argv);
#ifdef _WIN32
	timeBeginPeriod(1);
	// Turn the input method off for the whole program, before any window exists.
	// 在任何視窗建立前，整個程式停用輸入法。
	if (ImmDisableIME(static_cast<unsigned long>(-1)) != 0) {
		LOG_INFO("input method disabled");
	}
#endif
	if (!glfwInit()) {
		LOG_ERROR("cannot start GLFW");
		return 1;
	}
	GLFWwindow* window = createWindow();
	if (window == nullptr) {
		glfwTerminate();
		return 1;
	}

	static App app;
	// A new random track every run; screenshots stay repeatable.
	// 每次執行換一條軌道；截圖模式固定以便重現。
	unsigned int seed = static_cast<unsigned int>(
	                        std::chrono::system_clock::now().time_since_epoch().count() % 1000000) +
	                    1;
	if (!options.shotPath.empty()) {
		seed = 7;
	}
	if (options.seed >= 0) {
		seed = static_cast<unsigned int>(options.seed);
	}
	if (seed != 0) {
		app.game.handleRequest("POST", "/track/random", "{\"seed\":" + std::to_string(seed) + "}");
	}
	const std::filesystem::path assets = executableFolder(argv[0]) / "assets";
	startInterface(window, app, assets);
	if (!app.renderer.init(assets, app.game)) {
		LOG_ERROR("cannot load shaders from " + assets.u8string());
		glfwTerminate();
		return 1;
	}
	std::ifstream storyFile(assets / "story" / "story.json", std::ios::binary);
	const std::string storyText((std::istreambuf_iterator<char>(storyFile)),
	                            std::istreambuf_iterator<char>());
	app.game.loadStory(storyText);
	app.hud.audio.init(assets);
	app.game.update(options.time);
	app.hud.isAdvancedOpen = options.isAdvanced;
	app.isAutomated = !options.shotPath.empty() || options.runSeconds > 0.0f;
	app.isScopeForced = options.isScoped;
	app.hud.isPointsVisible = options.isAdvanced;
	if (options.view >= 0 && options.view <= 3) {
		app.camera.mode = static_cast<ui::CameraMode>(options.view);
	}
	if (options.quality >= 0) {
		const std::string level = std::to_string(options.quality);
		app.game.handleRequest("PUT", "/settings",
		                       "{\"autoQuality\":false,\"quality\":" + level + "}");
	}
	if (options.style >= 0) {
		const std::string style = std::to_string(options.style);
		app.game.handleRequest("PUT", "/settings", "{\"style\":" + style + "}");
	}
	if (options.isStyleMenuOpen) {
		app.hud.openStyleMenu();
	}
	if (options.isStorySkipped) {
		while (app.game.story().line() != nullptr) {
			app.game.handleRequest("POST", "/story/advance", "");
		}
	}
	if (options.mode == 1) {
		app.game.handleRequest("PUT", "/settings", "{\"mode\":1}");
	}
	if (options.isHosting) {
		app.hud.lan.host(app.game);
	}
	if (!options.joinAddress.empty()) {
		app.hud.lan.join(app.game, options.joinAddress);
	}
	// Screenshots: let the fight run, shooting a new enemy now and then.
	// 截圖用：先模擬一段戰鬥，偶爾打新出現的敵人。
	app.game.handleRequest("POST", "/combat/weapon",
	                       "{\"index\":" + std::to_string(options.weapon) + "}");
	int step = 0;
	for (float t = 0.0f; t < options.fightSeconds; t += 1.0f / 60.0f) {
		app.game.update(1.0f / 60.0f);
		// Feed the effects so blood and bodies show up in the capture.
		// 讓特效同步模擬，截圖才看得到血與屍體。
		const render::View view = app.camera.view(app.game, 1.0f / 60.0f);
		const std::vector<core::CombatEvent> events = app.game.takeCombatEvents();
		app.renderer.addEvents(events, view);
		app.renderer.updateEffects(1.0f / 60.0f, true);
		app.hud.combatView.add(events);
		++step;
		if (step % SHOT_EVERY == 0 && !app.game.combat().enemies().empty()) {
			shootAtFirstEnemy(app);
		}
	}
	if (options.reloadAt > 0.0f &&
	    app.game.handleRequest("POST", "/combat/reload", "").code == 200) {
		const core::Combat& fight = app.game.combat();
		const float wanted =
		    fight.weapons()[fight.weaponIndex()].reloadSeconds * (1.0f - options.reloadAt);
		while (fight.reloadLeft() > wanted) {
			app.game.update(1.0f / 600.0f);
		}
	}
	if (options.isFinale) {
		app.game.handleRequest("POST", "/story/finale", "");
	}
	runLoop(app, window, options);

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
