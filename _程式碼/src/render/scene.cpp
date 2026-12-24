// c++17 + glm 1.0.3
// Procedural low-poly scene content.
// 程式生成的低多邊形場景。
#include "render/scene.h"

#include "core/combat.h"

#include <cmath>
#include <glm/gtc/constants.hpp>

namespace render {
namespace {

constexpr float SEA_FLOOR = -9.0f;

const glm::vec4 SAND(0.96f, 0.74f, 0.50f, 0.0f);
const glm::vec4 GRASS(0.30f, 0.62f, 0.45f, 0.0f);
const glm::vec4 ROCK(0.45f, 0.38f, 0.52f, 0.0f);
const glm::vec4 WOOD(0.50f, 0.28f, 0.26f, 0.0f);
const glm::vec4 LEAF(0.16f, 0.46f, 0.42f, 0.0f);
const glm::vec4 WHITE(0.95f, 0.90f, 0.86f, 0.0f);
const glm::vec4 RED(0.90f, 0.24f, 0.26f, 0.0f);
const glm::vec4 DARK(0.18f, 0.14f, 0.26f, 0.0f);
const glm::vec4 LAMP(1.00f, 0.72f, 0.30f, 1.0f);

// Repeatable pseudo-random number in [0, 1).
// 可重現的偽亂數，介於 [0, 1)。
float noise(float seed) {
	const float value = std::sin(seed * 127.1f) * 43758.5453f;
	return value - std::floor(value);
}

// Point on an island ring with a jagged radius.
// 島嶼環上半徑不規則的點。
glm::vec3 ringPoint(const glm::vec3& center, float radius, float height, int index, int sides) {
	const int wrapped = index % sides;
	const float angle = glm::two_pi<float>() * wrapped / sides;
	const float jitter = 0.82f + 0.36f * noise(center.x + center.z + wrapped * 3.7f);
	return glm::vec3(center.x + std::cos(angle) * radius * jitter, height,
	                 center.z + std::sin(angle) * radius * jitter);
}

// Stacked rings: sea floor, shore, beach and grass top.
// 疊環：海床、水線、沙灘與草地頂。
void addIsland(Mesh& mesh, const glm::vec3& center, float radius, float peak) {
	const int sides = 14;
	const float radii[4] = {radius * 1.7f, radius, radius * 0.72f, radius * 0.45f};
	const float heights[4] = {SEA_FLOOR, -0.3f, 1.0f, peak};
	const glm::vec4 colors[3] = {ROCK, SAND, GRASS};

	for (int ring = 0; ring < 3; ++ring) {
		for (int i = 0; i < sides; ++i) {
			const glm::vec3 a = ringPoint(center, radii[ring], heights[ring], i, sides);
			const glm::vec3 b = ringPoint(center, radii[ring], heights[ring], i + 1, sides);
			const glm::vec3 c = ringPoint(center, radii[ring + 1], heights[ring + 1], i + 1, sides);
			const glm::vec3 d = ringPoint(center, radii[ring + 1], heights[ring + 1], i, sides);
			mesh.addQuad(b, a, d, c, colors[ring]);
		}
	}
	const glm::vec3 summit(center.x, peak + radius * 0.06f, center.z);
	for (int i = 0; i < sides; ++i) {
		mesh.addTriangle(ringPoint(center, radii[3], peak, i + 1, sides),
		                 ringPoint(center, radii[3], peak, i, sides), summit, GRASS);
	}
}

// Trunk with three stacked cones.
// 樹幹加三層圓錐。
void addTree(Mesh& mesh, const glm::vec3& base, float size) {
	mesh.addFrustum(base, 0.28f * size, 0.2f * size, 1.2f * size, 6, WOOD);
	for (int i = 0; i < 3; ++i) {
		const glm::vec3 tier = base + glm::vec3(0.0f, (0.9f + 0.85f * i) * size, 0.0f);
		mesh.addFrustum(tier, (1.5f - 0.35f * i) * size, 0.0f, 1.6f * size, 7, LEAF);
	}
}

// Striped tower with a gallery, lantern and roof.
// 條紋塔身、迴廊、燈室與屋頂。
void addLighthouse(Mesh& mesh, const glm::vec3& base) {
	const float stripe = 3.6f;
	for (int i = 0; i < 6; ++i) {
		glm::vec4 color = WHITE;
		if (i % 2 == 1) {
			color = RED;
		}
		const glm::vec3 level = base + glm::vec3(0.0f, stripe * i, 0.0f);
		mesh.addFrustum(level, 3.6f - 0.3f * i, 3.3f - 0.3f * i, stripe, 12, color);
	}
	const glm::vec3 top = base + glm::vec3(0.0f, stripe * 6.0f, 0.0f);
	mesh.addFrustum(top, 2.7f, 2.7f, 0.5f, 12, DARK);
	// The lantern is dim until the story lights it.
	// 燈室在劇情點亮前只有微光。
	mesh.addFrustum(top + glm::vec3(0.0f, 0.5f, 0.0f), 1.5f, 1.5f, 2.2f, 8,
	                glm::vec4(1.0f, 0.82f, 0.45f, 0.55f));
	mesh.addFrustum(top + glm::vec3(0.0f, 2.7f, 0.0f), 2.2f, 0.0f, 2.0f, 12, RED);
}

// Street lamp that the player will light later.
// 之後由玩家點亮的路燈。
void addLamp(Mesh& mesh, const glm::vec3& base) {
	mesh.addBeam(base, base + glm::vec3(0.0f, 3.4f, 0.0f), 0.25f, DARK);
	mesh.addBlock(base + glm::vec3(0.0f, 3.75f, 0.0f), glm::vec3(0.75f), LAMP);
	mesh.addFrustum(base + glm::vec3(0.0f, 4.1f, 0.0f), 0.75f, 0.0f, 0.55f, 4, DARK);
}

// Small house with glowing windows.
// 窗戶發光的小屋。
void addHouse(Mesh& mesh, const glm::vec3& base) {
	mesh.addBlock(base + glm::vec3(0.0f, 1.2f, 0.0f), glm::vec3(3.2f, 2.4f, 2.6f), WHITE);
	mesh.addFrustum(base + glm::vec3(0.0f, 2.4f, 0.0f), 2.9f, 0.0f, 1.8f, 4, RED);
	for (float x : {-0.8f, 0.8f}) {
		mesh.addBlock(base + glm::vec3(x, 1.3f, 1.32f), glm::vec3(0.6f, 0.7f, 0.08f), LAMP);
		mesh.addBlock(base + glm::vec3(x, 1.3f, -1.32f), glm::vec3(0.6f, 0.7f, 0.08f), LAMP);
	}
}

// Trees, a house and a lamp on one island.
// 一座島上的樹、屋子與路燈。
void decorateIsland(Mesh& mesh, const glm::vec3& center, float radius, float peak) {
	addHouse(mesh, glm::vec3(center.x, peak, center.z));
	addLamp(mesh, glm::vec3(center.x + radius * 0.3f, peak - 0.1f, center.z + radius * 0.2f));
	for (int i = 0; i < 6; ++i) {
		const float angle = i * 1.15f + center.x;
		const float distance = radius * (0.22f + 0.2f * noise(center.z + i));
		const glm::vec3 spot(center.x + std::cos(angle) * distance, peak - 0.2f,
		                     center.z + std::sin(angle) * distance);
		if (glm::length(spot - glm::vec3(center.x, peak - 0.2f, center.z)) > 3.0f) {
			addTree(mesh, spot, 0.8f + 0.7f * noise(angle));
		}
	}
}

// Two rails and, at intervals, ties and a pillar.
// 兩條鐵軌，間隔放枕木與支柱。
void addTrackPiece(Mesh& mesh, const core::Frame& from, const core::Frame& to, int index) {
	const glm::vec4 rail(0.96f, 0.52f, 0.34f, 0.12f);
	for (float side : {-0.75f, 0.75f}) {
		mesh.addBeam(from.position + from.right * side, to.position + to.right * side, 0.24f, rail);
	}
	const glm::vec3 spine = from.up * -0.45f;
	mesh.addBeam(from.position + spine, to.position + to.up * -0.45f, 0.4f, DARK);
	const glm::mat3 tie(from.right * 1.05f, from.up * 0.08f, from.forward * 0.18f);
	mesh.addBox(from.position + from.up * -0.18f, tie, WOOD);

	// No pillars where the car is upside down or on its side.
	// 車身倒置或側傾的段落不放支柱。
	if (index % 4 == 0 && from.up.y > 0.6f) {
		const glm::vec3 top = from.position + spine;
		mesh.addBeam(glm::vec3(top.x, SEA_FLOOR, top.z), top, 0.5f, WHITE);
	}
}

// Glowing red posts where the rail breaks off.
// 斷軌兩端的紅色警示柱。
void addBrokenEnd(Mesh& mesh, const core::Frame& frame) {
	const glm::vec4 warning(1.0f, 0.18f, 0.12f, 0.8f);
	for (float side : {-1.2f, 1.2f}) {
		const glm::vec3 foot = frame.position + frame.right * side;
		mesh.addBeam(foot, foot + frame.up * 1.1f, 0.28f, warning);
	}
}

// One seat section: floor, side walls, wheels and an empty chair.
// 一段座位：底板、側板、輪子與一張空椅子。
void addTub(Mesh& mesh, const glm::vec4& body) {
	mesh.addBlock({0.0f, 0.55f, 0.0f}, {1.9f, 0.25f, 2.05f}, DARK);
	for (float x : {-0.9f, 0.9f}) {
		mesh.addBlock({x, 0.9f, 0.0f}, {0.2f, 0.6f, 2.05f}, body);
		mesh.addBlock({x, 1.24f, 0.0f}, {0.24f, 0.1f, 2.05f}, WHITE);
		mesh.addBlock({x * 0.94f, 0.3f, 0.0f}, {0.28f, 0.55f, 0.55f}, DARK);
	}
	// Seat cushion and backrest.
	// 坐墊與椅背。
	mesh.addBlock({0.0f, 0.75f, -0.35f}, {1.4f, 0.18f, 0.8f}, WOOD);
	mesh.addBlock({0.0f, 1.25f, -0.85f}, {1.4f, 1.1f, 0.18f}, WOOD);
}

// Sloped nose with a glowing headlamp.
// 斜面車鼻與發光車燈。
void addNose(Mesh& mesh, const glm::vec4& body) {
	const glm::vec3 lowLeft(-1.0f, 0.45f, 1.0f);
	const glm::vec3 lowRight(1.0f, 0.45f, 1.0f);
	const glm::vec3 highLeft(-1.0f, 1.2f, 1.0f);
	const glm::vec3 highRight(1.0f, 1.2f, 1.0f);
	const glm::vec3 tip(0.0f, 0.65f, 2.2f);
	mesh.addTriangle(highLeft, tip, highRight, body);
	mesh.addTriangle(lowLeft, tip, highLeft, body);
	mesh.addTriangle(highRight, tip, lowRight, body);
	mesh.addTriangle(lowRight, tip, lowLeft, body);
	mesh.addBlock({0.0f, 0.5f, 2.05f}, {0.3f, 0.22f, 0.2f}, LAMP);
}

// Mountain with a jagged foot and two side peaks.
// 山腳不規則、帶兩個側峰的山。
void addMountain(Mesh& mesh, const glm::vec3& spot, float width, float height, float seed) {
	const int sides = 11;
	const glm::vec3 summit = spot + glm::vec3(0.0f, height, 0.0f);
	for (int i = 0; i < sides; ++i) {
		const glm::vec3 a = ringPoint(spot, width, spot.y, i, sides);
		const glm::vec3 b = ringPoint(spot, width, spot.y, i + 1, sides);
		const glm::vec3 c = ringPoint(spot, width * 0.45f, height * 0.4f, i + 1, sides);
		const glm::vec3 d = ringPoint(spot, width * 0.45f, height * 0.4f, i, sides);
		mesh.addQuad(b, a, d, c, ROCK);
		mesh.addTriangle(c, d, summit, ROCK);
	}
	for (float side : {-1.0f, 1.0f}) {
		const glm::vec3 foot =
		    spot + glm::vec3(width * 0.55f * side, 0.0f, width * 0.3f * noise(seed + side));
		mesh.addFrustum(foot, width * 0.5f, 0.0f, height * (0.4f + 0.25f * noise(seed * side)), 6,
		                ROCK);
	}
}

}  // namespace

void buildScenery(Mesh& mesh) {
	const float far = 420.0f;
	mesh.addQuad({-far, SEA_FLOOR, far}, {far, SEA_FLOOR, far}, {far, SEA_FLOOR, -far},
	             {-far, SEA_FLOOR, -far}, glm::vec4(0.62f, 0.55f, 0.50f, 0.0f));

	// Rocks scattered on the floor, seen through the water.
	// 海床上的石頭，可透過水面看到。
	for (int i = 0; i < 160; ++i) {
		const glm::vec3 spot(noise(i + 0.1f) * 180.0f - 90.0f, SEA_FLOOR,
		                     noise(i + 0.7f) * 180.0f - 90.0f);
		mesh.addFrustum(spot, 1.0f + noise(i + 2.0f) * 2.4f, 0.0f, 1.0f + noise(i + 3.0f) * 3.0f, 5,
		                ROCK);
	}

	const glm::vec3 village[4] = {
	    {6.0f, 0.0f, 12.0f}, {-24.0f, 0.0f, 14.0f}, {26.0f, 0.0f, 16.0f}, {-62.0f, 0.0f, -34.0f}};
	const float radius[4] = {13.0f, 9.0f, 9.5f, 12.0f};
	for (int i = 0; i < 4; ++i) {
		const float peak = 2.0f + radius[i] * 0.08f;
		addIsland(mesh, village[i], radius[i], peak);
		decorateIsland(mesh, village[i], radius[i], peak);
	}

	const glm::vec3 cape(core::LIGHTHOUSE_X, 0.0f, core::LIGHTHOUSE_Z);
	addIsland(mesh, cape, 13.0f, 3.0f);
	addLighthouse(mesh, glm::vec3(cape.x, 3.0f, cape.z));

	// Distant mountains along the horizon.
	// 地平線上的遠山。
	for (int i = 0; i < 22; ++i) {
		const float angle = i * 0.29f + noise(i + 5.0f) * 0.2f;
		const float distance = 230.0f + noise(i + 9.0f) * 80.0f;
		const glm::vec3 spot(std::cos(angle) * distance, -2.0f, std::sin(angle) * distance);
		addMountain(mesh, spot, 30.0f + noise(i + 1.0f) * 22.0f, 14.0f + noise(i + 4.0f) * 24.0f,
		            i + 1.0f);
	}
}

void buildSeaLamp(Mesh& mesh, bool isLit) {
	glm::vec4 glass(0.34f, 0.36f, 0.52f, 0.0f);
	if (isLit) {
		glass = LAMP;
	}
	mesh.addBeam({0.0f, -30.0f, 0.0f}, {0.0f, -0.6f, 0.0f}, 0.45f, DARK);
	mesh.addFrustum({0.0f, -0.7f, 0.0f}, 0.75f, 0.75f, 0.2f, 8, DARK);
	mesh.addFrustum({0.0f, -0.5f, 0.0f}, 0.55f, 0.65f, 1.1f, 8, glass);
	mesh.addFrustum({0.0f, 0.6f, 0.0f}, 0.95f, 0.0f, 0.7f, 8, RED);
}

void buildBeacon(Mesh& lantern, Mesh& beams) {
	lantern.addFrustum({0.0f, -1.2f, 0.0f}, 1.62f, 1.62f, 2.35f, 8,
	                   glm::vec4(1.0f, 0.86f, 0.5f, 1.0f));
	const glm::vec4 light(1.0f, 0.84f, 0.5f, 0.0f);
	for (float side : {-1.0f, 1.0f}) {
		const glm::vec3 tip(0.0f, 0.0f, 0.0f);
		const float far = 75.0f * side;
		beams.addTriangle(tip, {far, -5.0f, -6.0f}, {far, -5.0f, 6.0f}, light);
		beams.addTriangle(tip, {far, 3.0f, 6.0f}, {far, 3.0f, -6.0f}, light);
	}
}

namespace {

// Rails of one branch; the risky one has its middle missing.
// 一條支線的鐵軌；危險的那條中段缺軌。
void buildBranch(Mesh& mesh, const core::Track& track, const core::Fork& fork, int branch) {
	const float spacing = 1.2f;
	const int pieces = static_cast<int>(core::Fork::LENGTH / spacing);
	for (int i = -1; i <= pieces; ++i) {
		const float near = fork.start() + spacing * i;
		const float far = near + spacing;
		const float middle = spacing * (i + 0.5f) + fork.start();
		const bool isMissing = fork.hasGap() && branch == fork.faultSide() &&
		                       middle - fork.start() >= 20.0f && middle - fork.start() < 28.0f;
		core::Frame from = track.frameAt(track.parameterAt(near));
		core::Frame to = track.frameAt(track.parameterAt(far));
		fork.shift(from, near, branch);
		fork.shift(to, far, branch);
		if (!isMissing) {
			addTrackPiece(mesh, from, to, i);
		}
	}
}

}  // namespace

void buildTrack(Mesh& mesh, const core::Track& track, float blownStart, float blownEnd,
                const core::Fork& fork) {
	const float spacing = 1.2f;
	const int pieces = static_cast<int>(track.length() / spacing);
	const float step = track.length() / pieces;
	const auto isMissing = [&](float distance) {
		bool isBlown = blownStart >= 0.0f && distance >= blownStart && distance < blownEnd;
		if (blownStart > blownEnd) {
			isBlown = distance >= blownStart || distance < blownEnd;
		}
		return isBlown || track.isGapAt(track.parameterAt(distance));
	};
	bool wasGap = isMissing(step * (pieces - 0.5f));
	for (int i = 0; i < pieces; ++i) {
		const core::Frame from = track.frameAt(track.parameterAt(step * i));
		const bool isGap = isMissing(step * (i + 0.5f));
		const bool isForked = fork.covers(step * (i + 0.5f));
		if (isGap != wasGap && !isForked) {
			addBrokenEnd(mesh, from);
		}
		wasGap = isGap && !isForked;
		if (!isGap && !isForked) {
			const core::Frame to = track.frameAt(track.parameterAt(step * (i + 1)));
			addTrackPiece(mesh, from, to, i);
		}
	}
	if (fork.isActive()) {
		buildBranch(mesh, track, fork, core::FORK_LEFT);
		buildBranch(mesh, track, fork, core::FORK_RIGHT);
	}
}

void buildForkSign(Mesh& mesh, bool isFault) {
	const glm::vec4 white(0.96f, 0.95f, 0.9f, 0.3f);
	const glm::vec4 dark(0.1f, 0.09f, 0.12f, 0.0f);
	glm::vec4 panel(0.2f, 0.55f, 0.3f, 0.3f);
	if (isFault) {
		panel = glm::vec4(1.0f, 0.8f, 0.1f, 0.5f);
	}
	mesh.addBlock({0.0f, 0.7f, 0.0f}, {0.2f, 2.2f, 0.2f}, glm::vec4(0.3f, 0.2f, 0.14f, 0.0f));
	mesh.addBlock({0.0f, 2.3f, 0.0f}, {1.8f, 1.3f, 0.15f}, panel);
	if (!isFault) {
		// Three rounds: ammunition this way.
		// 三發子彈：這邊補彈。
		for (float x : {-0.45f, 0.0f, 0.45f}) {
			mesh.addBlock({x, 2.2f, 0.0f}, {0.22f, 0.6f, 0.22f}, white);
			mesh.addBlock({x, 2.62f, 0.0f}, {0.12f, 0.22f, 0.2f}, white);
		}
		return;
	}
	// A lightning bolt on both faces.
	// 兩面都看得到的閃電。
	mesh.addBeam({0.25f, 2.85f, 0.0f}, {-0.25f, 2.3f, 0.0f}, 0.22f, dark);
	mesh.addBeam({-0.25f, 2.3f, 0.0f}, {0.25f, 2.3f, 0.0f}, 0.22f, dark);
	mesh.addBeam({0.25f, 2.3f, 0.0f}, {-0.25f, 1.75f, 0.0f}, 0.22f, dark);
}

void buildFuseBox(Mesh& mesh, bool isFixed) {
	const glm::vec4 steel(0.55f, 0.58f, 0.66f, 0.1f);
	const glm::vec4 stripe(1.0f, 0.8f, 0.1f, 0.4f);
	glm::vec4 lamp(1.0f, 0.15f, 0.12f, 0.9f);
	if (isFixed) {
		lamp = glm::vec4(0.2f, 1.0f, 0.4f, 0.9f);
	}
	mesh.addBlock({0.0f, 1.1f, 0.0f}, {1.1f, 2.0f, 1.1f}, steel);
	mesh.addBlock({0.0f, 1.5f, 0.0f}, {1.18f, 0.3f, 1.18f}, stripe);
	mesh.addBlock({0.0f, -0.4f, 0.0f}, {0.3f, 1.2f, 0.3f}, glm::vec4(0.2f, 0.18f, 0.2f, 0.0f));
	mesh.addBall({0.0f, 2.45f, 0.0f}, glm::vec3(0.38f), lamp);
}

void buildAmmoCrate(Mesh& mesh) {
	const glm::vec4 olive(0.24f, 0.38f, 0.18f, 0.1f);
	const glm::vec4 band(0.95f, 0.9f, 0.7f, 0.3f);
	const glm::vec4 brass(1.0f, 0.75f, 0.2f, 0.7f);
	mesh.addBlock({0.0f, 0.7f, 0.0f}, {1.5f, 1.1f, 1.1f}, olive);
	mesh.addBlock({0.0f, 0.95f, 0.0f}, {1.56f, 0.2f, 1.16f}, band);
	for (float x : {-0.45f, 0.0f, 0.45f}) {
		mesh.addBlock({x, 1.6f, 0.0f}, {0.24f, 0.7f, 0.24f}, brass);
		mesh.addBlock({x, 2.05f, 0.0f}, {0.14f, 0.24f, 0.14f}, brass);
	}
}

void buildBeam(Mesh& mesh) {
	const glm::vec4 wood(0.45f, 0.27f, 0.14f, 0.05f);
	const glm::vec4 warn(1.0f, 0.82f, 0.1f, 0.2f);
	for (float side : {-2.2f, 2.2f}) {
		mesh.addBlock({side, 1.6f, 0.0f}, {0.35f, 3.6f, 0.35f}, wood);
	}
	mesh.addBlock({0.0f, 3.1f, 0.0f}, {4.8f, 0.5f, 0.45f}, wood);
	for (float x = -1.8f; x <= 1.8f; x += 0.9f) {
		mesh.addBlock({x, 3.1f, 0.0f}, {0.4f, 0.54f, 0.49f}, warn);
	}
}

void buildCar(Mesh& mesh, CarPart part) {
	glm::vec4 body(0.18f, 0.62f, 0.74f, 0.0f);
	if (part == CarPart::Front) {
		body = RED;
	}
	addTub(mesh, body);
	if (part == CarPart::Front) {
		mesh.addBlock({0.0f, 0.9f, 1.0f}, {1.7f, 0.6f, 0.2f}, body);
		addNose(mesh, body);
	}
	if (part == CarPart::Back) {
		mesh.addBlock({0.0f, 1.05f, -1.0f}, {1.7f, 0.9f, 0.2f}, body);
	}
}

void buildHero(Mesh& mesh) {
	const glm::vec4 coat(1.0f, 0.82f, 0.16f, 0.15f);
	const glm::vec4 skin(1.0f, 0.76f, 0.60f, 0.0f);
	const glm::vec4 scarf(0.95f, 0.16f, 0.24f, 0.25f);
	mesh.addFrustum({0.0f, 0.65f, -0.3f}, 0.55f, 0.34f, 1.05f, 9, coat);
	mesh.addBall({0.0f, 2.05f, -0.3f}, {0.42f, 0.4f, 0.4f}, skin);
	// Red cap, big eyes and a long scarf that trails behind.
	// 紅帽、大眼睛與向後飄的長圍巾。
	mesh.addBall({0.0f, 2.34f, -0.34f}, {0.46f, 0.24f, 0.46f}, scarf);
	for (float side : {-0.15f, 0.15f}) {
		mesh.addBlock({side, 2.06f, 0.09f}, {0.1f, 0.14f, 0.06f}, DARK);
	}
	mesh.addFrustum({0.0f, 1.6f, -0.3f}, 0.42f, 0.4f, 0.2f, 9, scarf);
	mesh.addBeam({0.15f, 1.72f, -0.6f}, {0.4f, 1.95f, -1.6f}, 0.22f, scarf);
	mesh.addBeam({0.4f, 1.95f, -1.6f}, {0.2f, 1.8f, -2.5f}, 0.16f, scarf);
	for (float side : {-1.0f, 1.0f}) {
		mesh.addBeam({0.34f * side, 1.45f, -0.3f}, {0.8f * side, 1.95f, 0.0f}, 0.2f, coat);
		mesh.addBall({0.82f * side, 1.98f, 0.02f}, glm::vec3(0.14f), skin);
	}
}

}  // namespace render
