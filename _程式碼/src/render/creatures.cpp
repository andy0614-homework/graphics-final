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

// Colours and proportions that tell the birds apart.
// 區分各種鳥的顏色與比例。
struct BirdLook {
	glm::vec4 body;
	glm::vec4 head;
	glm::vec4 wing;
	glm::vec4 beak;
	float span;
	float chord;
};

// A shared bird shape: body, head, eyes, beak, feet and one wing.
// 共用鳥形：身體、頭、眼、嘴、腳與一片翅膀。
void addBird(Mesh& body, Mesh& wing, const BirdLook& look, float eye) {
	body.addBall({0.0f, -0.05f, -0.2f}, {0.45f, 0.42f, 0.75f}, look.body);
	body.addBall({0.0f, 0.55f, 0.42f}, {0.45f, 0.42f, 0.4f}, look.head);
	addEyes(body, {0.0f, 0.66f, 0.72f}, 0.22f, eye);
	for (float side : {-0.2f, 0.2f}) {
		body.addBeam({side, -0.4f, -0.15f}, {side, -0.85f, -0.2f}, 0.08f, look.beak);
		body.addBlock({side, -0.88f, -0.1f}, {0.22f, 0.05f, 0.3f}, look.beak);
	}
	const glm::vec3 root(0.35f, 0.05f, 0.25f);
	const glm::vec3 back(0.35f, 0.05f, 0.25f - look.chord);
	const glm::vec3 tip(0.35f + look.span, 0.05f, -look.chord * 0.8f);
	const glm::vec3 elbow(0.35f + look.span * 0.55f, 0.08f, 0.2f);
	// Two windings so the wing shows from both sides.
	// 正反兩面都畫，翅膀上下都看得到。
	wing.addTriangle(root, elbow, back, look.wing);
	wing.addTriangle(back, elbow, root, look.wing);
	wing.addTriangle(back, elbow, tip, look.wing);
	wing.addTriangle(tip, elbow, back, look.wing);
}

void buildSwift(Mesh& body, Mesh& wing) {
	const glm::vec4 navy(0.13f, 0.20f, 0.45f, 0.1f);
	const glm::vec4 cream(0.93f, 0.88f, 0.74f, 0.1f);
	addBird(body, wing, {navy, navy, navy, METAL, 2.1f, 0.55f}, 0.17f);
	body.addBall({0.0f, 0.38f, 0.62f}, {0.24f, 0.17f, 0.18f}, cream);
	body.addBeam({0.0f, 0.55f, 0.75f}, {0.0f, 0.5f, 1.05f}, 0.1f, METAL);
	// Forked tail.
	// 剪刀尾。
	for (float side : {-1.0f, 1.0f}) {
		body.addBeam({0.1f * side, 0.0f, -0.8f}, {0.55f * side, 0.05f, -1.75f}, 0.14f, navy);
	}
}

void buildOwl(Mesh& body, Mesh& wing) {
	const glm::vec4 brown(0.55f, 0.36f, 0.20f, 0.08f);
	const glm::vec4 face(0.93f, 0.82f, 0.62f, 0.12f);
	body.addBall({0.0f, -0.15f, -0.1f}, {0.75f, 0.85f, 0.7f}, brown);
	body.addBall({0.0f, 0.75f, 0.2f}, {0.78f, 0.62f, 0.6f}, brown);
	body.addBall({0.0f, 0.75f, 0.62f}, {0.62f, 0.48f, 0.22f}, face);
	addEyes(body, {0.0f, 0.82f, 0.82f}, 0.3f, 0.27f);
	body.addBeam({0.0f, 0.62f, 0.95f}, {0.0f, 0.4f, 1.05f}, 0.13f, BEAK);
	for (float side : {-1.0f, 1.0f}) {
		body.addBeam({0.45f * side, 1.2f, 0.25f}, {0.68f * side, 1.65f, 0.2f}, 0.15f, brown);
		body.addBlock({0.28f * side, -1.0f, 0.1f}, {0.26f, 0.1f, 0.34f}, BEAK);
	}
	const glm::vec3 root(0.6f, 0.2f, 0.2f);
	const glm::vec3 back(0.6f, 0.0f, -0.6f);
	const glm::vec3 tip(2.0f, 0.1f, -0.4f);
	wing.addTriangle(root, tip, back, brown);
	wing.addTriangle(back, tip, root, brown);
}

void buildEagle(Mesh& body, Mesh& wing) {
	const glm::vec4 dark(0.30f, 0.18f, 0.12f, 0.08f);
	const glm::vec4 snow(0.95f, 0.93f, 0.88f, 0.12f);
	addBird(body, wing, {dark, snow, dark, BEAK, 2.4f, 1.0f}, 0.15f);
	// Hooked beak, frowning brows and a white tail.
	// 鉤嘴、皺眉與白尾。
	body.addBeam({0.0f, 0.55f, 0.75f}, {0.0f, 0.5f, 1.2f}, 0.26f, BEAK);
	body.addBeam({0.0f, 0.5f, 1.2f}, {0.0f, 0.22f, 1.22f}, 0.16f, BEAK);
	for (float side : {-1.0f, 1.0f}) {
		body.addBeam({0.08f * side, 0.8f, 0.86f}, {0.4f * side, 0.95f, 0.72f}, 0.1f, dark);
	}
	body.addBlock({0.0f, 0.0f, -1.05f}, {0.7f, 0.1f, 0.6f}, snow);
}

void buildCrow(Mesh& body, Mesh& wing) {
	const glm::vec4 black(0.07f, 0.07f, 0.11f, 0.05f);
	const glm::vec4 bill(0.22f, 0.22f, 0.28f, 0.0f);
	addBird(body, wing, {black, black, black, bill, 1.7f, 0.85f}, 0.2f);
	body.addBeam({0.0f, 0.55f, 0.75f}, {0.0f, 0.42f, 1.45f}, 0.2f, bill);
	body.addBlock({0.0f, 0.0f, -1.1f}, {0.45f, 0.09f, 0.7f}, black);
}

// Sideways crab; the claws are the moving part.
// 橫行螃蟹；螯是會動的部件。
void buildCrab(Mesh& body, Mesh& claws) {
	const glm::vec4 shell(0.90f, 0.25f, 0.14f, 0.2f);
	const glm::vec4 limb(0.72f, 0.16f, 0.10f, 0.15f);
	body.addBall({0.0f, 0.1f, 0.0f}, {1.1f, 0.5f, 0.75f}, shell);
	for (float side : {-1.0f, 1.0f}) {
		body.addBeam({0.3f * side, 0.45f, 0.5f}, {0.4f * side, 1.0f, 0.65f}, 0.1f, limb);
		addEyes(body, {0.4f * side, 1.05f, 0.68f}, 0.0f, 0.17f);
		for (int i = 0; i < 3; ++i) {
			const float z = 0.3f - 0.35f * i;
			body.addBeam({0.9f * side, 0.1f, z}, {1.6f * side, 0.35f, z - 0.1f}, 0.16f, limb);
			body.addBeam({1.6f * side, 0.35f, z - 0.1f}, {2.0f * side, -0.5f, z - 0.2f}, 0.11f,
			             limb);
		}
		claws.addBeam({0.8f * side, 0.1f, 0.4f}, {1.45f * side, 0.55f, 0.95f}, 0.24f, limb);
		claws.addBall({1.55f * side, 0.75f, 1.1f}, {0.36f, 0.42f, 0.36f}, shell);
		claws.addBeam({1.45f * side, 1.0f, 1.2f}, {1.3f * side, 1.4f, 1.45f}, 0.16f, shell);
		claws.addBeam({1.75f * side, 1.0f, 1.2f}, {1.85f * side, 1.35f, 1.45f}, 0.14f, shell);
	}
}

void buildOctopus(Mesh& body, Mesh& arms) {
	const glm::vec4 skin(0.62f, 0.24f, 0.62f, 0.25f);
	body.addBall({0.0f, 0.85f, -0.1f}, {0.85f, 1.0f, 0.85f}, skin);
	addEyes(body, {0.0f, 0.75f, 0.7f}, 0.34f, 0.28f);
	body.addBall({0.0f, 0.35f, 0.75f}, {0.18f, 0.14f, 0.14f}, {0.9f, 0.5f, 0.5f, 0.2f});
	for (int i = 0; i < 8; ++i) {
		const float angle = 0.7854f * i + 0.39f;
		const glm::vec3 out(std::cos(angle), 0.0f, std::sin(angle));
		const glm::vec3 knee = out * 1.2f + glm::vec3(0.0f, -0.2f, 0.0f);
		arms.addBeam(out * 0.5f + glm::vec3(0.0f, 0.2f, 0.0f), knee, 0.3f, skin);
		arms.addBeam(knee, out * 2.0f + glm::vec3(0.0f, 0.1f, 0.0f), 0.17f, skin);
	}
}

// Only the back and the tall fin break the surface; the tail sweeps.
// 只有背部與高背鰭露出水面；尾巴左右擺。
void buildShark(Mesh& body, Mesh& tail) {
	const glm::vec4 back(0.36f, 0.45f, 0.56f, 0.15f);
	const glm::vec4 tooth(0.96f, 0.95f, 0.9f, 0.3f);
	body.addBall({0.0f, -0.05f, 0.1f}, {0.6f, 0.5f, 1.7f}, back);
	addEyes(body, {0.0f, 0.3f, 1.35f}, 0.3f, 0.16f);
	for (float x = -0.24f; x <= 0.24f; x += 0.16f) {
		body.addBlock({x, -0.05f, 1.75f}, {0.08f, 0.16f, 0.08f}, tooth);
	}
	const glm::vec3 front(0.0f, 0.35f, 0.45f);
	const glm::vec3 peak(0.0f, 1.55f, -0.45f);
	const glm::vec3 rear(0.0f, 0.35f, -0.65f);
	body.addTriangle(front, peak, rear, back);
	body.addTriangle(rear, peak, front, back);
	const glm::vec3 root(0.0f, 0.1f, -1.4f);
	const glm::vec3 top(0.0f, 0.95f, -2.5f);
	const glm::vec3 low(0.0f, 0.0f, -2.2f);
	tail.addTriangle(root, top, low, back);
	tail.addTriangle(low, top, root, back);
}

// A loud green parrot with huge eyes, made to fill your view.
// 綠色大眼鸚鵡，專門塞滿你的視線。
void buildParrot(Mesh& body, Mesh& wing) {
	const glm::vec4 green(0.16f, 0.72f, 0.3f, 0.2f);
	const glm::vec4 red(0.93f, 0.2f, 0.18f, 0.2f);
	const glm::vec4 blue(0.15f, 0.4f, 0.9f, 0.2f);
	addBird(body, wing, {green, red, blue, BEAK, 1.3f, 0.8f}, 0.3f);
	body.addBeam({0.0f, 0.55f, 0.75f}, {0.0f, 0.25f, 1.05f}, 0.28f, BEAK);
	body.addBeam({0.0f, 0.9f, 0.35f}, {0.0f, 1.45f, 0.0f}, 0.14f, red);
}

// Bald red head, dark body and very wide wings.
// 禿紅頭、深色身體與很寬的翅膀。
void buildVulture(Mesh& body, Mesh& wing) {
	const glm::vec4 brown(0.22f, 0.14f, 0.12f, 0.08f);
	const glm::vec4 skin(0.85f, 0.3f, 0.3f, 0.1f);
	const glm::vec4 collar(0.93f, 0.9f, 0.82f, 0.1f);
	addBird(body, wing, {brown, skin, brown, BEAK, 2.6f, 1.0f}, 0.15f);
	body.addBall({0.0f, 0.25f, 0.3f}, {0.42f, 0.18f, 0.36f}, collar);
	body.addBeam({0.0f, 0.55f, 0.75f}, {0.0f, 0.2f, 1.2f}, 0.18f, BEAK);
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
	} else if (type == 1) {
		buildSwift(body, part);
	} else if (type == 2) {
		buildOwl(body, part);
	} else if (type == 3) {
		buildEagle(body, part);
	} else if (type == 4) {
		buildCrow(body, part);
	} else if (type == 5) {
		buildKing(body, part);
	} else if (type == 6) {
		buildCrab(body, part);
	} else if (type == 7) {
		buildOctopus(body, part);
	} else if (type == 8) {
		buildShark(body, part);
	} else if (type == 9) {
		buildParrot(body, part);
	} else {
		buildVulture(body, part);
	}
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

void buildPerson(Mesh& mesh, int index) {
	const glm::vec4 towels[3] = {
	    {0.95f, 0.30f, 0.35f, 0.15f}, {0.20f, 0.55f, 0.90f, 0.15f}, {0.98f, 0.80f, 0.20f, 0.15f}};
	const glm::vec4& towel = towels[index % 3];
	const glm::vec4& swim = towels[(index + 1) % 3];
	// A thick towel also hides the uneven sand below.
	// 厚浴巾順便遮住不平的沙地。
	mesh.addBlock({0.0f, -0.35f, 0.0f}, {1.5f, 0.7f, 2.8f}, towel);
	mesh.addBeam({-0.18f, 0.18f, 0.2f}, {-0.3f, 0.18f, 1.25f}, 0.22f, SKIN);
	mesh.addBeam({0.18f, 0.18f, 0.2f}, {0.3f, 0.18f, 1.25f}, 0.22f, SKIN);
	mesh.addBlock({0.0f, 0.22f, 0.0f}, {0.62f, 0.34f, 0.5f}, swim);
	mesh.addBlock({0.0f, 0.25f, -0.5f}, {0.58f, 0.34f, 0.55f}, SKIN);
	mesh.addBall({0.0f, 0.42f, -1.05f}, glm::vec3(0.34f), SKIN);
	// Waving arms so they are easy to spot.
	// 舉手揮舞，方便看見。
	mesh.addBeam({-0.3f, 0.3f, -0.6f}, {-0.75f, 1.25f, -0.8f}, 0.17f, SKIN);
	mesh.addBeam({0.3f, 0.3f, -0.6f}, {0.75f, 1.25f, -0.8f}, 0.17f, SKIN);
}

void buildSwimmer(Mesh& mesh, int index) {
	const glm::vec4 caps[3] = {
	    {0.95f, 0.30f, 0.35f, 0.4f}, {0.98f, 0.80f, 0.20f, 0.4f}, {0.95f, 0.95f, 0.95f, 0.4f}};
	const glm::vec4 ring(0.95f, 0.45f, 0.1f, 0.3f);
	mesh.addBall({0.0f, 0.75f, 0.0f}, glm::vec3(0.4f), SKIN);
	mesh.addBall({0.0f, 1.02f, -0.02f}, {0.43f, 0.22f, 0.43f}, caps[index % 3]);
	for (float side : {-0.15f, 0.15f}) {
		mesh.addBlock({side, 0.8f, 0.37f}, {0.09f, 0.12f, 0.06f}, PUPIL);
	}
	// Swim ring and two waving arms.
	// 泳圈與揮動的雙手。
	for (int i = 0; i < 8; ++i) {
		const float from = 0.7854f * i;
		const float to = from + 0.7854f;
		mesh.addBeam({std::cos(from) * 0.75f, 0.2f, std::sin(from) * 0.75f},
		             {std::cos(to) * 0.75f, 0.2f, std::sin(to) * 0.75f}, 0.32f, ring);
	}
	mesh.addBeam({-0.45f, 0.35f, 0.0f}, {-1.0f, 1.35f, 0.1f}, 0.17f, SKIN);
	mesh.addBeam({0.45f, 0.35f, 0.0f}, {1.0f, 1.35f, 0.1f}, 0.17f, SKIN);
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
