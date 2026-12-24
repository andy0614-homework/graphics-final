// c++17 + opengl 3.3 (glad 2.0.8) + glm 1.0.3
// Render passes.
// 各個繪圖 pass。
#include "render/renderer.h"

#include "render/scene.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace render {
namespace {

constexpr float NEAR_PLANE = 0.5f;
constexpr float FAR_PLANE = 700.0f;
constexpr int CAR_COUNT = 3;
constexpr int SHADOW_SIZE = 2048;
const glm::vec3 BEACON_POSITION(-4.0f, 26.3f, -34.0f);
constexpr float CAR_SPACING = 4.1f;
const glm::vec3 SUN_DIRECTION = glm::normalize(glm::vec3(-0.55f, 0.16f, -0.82f));

// (Re)create a colour target with a depth texture.
// 建立（或重建）含深度貼圖的繪圖目標。
void createTarget(Target& target, int width, int height) {
	if (target.frame == 0) {
		glGenFramebuffers(1, &target.frame);
		glGenTextures(1, &target.color);
		glGenTextures(1, &target.depth);
	}
	target.width = width;
	target.height = height;

	glBindTexture(GL_TEXTURE_2D, target.color);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindTexture(GL_TEXTURE_2D, target.depth);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT,
	             GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindFramebuffer(GL_FRAMEBUFFER, target.frame);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.color, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, target.depth, 0);
}

void bindTarget(const Target& target) {
	glBindFramebuffer(GL_FRAMEBUFFER, target.frame);
	glViewport(0, 0, target.width, target.height);
}

void bindTexture(int unit, GLuint texture) {
	glActiveTexture(GL_TEXTURE0 + unit);
	glBindTexture(GL_TEXTURE_2D, texture);
}

// Depth-only target for the shadow map.
// 陰影貼圖用的純深度目標。
void createShadowMap(GLuint& frame, GLuint& depth) {
	glGenFramebuffers(1, &frame);
	glGenTextures(1, &depth);
	glBindTexture(GL_TEXTURE_2D, depth);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, SHADOW_SIZE, SHADOW_SIZE, 0,
	             GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindFramebuffer(GL_FRAMEBUFFER, frame);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
}

// Flat grid; the vertex shader makes the waves.
// 平面格網；波浪由 vertex shader 產生。
void buildWaterGrid(Mesh& mesh) {
	const int cells = 160;
	const float half = 420.0f;
	const float size = half * 2.0f / cells;
	for (int x = 0; x < cells; ++x) {
		for (int z = 0; z < cells; ++z) {
			const float left = -half + x * size;
			const float back = -half + z * size;
			mesh.addQuad({left, 0.0f, back + size}, {left + size, 0.0f, back + size},
			             {left + size, 0.0f, back}, {left, 0.0f, back}, glm::vec4(0.0f));
		}
	}
}

// Model matrix that places a car on a track frame.
// 把車廂放到軌道座標框的模型矩陣。
glm::mat4 carMatrix(const core::Frame& frame) {
	return glm::mat4(glm::vec4(-frame.right, 0.0f), glm::vec4(frame.up, 0.0f),
	                 glm::vec4(frame.forward, 0.0f), glm::vec4(frame.position, 1.0f));
}

}  // namespace

bool Renderer::init(const std::filesystem::path& assets, const core::Game& game) {
	const std::filesystem::path folder = assets / "shaders";
	bool isLoaded = sceneShader.load(folder, "scene.vert", "scene.frag");
	isLoaded = skyShader.load(folder, "screen.vert", "sky.frag") && isLoaded;
	isLoaded = waterShader.load(folder, "water.vert", "water.frag") && isLoaded;
	isLoaded = brightShader.load(folder, "screen.vert", "bright.frag") && isLoaded;
	isLoaded = blurShader.load(folder, "screen.vert", "blur.frag") && isLoaded;
	isLoaded = compositeShader.load(folder, "screen.vert", "composite.frag") && isLoaded;
	if (!isLoaded) {
		return false;
	}

	glGenVertexArrays(1, &emptyArray);
	createShadowMap(shadowFrame, shadowDepth);
	buildScenery(scenery);
	scenery.upload();
	const CarKind kinds[CAR_COUNT] = {CarKind::Head, CarKind::Conductor, CarKind::Cargo};
	for (int i = 0; i < CAR_COUNT; ++i) {
		buildCar(cars[i], kinds[i]);
		cars[i].upload();
	}
	buildHero(hero);
	hero.upload();
	buildGull(gullBody, gullWing);
	gullBody.upload();
	gullWing.upload();
	buildOrb(orb);
	orb.upload();
	for (int layer = 0; layer < 3; ++layer) {
		buildDetail(details[layer], layer);
		details[layer].upload();
	}
	buildSeaLamp(dimLamp, false);
	dimLamp.upload();
	buildSeaLamp(litLamp, true);
	litLamp.upload();
	buildBeacon(lantern, beams);
	lantern.upload();
	beams.upload();
	buildWaterGrid(water);
	water.upload();
	marker.addBlock(glm::vec3(0.0f), glm::vec3(1.4f), glm::vec4(1.0f, 0.9f, 0.2f, 0.6f));
	marker.upload();
	rebuildTrack(game);
	return true;
}

void Renderer::rebuildTrack(const core::Game& game) {
	rails.clear();
	buildTrack(rails, game.track());
	rails.upload();
}

void Renderer::resizeTargets(int width, int height, const core::QualitySettings& quality) {
	const int mainWidth = static_cast<int>(width * quality.renderScale);
	const int mainHeight = static_cast<int>(height * quality.renderScale);
	const int mirrorWidth = static_cast<int>(width * quality.reflectionScale) + 1;
	const int mirrorHeight = static_cast<int>(height * quality.reflectionScale) + 1;
	if (main.width != mainWidth || main.height != mainHeight) {
		createTarget(main, mainWidth, mainHeight);
	}
	if (reflection.width != mirrorWidth || reflection.height != mirrorHeight) {
		createTarget(reflection, mirrorWidth, mirrorHeight);
		createTarget(refraction, mirrorWidth, mirrorHeight);
	}
	if (bloomA.width != width / 4 + 1 || bloomA.height != height / 4 + 1) {
		createTarget(bloomA, width / 4 + 1, height / 4 + 1);
		createTarget(bloomB, width / 4 + 1, height / 4 + 1);
	}
}

float Renderer::gpuMilliseconds() const {
	return timer.milliseconds();
}

void Renderer::drawSky(const glm::mat4& viewProjection, const glm::vec3& eye, float time) {
	glDisable(GL_DEPTH_TEST);
	skyShader.use();
	skyShader.set("uInverseViewProjection", glm::inverse(viewProjection));
	skyShader.set("uSunDirection", SUN_DIRECTION);
	skyShader.set("uCameraPos", eye);
	skyShader.set("uTime", time);
	skyShader.set("uStyle", style);
	glBindVertexArray(emptyArray);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glEnable(GL_DEPTH_TEST);
}

void Renderer::drawWorld(const core::Game& game, const glm::mat4& viewProjection,
                         const glm::vec3& eye, const glm::vec4& clipPlane, float time,
                         bool isPointsVisible) {
	sceneShader.use();
	sceneShader.set("uViewProjection", viewProjection);
	sceneShader.set("uOpacity", 1.0f);
	sceneShader.set("uStyle", style);
	sceneShader.set("uShadowMap", 3);
	sceneShader.set("uLightViewProjection", lightViewProjection);
	sceneShader.set("uSunDirection", SUN_DIRECTION);
	sceneShader.set("uCameraPos", eye);
	sceneShader.set("uClipPlane", clipPlane);
	sceneShader.set("uTime", time);
	sceneShader.set("uModel", glm::mat4(1.0f));
	scenery.draw();
	rails.draw();
	for (int layer = 0; layer < game.quality().detailLayers; ++layer) {
		details[layer].draw();
	}

	for (int i = 0; i < CAR_COUNT; ++i) {
		sceneShader.set("uModel", carMatrix(game.trainFrame(CAR_SPACING * i)));
		cars[i].draw();
		if (i == 0 && !isHeroHidden) {
			hero.draw();
		}
	}
	drawCombat(game);

	for (int i = 0; i < game.story().lampCount(); ++i) {
		sceneShader.set("uModel", glm::translate(glm::mat4(1.0f), game.lampPosition(i)));
		if (game.story().isLit(i)) {
			litLamp.draw();
			continue;
		}
		dimLamp.draw();
	}
	if (game.story().isComplete()) {
		sceneShader.set("uModel", glm::translate(glm::mat4(1.0f), BEACON_POSITION));
		lantern.draw();
	}

	if (!isPointsVisible) {
		return;
	}
	for (const glm::vec3& point : game.track().points()) {
		sceneShader.set("uModel", glm::translate(glm::mat4(1.0f), point));
		marker.draw();
	}
}

void Renderer::drawCombat(const core::Game& game) {
	if (game.mode() != core::GameMode::Shooting) {
		return;
	}
	const glm::vec3 center = game.heroPosition();
	const glm::mat3 basis = game.heroBasis();
	const glm::vec3 up(0.0f, 1.0f, 0.0f);
	const glm::vec3 nose(0.0f, 0.0f, 1.0f);
	for (const core::Gull& gull : game.combat().gulls()) {
		const glm::vec3 offset = basis * gull.offset;
		// Face the train while diving, away from it while leaving.
		// 俯衝時面向列車，離開時背向。
		float turn = std::atan2(-offset.x, -offset.z);
		if (gull.isLeaving) {
			turn = std::atan2(offset.x, offset.z);
		}
		glm::mat4 placed = glm::translate(glm::mat4(1.0f), center + offset);
		placed = glm::scale(glm::rotate(placed, turn, up), glm::vec3(1.25f));
		sceneShader.set("uModel", placed);
		gullBody.draw();

		const float flap = std::sin(gull.age * 9.0f) * 0.6f;
		sceneShader.set("uModel", glm::rotate(placed, flap, nose));
		gullWing.draw();
		const glm::mat4 mirrored = glm::rotate(placed, 3.14159265f, up);
		sceneShader.set("uModel", glm::rotate(mirrored, flap, nose));
		gullWing.draw();
	}
	for (const core::Shot& shot : game.combat().shots()) {
		sceneShader.set("uModel", glm::translate(glm::mat4(1.0f), center + basis * shot.offset));
		orb.draw();
	}
}

void Renderer::drawWater(const glm::mat4& viewProjection, const glm::vec3& eye, float time) {
	waterShader.use();
	waterShader.set("uViewProjection", viewProjection);
	waterShader.set("uSunDirection", SUN_DIRECTION);
	waterShader.set("uCameraPos", eye);
	waterShader.set("uTime", time);
	waterShader.set("uStyle", style);
	waterShader.set("uNear", NEAR_PLANE);
	waterShader.set("uFar", FAR_PLANE);
	waterShader.set("uReflection", 0);
	waterShader.set("uRefraction", 1);
	waterShader.set("uRefractionDepth", 2);
	bindTexture(0, reflection.color);
	bindTexture(1, refraction.color);
	bindTexture(2, refraction.depth);
	water.draw();
}

void Renderer::drawBeams(const glm::mat4& viewProjection, float time) {
	const glm::mat4 placed = glm::translate(glm::mat4(1.0f), BEACON_POSITION);
	sceneShader.use();
	sceneShader.set("uViewProjection", viewProjection);
	sceneShader.set("uModel", glm::rotate(placed, time * 0.6f, glm::vec3(0.0f, 1.0f, 0.0f)));
	sceneShader.set("uOpacity", 0.16f);

	// Additive light that does not hide what is behind it.
	// 加色光束，不遮住後面的東西。
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	glDepthMask(GL_FALSE);
	beams.draw();
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

void Renderer::drawShadowMap(const core::Game& game, float time) {
	const glm::vec3 toSun = glm::normalize(glm::vec3(SUN_DIRECTION.x, 0.34f, SUN_DIRECTION.z));
	const glm::vec3 center(0.0f, 0.0f, -10.0f);
	lightViewProjection = glm::ortho(-100.0f, 100.0f, -100.0f, 100.0f, 10.0f, 420.0f) *
	                      glm::lookAt(center + toSun * 200.0f, center, glm::vec3(0.0f, 1.0f, 0.0f));

	bindTexture(3, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowFrame);
	glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
	glClear(GL_DEPTH_BUFFER_BIT);
	// Draw with cartoon shading so the shadow map is never sampled here.
	// 用卡通著色繪製，確保此 pass 不會取樣陰影貼圖。
	const int shown = style;
	style = 0;
	drawWorld(game, lightViewProjection, center, glm::vec4(0.0f), time, false);
	style = shown;
	bindTexture(3, shadowDepth);
	glActiveTexture(GL_TEXTURE0);
}

void Renderer::drawPost(int width, int height, int blurPasses) {
	glDisable(GL_DEPTH_TEST);
	glBindVertexArray(emptyArray);

	bindTarget(bloomA);
	brightShader.use();
	brightShader.set("uImage", 0);
	bindTexture(0, main.color);
	glDrawArrays(GL_TRIANGLES, 0, 3);

	// Alternate horizontal and vertical blur passes.
	// 水平與垂直模糊交替進行。
	blurShader.use();
	blurShader.set("uImage", 0);
	for (int i = 0; i < blurPasses; ++i) {
		bindTarget(bloomB);
		blurShader.set("uStep", glm::vec2(1.3f / bloomA.width, 0.0f));
		bindTexture(0, bloomA.color);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		bindTarget(bloomA);
		blurShader.set("uStep", glm::vec2(0.0f, 1.3f / bloomA.height));
		bindTexture(0, bloomB.color);
		glDrawArrays(GL_TRIANGLES, 0, 3);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, width, height);
	compositeShader.use();
	compositeShader.set("uImage", 0);
	compositeShader.set("uStyle", style);
	compositeShader.set("uUiScale", std::max(1.0f, height / 900.0f));
	compositeShader.set("uTime", shaderTime);
	compositeShader.set("uBloom", 1);
	compositeShader.set("uDepth", 2);
	compositeShader.set("uTexel", glm::vec2(1.0f / width, 1.0f / height));
	compositeShader.set("uNear", NEAR_PLANE);
	compositeShader.set("uFar", FAR_PLANE);
	bindTexture(0, main.color);
	bindTexture(1, bloomA.color);
	bindTexture(2, main.depth);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glActiveTexture(GL_TEXTURE0);
}

void Renderer::draw(const core::Game& game, const View& view, int width, int height, float time,
                    bool isPointsVisible) {
	const core::QualitySettings quality = game.quality();
	resizeTargets(width, height, quality);
	timer.begin();
	const glm::mat4 projection = glm::perspective(
	    glm::radians(view.fieldOfView), static_cast<float>(width) / height, NEAR_PLANE, FAR_PLANE);
	const glm::mat4 viewProjection = projection * glm::lookAt(view.eye, view.target, view.up);

	// Reflection: mirror the world across the water plane.
	// 反射：把世界沿水面鏡射。
	const glm::mat4 mirror = glm::scale(glm::mat4(1.0f), glm::vec3(1.0f, -1.0f, 1.0f));
	const glm::mat4 mirrored = viewProjection * mirror;
	const glm::vec3 mirroredEye(view.eye.x, -view.eye.y, view.eye.z);

	style = static_cast<int>(game.renderStyle());
	isHeroHidden = view.isFirstPerson;
	shaderTime = time;
	glEnable(GL_DEPTH_TEST);
	if (game.renderStyle() == core::RenderStyle::Realistic) {
		drawShadowMap(game, time);
	}
	glEnable(GL_CLIP_DISTANCE0);
	bindTarget(reflection);
	glClear(GL_DEPTH_BUFFER_BIT);
	drawSky(mirrored, mirroredEye, time);
	drawWorld(game, mirrored, mirroredEye, glm::vec4(0.0f, 1.0f, 0.0f, 0.15f), time, false);

	bindTarget(refraction);
	glClear(GL_DEPTH_BUFFER_BIT);
	drawSky(viewProjection, view.eye, time);
	drawWorld(game, viewProjection, view.eye, glm::vec4(0.0f, -1.0f, 0.0f, 0.4f), time, false);
	glDisable(GL_CLIP_DISTANCE0);

	bindTarget(main);
	glClear(GL_DEPTH_BUFFER_BIT);
	drawSky(viewProjection, view.eye, time);
	drawWorld(game, viewProjection, view.eye, glm::vec4(0.0f), time, isPointsVisible);
	waterShader.use();
	waterShader.set("uWaveOctaves", quality.waveOctaves);
	drawWater(viewProjection, view.eye, time);
	if (game.story().isComplete()) {
		drawBeams(viewProjection, time);
	}
	drawPost(width, height, quality.blurPasses);
	timer.end();
}

}  // namespace render
