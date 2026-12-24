// c++17 + opengl 3.3 (glad 2.0.8) + glm 1.0.3
// Multi-pass renderer: reflection, refraction, scene, bloom and outline.
// 多 pass 繪圖：反射、折射、主場景、bloom 與描邊。
#pragma once

#include "core/game.h"
#include "render/creatures.h"
#include "render/effects.h"
#include "render/gpu_timer.h"
#include "render/mesh.h"
#include "render/shader.h"

namespace render {

// Camera placement produced by the UI.
// UI 決定的攝影機位置。
struct View {
	glm::vec3 eye;
	glm::vec3 target;
	glm::vec3 up;
	float fieldOfView;
	// Seeing through the hero's eyes.
	// 是否為主角第一人稱。
	bool isFirstPerson;
	// Looking through the sniper scope.
	// 是否開著狙擊鏡。
	bool isScoped;
};

// Off-screen render target.
// 離屏繪圖目標。
struct Target {
	GLuint frame = 0;
	GLuint color = 0;
	GLuint depth = 0;
	int width = 0;
	int height = 0;
};

class Renderer {
public:
	// Load shaders and build static meshes.
	// 載入 shader 並建立靜態網格。
	bool init(const std::filesystem::path& assets, const core::Game& game);

	// Rebuild the rails after the curve changes.
	// 曲線改變後重建鐵軌。
	void rebuildTrack(const core::Game& game);

	// Draw one frame into the window.
	// 把一幀畫到視窗。
	void draw(const core::Game& game, const View& view, int width, int height, float time,
	          bool isPointsVisible);

	// Turn combat events into effects seen from this view.
	// 依目前視角把戰鬥事件轉成特效。
	void addEvents(const std::vector<core::CombatEvent>& events, const View& view);
	void updateEffects(float seconds, bool isShooting);

	// GPU time of a recent frame.
	// 近期某一幀的 GPU 時間。
	float gpuMilliseconds() const;

private:
	void resizeTargets(int width, int height, const core::QualitySettings& quality);
	void drawWorld(const core::Game& game, const glm::mat4& viewProjection, const glm::vec3& eye,
	               const glm::vec4& clipPlane, float time, bool isPointsVisible);
	// Enemies and falling bodies of the shooting mode.
	// 射擊模式的敵人與墜落屍體。
	void drawCombat(const core::Game& game);
	void drawCreature(int type, glm::mat4 placed, float age);

	// Blood, tracers and the weapon in hand, on top of the water.
	// 血、曳光與手上武器，畫在水面之上。
	void drawEffects(const core::Game& game, const View& view);
	// The held weapon, posed for recoil or reload.
	// 手上的武器，依後座或換彈擺姿勢。
	void drawHeldWeapon(const core::Game& game, const glm::mat4& camera);
	void drawSky(const glm::mat4& viewProjection, const glm::vec3& eye, float time);
	void drawWater(const glm::mat4& viewProjection, const glm::vec3& eye, float time);
	void drawBeams(const glm::mat4& viewProjection, float time);
	// Depth of the scene seen from the sun.
	// 從太陽看出去的場景深度。
	void drawShadowMap(const core::Game& game, float time);
	void drawPost(int width, int height, int blurPasses);

	Shader sceneShader;
	Shader skyShader;
	Shader waterShader;
	Shader brightShader;
	Shader blurShader;
	Shader compositeShader;
	Mesh scenery;
	Mesh rails;
	Mesh lowBeam;
	Mesh plainSign;
	Mesh faultSign;
	Mesh brokenBox;
	Mesh fixedBox;
	Mesh ammoCrate;
	int shownRails = 0;
	float waveTime = 0.0f;
	Mesh cars[core::SEAT_COUNT];
	Mesh hero;
	Mesh bodies[CREATURE_COUNT];
	Mesh parts[CREATURE_COUNT];
	WeaponMesh weapons[WEAPON_COUNT];
	Mesh supportHand;
	Mesh people[core::BEACH_PEOPLE];
	Effects effects;
	Mesh marker;
	Mesh water;
	Mesh dimLamp;
	Mesh litLamp;
	Mesh lantern;
	Mesh beams;
	Mesh details[3];
	GpuTimer timer;
	GLuint shadowFrame = 0;
	GLuint shadowDepth = 0;
	glm::mat4 lightViewProjection{1.0f};
	int style = 0;
	bool isHeroHidden = false;
	float shaderTime = 0.0f;
	Target reflection;
	Target refraction;
	Target main;
	Target bloomA;
	Target bloomB;
	GLuint emptyArray = 0;
};

}  // namespace render
