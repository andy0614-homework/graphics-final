// c++17 + glm 1.0.3
// Procedural creatures and weapons.
// 程式生成的生物與武器。
#include "render/creatures.h"

namespace render {
namespace {

const glm::vec4 EYE(0.97f, 0.97f, 0.93f, 0.25f);
const glm::vec4 PUPIL(0.05f, 0.04f, 0.06f, 0.0f);
const glm::vec4 FEATHER(0.80f, 0.79f, 0.74f, 0.12f);
const glm::vec4 GREY(0.42f, 0.45f, 0.50f, 0.05f);
const glm::vec4 BEAK(0.93f, 0.66f, 0.12f, 0.2f);
const glm::vec4 SKIN(0.90f, 0.82f, 0.68f, 0.05f);
const glm::vec4 COAT(0.95f, 0.74f, 0.12f, 0.08f);
const glm::vec4 METAL(0.20f, 0.23f, 0.30f, 0.0f);
const glm::vec4 STEEL(0.52f, 0.55f, 0.62f, 0.05f);
const glm::vec4 WOOD(0.45f, 0.25f, 0.14f, 0.0f);

// Two bulging eyes that look slightly apart: the deadpan stare.
// 兩顆外凸、視線微微分開的大眼，呆呆的表情。
void addEyes(Mesh& mesh, const glm::vec3& face, float spread, float size) {
	for (float side : {-1.0f, 1.0f}) {
		const glm::vec3 eye = face + glm::vec3(spread * side, 0.0f, 0.0f);
		mesh.addBall(eye, glm::vec3(size), EYE);
		mesh.addBall(eye + glm::vec3(size * 0.25f * side, -size * 0.1f, size * 0.92f),
		             glm::vec3(size * 0.28f), PUPIL);
	}
}

void buildGull(Mesh& body, Mesh& wing) {
	body.addBall({0.0f, -0.1f, -0.25f}, {0.48f, 0.45f, 0.82f}, FEATHER);
	// A short neck, an oversized head and a beak that droops below the eyes.
	// 短脖子、超大頭，嘴往下垂不擋眼睛。
	body.addBeam({0.0f, 0.1f, 0.3f}, {0.0f, 0.55f, 0.45f}, 0.34f, FEATHER);
	body.addBall({0.0f, 0.82f, 0.5f}, {0.56f, 0.5f, 0.46f}, FEATHER);
	addEyes(body, {0.0f, 0.98f, 0.86f}, 0.28f, 0.29f);
	body.addBeam({0.0f, 0.66f, 0.9f}, {0.0f, 0.3f, 1.35f}, 0.24f, BEAK);
	body.addBlock({0.0f, 0.3f, 1.35f}, {0.18f, 0.14f, 0.18f}, {0.85f, 0.15f, 0.12f, 0.2f});
	body.addBlock({0.0f, 0.0f, -1.15f}, {0.5f, 0.08f, 0.55f}, GREY);
	for (float side : {-0.2f, 0.2f}) {
		body.addBeam({side, -0.4f, -0.2f}, {side, -1.05f, -0.35f}, 0.08f, BEAK);
		body.addBlock({side, -1.08f, -0.25f}, {0.24f, 0.05f, 0.3f}, BEAK);
	}
	wing.addTriangle({0.35f, 0.0f, 0.25f}, {1.35f, 0.05f, 0.05f}, {0.35f, 0.0f, -0.55f}, FEATHER);
	wing.addTriangle({0.35f, 0.0f, -0.55f}, {1.35f, 0.05f, 0.05f}, {0.35f, 0.0f, 0.25f}, FEATHER);
	wing.addTriangle({1.35f, 0.05f, 0.05f}, {2.1f, 0.0f, -0.55f}, {0.6f, 0.02f, -0.45f}, GREY);
	wing.addTriangle({0.6f, 0.02f, -0.45f}, {2.1f, 0.0f, -0.55f}, {1.35f, 0.05f, 0.05f}, GREY);
}

void buildFish(Mesh& body, Mesh& fin) {
	const glm::vec4 scale(0.24f, 0.55f, 0.55f, 0.1f);
	const glm::vec4 lip(0.80f, 0.30f, 0.30f, 0.1f);
	body.addBall({0.0f, 0.0f, 0.0f}, {0.32f, 0.45f, 0.8f}, scale);
	addEyes(body, {0.0f, 0.22f, 0.55f}, 0.27f, 0.2f);
	body.addBall({0.0f, -0.16f, 0.76f}, {0.22f, 0.1f, 0.14f}, lip);
	body.addTriangle({0.0f, 0.0f, -0.7f}, {0.0f, 0.55f, -1.3f}, {0.0f, -0.55f, -1.3f}, scale);
	body.addTriangle({0.0f, 0.0f, -0.7f}, {0.0f, -0.55f, -1.3f}, {0.0f, 0.55f, -1.3f}, scale);
	fin.addTriangle({0.28f, 0.0f, 0.25f}, {1.15f, 0.1f, -0.35f}, {0.28f, 0.0f, -0.35f}, STEEL);
	fin.addTriangle({0.28f, 0.0f, -0.35f}, {1.15f, 0.1f, -0.35f}, {0.28f, 0.0f, 0.25f}, STEEL);
}

void buildJelly(Mesh& body, Mesh& tentacles) {
	const glm::vec4 dome(0.72f, 0.38f, 0.62f, 0.3f);
	body.addBall({0.0f, 0.35f, 0.0f}, {1.25f, 1.0f, 1.25f}, dome);
	body.addFrustum({0.0f, -0.45f, 0.0f}, 0.8f, 1.05f, 0.35f, 9, dome);
	addEyes(body, {0.0f, 0.55f, 1.05f}, 0.42f, 0.34f);
	body.addBlock({0.0f, 0.0f, 1.2f}, {0.5f, 0.07f, 0.07f}, PUPIL);
	for (int i = 0; i < 4; ++i) {
		const float x = -0.6f + 0.4f * i;
		const float z = 0.35f - 0.7f * (i % 2);
		tentacles.addBeam({x, -0.4f, z}, {x * 1.3f, -1.3f, z}, 0.14f, dome);
		tentacles.addBeam({x * 1.3f, -1.3f, z}, {x, -2.0f, z * 0.5f}, 0.1f, dome);
	}
}

void buildSaucer(Mesh& body, Mesh& lights) {
	const glm::vec4 alien(0.34f, 0.72f, 0.32f, 0.15f);
	body.addFrustum({0.0f, -0.45f, 0.0f}, 0.9f, 2.2f, 0.45f, 10, METAL);
	body.addFrustum({0.0f, 0.0f, 0.0f}, 2.2f, 1.0f, 0.4f, 10, STEEL);
	body.addBall({0.0f, 0.85f, 0.0f}, {0.65f, 0.7f, 0.65f}, alien);
	addEyes(body, {0.0f, 1.05f, 0.55f}, 0.28f, 0.27f);
	body.addBeam({0.0f, 1.45f, 0.0f}, {0.25f, 2.05f, 0.0f}, 0.07f, alien);
	body.addBall({0.25f, 2.1f, 0.0f}, glm::vec3(0.15f), {1.0f, 0.3f, 0.3f, 1.0f});
	for (int i = 0; i < 6; ++i) {
		const float angle = 1.0472f * i;
		const glm::vec3 spot(std::cos(angle) * 1.85f, -0.05f, std::sin(angle) * 1.85f);
		lights.addBall(spot, glm::vec3(0.18f), {1.0f, 0.85f, 0.3f, 1.0f});
	}
}

// A blowfish covered in spikes.
// 全身是刺的河豚。
void buildPuffer(Mesh& body, Mesh& fin) {
	const glm::vec4 hide(0.95f, 0.78f, 0.30f, 0.12f);
	const glm::vec4 spike(0.55f, 0.30f, 0.12f, 0.1f);
	body.addBall({0.0f, 0.0f, 0.0f}, glm::vec3(0.85f), hide);
	addEyes(body, {0.0f, 0.3f, 0.72f}, 0.34f, 0.25f);
	body.addBall({0.0f, -0.18f, 0.86f}, {0.2f, 0.14f, 0.1f}, {0.80f, 0.30f, 0.30f, 0.1f});
	for (int ring = -1; ring <= 1; ++ring) {
		for (int i = 0; i < 8; ++i) {
			const float angle = 0.7854f * i + 0.4f * ring;
			const glm::vec3 out =
			    glm::normalize(glm::vec3(std::cos(angle), ring * 0.8f, std::sin(angle)));
			// The face stays clear of spikes.
			// 臉部不長刺。
			if (out.z < 0.6f) {
				body.addBeam(out * 0.8f, out * 1.25f, 0.09f, spike);
			}
		}
	}
	fin.addTriangle({0.8f, 0.0f, 0.1f}, {1.3f, 0.2f, -0.3f}, {0.8f, 0.0f, -0.3f}, spike);
	fin.addTriangle({0.8f, 0.0f, -0.3f}, {1.3f, 0.2f, -0.3f}, {0.8f, 0.0f, 0.1f}, spike);
}

// The Gull King: a gull wearing a crown.
// 海鷗王：戴皇冠的海鷗。
void buildKing(Mesh& body, Mesh& wing) {
	buildGull(body, wing);
	const glm::vec4 gold(1.0f, 0.78f, 0.15f, 0.55f);
	body.addFrustum({0.0f, 1.24f, 0.45f}, 0.34f, 0.38f, 0.18f, 8, gold);
	for (int i = 0; i < 5; ++i) {
		const float angle = 1.2566f * i;
		const glm::vec3 base(std::cos(angle) * 0.3f, 1.4f, 0.45f + std::sin(angle) * 0.3f);
		body.addBeam(base, base + glm::vec3(0.0f, 0.3f, 0.0f), 0.1f, gold);
		body.addBall(base + glm::vec3(0.0f, 0.34f, 0.0f), glm::vec3(0.07f),
		             {0.9f, 0.15f, 0.2f, 0.8f});
	}
}

// Chunky hand holding the grip, with a raincoat sleeve.
// 握住握把的厚手掌與雨衣袖子。
void addHand(Mesh& mesh, const glm::vec3& grip) {
	mesh.addBall(grip + glm::vec3(0.06f, -0.04f, -0.02f), {0.17f, 0.2f, 0.2f}, SKIN);
	for (int i = 0; i < 3; ++i) {
		const float y = 0.07f - 0.1f * i;
		mesh.addBeam(grip + glm::vec3(0.12f, y, 0.02f), grip + glm::vec3(-0.12f, y, 0.1f), 0.08f,
		             SKIN);
	}
	mesh.addBeam(grip + glm::vec3(0.1f, -0.12f, -0.1f), grip + glm::vec3(0.45f, -0.55f, -0.7f),
	             0.28f, COAT);
}

void buildPistol(WeaponMesh& weapon) {
	weapon.slide.addBlock({0.0f, 0.2f, 0.38f}, {0.2f, 0.22f, 0.95f}, METAL);
	weapon.slide.addBlock({0.0f, 0.33f, 0.8f}, {0.05f, 0.07f, 0.07f}, STEEL);
	weapon.body.addBlock({0.0f, 0.08f, 0.3f}, {0.16f, 0.06f, 0.7f}, STEEL);
	weapon.body.addBeam({0.0f, -0.25f, -0.08f}, {0.0f, 0.12f, 0.05f}, 0.18f, WOOD);
	weapon.magazine.addBeam({0.0f, -0.36f, -0.11f}, {0.0f, -0.02f, 0.01f}, 0.13f, STEEL);
	addHand(weapon.body, {0.0f, -0.08f, -0.02f});
}

void buildSniper(WeaponMesh& weapon) {
	weapon.body.addBeam({0.0f, 0.1f, -0.55f}, {0.0f, 0.15f, 0.55f}, 0.24f, WOOD);
	weapon.body.addBeam({0.0f, 0.2f, 0.4f}, {0.0f, 0.2f, 1.95f}, 0.11f, METAL);
	weapon.body.addBeam({0.0f, 0.45f, -0.05f}, {0.0f, 0.45f, 0.75f}, 0.17f, METAL);
	weapon.body.addBlock({0.0f, 0.45f, 0.82f}, {0.24f, 0.24f, 0.12f}, STEEL);
	weapon.body.addBlock({0.0f, 0.3f, 0.3f}, {0.07f, 0.16f, 0.1f}, STEEL);
	weapon.magazine.addBlock({0.0f, -0.08f, 0.33f}, {0.16f, 0.26f, 0.3f}, STEEL);
	weapon.slide.addBeam({0.08f, 0.2f, 0.02f}, {0.34f, 0.16f, 0.0f}, 0.07f, STEEL);
	weapon.slide.addBall({0.36f, 0.16f, 0.0f}, glm::vec3(0.07f), METAL);
	addHand(weapon.body, {0.0f, -0.08f, -0.05f});
}

void buildRifle(WeaponMesh& weapon) {
	weapon.body.addBlock({0.0f, 0.17f, 0.3f}, {0.22f, 0.28f, 1.0f}, METAL);
	weapon.body.addBeam({0.0f, 0.2f, 0.75f}, {0.0f, 0.2f, 1.45f}, 0.1f, STEEL);
	weapon.magazine.addBeam({0.0f, 0.05f, 0.45f}, {0.0f, -0.4f, 0.65f}, 0.15f, STEEL);
	weapon.body.addBeam({0.0f, 0.12f, -0.2f}, {0.0f, -0.02f, -0.65f}, 0.18f, WOOD);
	weapon.slide.addBlock({0.0f, 0.36f, 0.2f}, {0.08f, 0.1f, 0.5f}, STEEL);
	addHand(weapon.body, {0.0f, -0.08f, 0.0f});
}

void buildShovel(WeaponMesh& weapon) {
	weapon.body.addBeam({0.0f, -0.35f, -0.2f}, {0.0f, 0.85f, 0.65f}, 0.1f, WOOD);
	weapon.body.addBeam({-0.14f, -0.35f, -0.2f}, {0.14f, -0.35f, -0.2f}, 0.09f, WOOD);
	weapon.body.addBox({0.0f, 1.08f, 0.82f},
	                   glm::mat3({0.22f, 0.0f, 0.0f}, {0.0f, 0.26f, 0.19f}, {0.0f, -0.02f, 0.03f}),
	                   STEEL);
	addHand(weapon.body, {0.0f, -0.05f, 0.02f});
}

}  // namespace

void buildCreature(int type, Mesh& body, Mesh& part) {
	if (type == 0) {
		buildGull(body, part);
		return;
	}
	if (type == 1) {
		buildFish(body, part);
		return;
	}
	if (type == 2) {
		buildJelly(body, part);
		return;
	}
	if (type == 3) {
		buildSaucer(body, part);
		return;
	}
	if (type == 4) {
		buildPuffer(body, part);
		return;
	}
	buildKing(body, part);
}

void buildWeapon(int index, WeaponMesh& weapon) {
	if (index == 0) {
		buildPistol(weapon);
		return;
	}
	if (index == 1) {
		buildSniper(weapon);
		return;
	}
	if (index == 2) {
		buildRifle(weapon);
		return;
	}
	buildShovel(weapon);
}

void buildSupportHand(Mesh& mesh) {
	mesh.addBall({-0.1f, -0.42f, -0.08f}, {0.19f, 0.17f, 0.21f}, SKIN);
	for (int i = 0; i < 3; ++i) {
		const float z = 0.06f - 0.1f * i;
		mesh.addBeam({-0.12f, -0.36f, z}, {0.12f, -0.34f, z}, 0.08f, SKIN);
	}
	mesh.addBeam({-0.18f, -0.5f, -0.12f}, {-0.75f, -1.0f, -0.6f}, 0.27f, COAT);
}

}  // namespace render
