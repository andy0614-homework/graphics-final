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
// Models are built small and enlarged here.
// 模型以小尺寸建立，繪製時放大。
constexpr float CREATURE_SIZE = 1.5f;
// The boss is drawn this many times larger than a gull.
// Boss 比海鷗大的倍數。
constexpr float BOSS_SCALE = 2.8f;
constexpr int SHADOW_SIZE = 2048;
const glm::vec3 BEACON_POSITION(-4.0f, 26.3f, -34.0f);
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

// 0 before start, 1 after end, eased in between.
// 起點前為 0、終點後為 1，中間平滑過渡。
float ease(float from, float to, float value) {
	const float t = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

// Offsets of the moving parts at one moment of a reload.
// 換彈某一刻各部件的位移。
struct ReloadPose {
	float lowered;
	float magazine;
	float slide;
	float slap;
	bool isHandShown;
};

// Tilt the gun, drop the old magazine, push in a new one, then rack the slide.
// 傾槍、丟舊彈匣、插新彈匣、拉滑套。
ReloadPose reloadPose(float progress) {
	ReloadPose pose{0.0f, 0.0f, 0.0f, 0.0f, false};
	pose.lowered = ease(0.0f, 0.16f, progress) - ease(0.84f, 1.0f, progress);
	if (progress > 0.18f && progress < 0.42f) {
		const float fall = (progress - 0.18f) / 0.24f;
		pose.magazine = -1.8f * fall * fall;
	} else if (progress >= 0.42f && progress < 0.70f) {
		pose.magazine = -1.3f * (1.0f - ease(0.42f, 0.68f, progress));
		pose.isHandShown = true;
	}
	if (progress > 0.68f && progress < 0.78f) {
		pose.slap = std::sin((progress - 0.68f) / 0.10f * 3.14159265f);
		pose.isHandShown = progress < 0.74f;
	}
	if (progress > 0.80f && progress < 0.96f) {
		pose.slide = -0.24f * std::sin((progress - 0.80f) / 0.16f * 3.14159265f);
	}
	return pose;
}

// The lighthouse shines after the story ends, or once shooting circuits are all fixed.
// 劇情完成，或射擊模式所有電路修好時，燈塔才會發光。
bool isLighthouseLit(const core::Game& game) {
	const bool isPowered = game.mode() == core::GameMode::Shooting && game.combat().faults() == 0;
	return game.story().isComplete() || isPowered;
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
	const CarPart shapes[core::SEAT_COUNT] = {CarPart::Front, CarPart::Middle, CarPart::Middle,
	                                          CarPart::Back};
	for (int i = 0; i < core::SEAT_COUNT; ++i) {
		buildCar(cars[i], shapes[i]);
		cars[i].upload();
	}

	buildHero(hero);
	hero.upload();
	buildBeam(lowBeam);
	lowBeam.upload();
	buildForkSign(plainSign, false);
	plainSign.upload();
	buildForkSign(faultSign, true);
	faultSign.upload();
	buildFuseBox(brokenBox, false);
	brokenBox.upload();
	buildFuseBox(fixedBox, true);
	fixedBox.upload();
	buildAmmoCrate(ammoCrate);
	ammoCrate.upload();

	for (int i = 0; i < CREATURE_COUNT; ++i) {
		buildCreature(i, bodies[i], parts[i]);
		bodies[i].upload();
		parts[i].upload();
	}
	for (int i = 0; i < WEAPON_COUNT; ++i) {
		buildWeapon(i, weapons[i]);
		weapons[i].body.upload();
		weapons[i].magazine.upload();
		weapons[i].slide.upload();
	}
	buildSupportHand(supportHand);
	supportHand.upload();
	for (int i = 0; i < core::BEACH_PEOPLE; ++i) {
		if (i < core::FIRST_SWIMMER) {
			buildPerson(people[i], i);
		} else {
			buildSwimmer(people[i], i);
		}
		people[i].upload();
	}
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
	buildTrack(rails, game.track(), game.jumps().blownStart(), game.jumps().blownEnd(),
	           game.fork());
	shownRails = game.railsRevision();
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

	const core::Fork& fork = game.fork();
	if (game.mode() == core::GameMode::Shooting && fork.isActive()) {
		const core::Track& loop = game.track();
		const float place = fork.start() + 6.0f;
		const core::Frame frame = loop.frameAt(loop.parameterAt(place));
		for (int side : {core::FORK_LEFT, core::FORK_RIGHT}) {
			core::Frame spot = frame;
			spot.position += spot.right * (3.6f * side);
			sceneShader.set("uModel", carMatrix(spot));
			if (side == fork.faultSide()) {
				faultSign.draw();
				continue;
			}
			plainSign.draw();
		}
		core::Frame box = loop.frameAt(loop.parameterAt(fork.boxAt()));
		fork.shift(box, fork.boxAt(), fork.faultSide());
		box.position += box.right * (2.0f * fork.faultSide());
		sceneShader.set("uModel", carMatrix(box));
		core::Frame crate = loop.frameAt(loop.parameterAt(fork.boxAt()));
		fork.shift(crate, fork.boxAt(), -fork.faultSide());
		crate.position -= crate.right * (2.0f * fork.faultSide());
		sceneShader.set("uModel", carMatrix(crate));
		ammoCrate.draw();
		sceneShader.set("uModel", carMatrix(box));
		if (fork.isFixed()) {
			fixedBox.draw();
		} else {
			brokenBox.draw();
		}
	}

	const float beamPlace = game.jumps().beamAt();
	if (game.mode() == core::GameMode::Shooting && beamPlace >= 0.0f) {
		const core::Track& loop = game.track();
		sceneShader.set("uModel", carMatrix(loop.frameAt(loop.parameterAt(beamPlace))));
		lowBeam.draw();
	}  // One car per player; only the first seat of each is taken.
	// 每位玩家一台車，各自只坐第一個座位。
	for (int car = 0; car < game.crew(); ++car) {
		for (int i = 0; i < core::SEAT_COUNT; ++i) {
			sceneShader.set("uModel", carMatrix(game.cartFrame(car, core::SEAT_SPACING * i)));
			cars[i].draw();
			// Your own rider is hidden in first person.
			// 第一人稱時藏起自己。
			if (i == 0 && (car != game.seat() || !isHeroHidden)) {
				hero.draw();
			}
		}
	}

	waveTime = time;
	drawCombat(game);

	for (int i = 0; i < game.story().lampCount(); ++i) {
		sceneShader.set("uModel", glm::translate(glm::mat4(1.0f), game.lampPosition(i)));
		if (game.story().isLit(i)) {
			litLamp.draw();
			continue;
		}
		dimLamp.draw();
	}
	if (isLighthouseLit(game)) {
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

void Renderer::drawCreature(int type, glm::mat4 placed, float age) {
	const glm::vec3 up(0.0f, 1.0f, 0.0f);
	const glm::vec3 nose(0.0f, 0.0f, 1.0f);
	float size = CREATURE_SIZE;
	if (type == core::BOSS_TYPE) {
		size *= BOSS_SCALE;
	} else if (type == core::HUGGER_TYPE) {
		// Small, because it sits right in front of the eyes.
		// 貼在眼前，所以做小一點。
		size *= 0.55f;
	} else if (type > core::BOSS_TYPE && type <= core::SHARK_TYPE) {
		// Bigger so they can be spotted from the train.
		// 放大，從列車上才看得到。
		size *= 1.5f;
	}
	placed = glm::scale(placed, glm::vec3(size));
	sceneShader.set("uModel", placed);
	bodies[type].draw();
	if (type == core::CRAB_TYPE) {
		// Claws snap up and down.
		// 螯上下夾動。
		const glm::mat4 lifted =
		    glm::translate(placed, glm::vec3(0.0f, 0.18f * std::abs(std::sin(age * 7.0f)), 0.0f));
		sceneShader.set("uModel", lifted);
		parts[type].draw();
		return;
	}
	if (type == core::SHARK_TYPE) {
		sceneShader.set("uModel", glm::rotate(placed, std::sin(age * 5.0f) * 0.3f, up));
		parts[type].draw();
		return;
	}
	if (type == core::OCTOPUS_TYPE) {
		// Arms swirl.
		// 腕足扭動。
		sceneShader.set("uModel", glm::rotate(placed, std::sin(age * 3.0f) * 0.3f, up));
		parts[type].draw();
		return;
	}

	// Two wings or fins flapping in mirror.
	// 兩片翅膀或鰭鏡像拍動。
	float beat = 10.0f;
	if (type == core::BOSS_TYPE) {
		beat = 4.0f;
	}
	const float flap = std::sin(age * beat) * 0.55f;
	sceneShader.set("uModel", glm::rotate(placed, flap, nose));
	parts[type].draw();
	const glm::mat4 mirrored = glm::scale(placed, glm::vec3(-1.0f, 1.0f, 1.0f));
	sceneShader.set("uModel", glm::rotate(mirrored, flap, nose));
	parts[type].draw();
}

void Renderer::drawCombat(const core::Game& game) {
	if (game.mode() != core::GameMode::Shooting) {
		return;
	}
	const glm::vec3 up(0.0f, 1.0f, 0.0f);
	for (const core::Enemy& enemy : game.combat().enemies()) {
		// Every flier faces what it is attacking.
		// 每隻都面向自己的攻擊目標。
		glm::vec3 goal = game.heroPosition();
		if (enemy.isTowerHunter) {
			goal = game.towerPosition();
		}
		if (enemy.victim >= 0) {
			goal = core::beachSpot(game.towerPosition(), enemy.victim);
		}
		const glm::vec3 to = goal - enemy.position;
		const float turn = std::atan2(to.x, to.z);
		const glm::mat4 placed = glm::translate(glm::mat4(1.0f), enemy.position);
		drawCreature(enemy.type, glm::rotate(placed, turn, up), enemy.age);
	}
	const std::vector<float>& beach = game.combat().people();
	for (size_t i = 0; i < beach.size(); ++i) {
		if (beach[i] <= 0.0f) {
			continue;
		}
		const int index = static_cast<int>(i);
		const glm::vec3 spot = core::beachSpot(game.towerPosition(), index);
		// Heads point inland, feet toward the sea.
		// 頭朝內陸、腳朝海。
		const float turn =
		    std::atan2(spot.x - game.towerPosition().x, spot.z - game.towerPosition().z);
		const glm::mat4 placed = glm::translate(glm::mat4(1.0f), spot);
		glm::mat4 posed = glm::scale(glm::rotate(placed, turn, up), glm::vec3(1.3f));
		if (index >= core::FIRST_SWIMMER) {
			// Swimmers bob up and down.
			// 泳客隨浪起伏。
			const float bob = std::sin(waveTime * 2.0f + index) * 0.15f;
			posed = glm::translate(posed, glm::vec3(0.0f, bob, 0.0f));
		}
		sceneShader.set("uModel", posed);
		people[i].draw();
	}
	for (const Corpse& body : effects.corpses()) {
		const glm::mat4 placed = glm::translate(glm::mat4(1.0f), body.position);
		drawCreature(body.type, glm::rotate(placed, body.spin, glm::vec3(0.8f, 0.2f, 0.56f)), 0.0f);
	}
}

void Renderer::drawEffects(const core::Game& game, const View& view) {
	if (game.mode() != core::GameMode::Shooting) {
		return;
	}
	sceneShader.use();
	sceneShader.set("uClipPlane", glm::vec4(0.0f));
	sceneShader.set("uModel", glm::mat4(1.0f));
	effects.draw();
	if (view.isScoped) {
		return;
	}
	// The weapon is placed in camera space, lower right.
	// 武器放在鏡頭座標的右下方。
	const glm::vec3 forward = glm::normalize(view.target - view.eye);
	const glm::vec3 right = glm::normalize(glm::cross(forward, view.up));
	const glm::vec3 up = glm::cross(right, forward);
	const glm::mat4 camera(glm::vec4(right, 0.0f), glm::vec4(up, 0.0f), glm::vec4(forward, 0.0f),
	                       glm::vec4(view.eye, 1.0f));
	drawHeldWeapon(game, camera);
}

void Renderer::drawHeldWeapon(const core::Game& game, const glm::mat4& camera) {
	const core::Combat& fight = game.combat();
	const int held = fight.weaponIndex();
	const float kick = effects.kick();
	ReloadPose pose{0.0f, 0.0f, 0.0f, 0.0f, false};
	if (fight.reloadLeft() > 0.0f) {
		pose = reloadPose(1.0f - fight.reloadLeft() / fight.weapons()[held].reloadSeconds);
	}
	const glm::vec3 spot(0.46f - 0.20f * pose.lowered,
	                     -0.40f + 0.20f * pose.lowered + 0.05f * pose.slap, 1.15f - 0.14f * kick);
	glm::mat4 placed = glm::translate(camera, spot);
	// The shovel swings down, guns jump up.
	// 鐵鏟向下揮，槍往上跳。
	float tilt = -0.22f * kick - 0.42f * pose.lowered;
	if (held == 3) {
		tilt = 1.5f * std::sin(kick * 3.14159265f) * kick;
	}
	placed = glm::rotate(placed, tilt, glm::vec3(1.0f, 0.0f, 0.0f));
	placed = glm::rotate(placed, -0.1f, glm::vec3(0.0f, 1.0f, 0.0f));
	placed = glm::rotate(placed, 0.75f * pose.lowered, glm::vec3(0.0f, 0.0f, 1.0f));
	placed = glm::scale(placed, glm::vec3(0.42f));

	sceneShader.set("uModel", placed);
	weapons[held].body.draw();
	const glm::vec3 pulled(0.0f, pose.magazine, 0.0f);
	sceneShader.set("uModel", glm::translate(placed, pulled));
	weapons[held].magazine.draw();
	if (pose.isHandShown) {
		supportHand.draw();
	}
	sceneShader.set("uModel", glm::translate(placed, glm::vec3(0.0f, 0.0f, pose.slide)));
	weapons[held].slide.draw();
}

void Renderer::addEvents(const std::vector<core::CombatEvent>& events, const View& view) {
	const glm::vec3 forward = glm::normalize(view.target - view.eye);
	const glm::vec3 right = glm::normalize(glm::cross(forward, view.up));
	const glm::vec3 muzzle =
	    view.eye + forward * 2.0f + right * 0.55f - glm::cross(right, forward) * 0.4f;
	effects.add(events, muzzle);
}

void Renderer::updateEffects(float seconds, bool isShooting) {
	if (!isShooting) {
		effects.clear();
		return;
	}
	effects.update(seconds);
}

void Renderer::drawWater(const glm::mat4& viewProjection, const glm::vec3& eye, float time) {
	waterShader.use();
	waterShader.set("uViewProjection", viewProjection);
	waterShader.set("uSunDirection", SUN_DIRECTION);
	waterShader.set("uCameraPos", eye);
	waterShader.set("uTime", time);
	waterShader.set("uStyle", style);
	const std::vector<glm::vec4> stains = effects.stains();
	const int stainCount = static_cast<int>(stains.size());
	waterShader.set("uStainCount", stainCount);
	for (int i = 0; i < stainCount; ++i) {
		const std::string name = "uStains[" + std::to_string(i) + "]";
		waterShader.set(name.c_str(), stains[i]);
	}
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
	lightViewProjection = glm::ortho(-135.0f, 135.0f, -135.0f, 135.0f, 10.0f, 440.0f) *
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
	if (shownRails != game.railsRevision()) {
		rebuildTrack(game);
	}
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
	drawEffects(game, view);
	if (isLighthouseLit(game)) {
		drawBeams(viewProjection, time);
	}
	drawPost(width, height, quality.blurPasses);
	timer.end();
}

}  // namespace render
