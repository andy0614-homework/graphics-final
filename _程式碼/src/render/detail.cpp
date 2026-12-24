// c++17 + glm 1.0.3
// Optional decoration layers for stronger computers.
// 給效能較好電腦的選配裝飾層。
#include "render/scene.h"

#include <cmath>

namespace render {
namespace {

struct Island {
	glm::vec3 center;
	float radius;
};

// Same places as the islands in buildScenery.
// 位置與 buildScenery 的島嶼一致。
const Island ISLANDS[5] = {
    {{6.0f, 0.0f, 12.0f}, 13.0f},    {{-24.0f, 0.0f, 14.0f}, 9.0f},  {{26.0f, 0.0f, 16.0f}, 9.5f},
    {{-62.0f, 0.0f, -34.0f}, 12.0f}, {{-4.0f, 0.0f, -34.0f}, 13.0f},
};

float random01(float seed) {
	const float value = std::sin(seed * 91.7f) * 24634.6345f;
	return value - std::floor(value);
}

// Point around an island at a fraction of its radius.
// 島嶼周圍某半徑比例處的點。
glm::vec3 around(const Island& island, float angle, float fraction, float height) {
	const float distance = island.radius * fraction;
	return glm::vec3(island.center.x + std::cos(angle) * distance, height,
	                 island.center.z + std::sin(angle) * distance);
}

// Bushes and flowers on the grass.
// 草地上的灌木與花。
void addPlants(Mesh& mesh) {
	const glm::vec4 bush(0.24f, 0.55f, 0.40f, 0.0f);
	const glm::vec4 petals[3] = {
	    {1.0f, 0.55f, 0.65f, 0.15f}, {1.0f, 0.86f, 0.40f, 0.15f}, {0.75f, 0.62f, 1.0f, 0.15f}};
	for (const Island& island : ISLANDS) {
		const float ground = 1.9f + island.radius * 0.08f;
		for (int i = 0; i < 40; ++i) {
			const float seed = island.center.x + i * 1.37f;
			const glm::vec3 spot = around(island, random01(seed) * 6.28f,
			                              0.25f + 0.18f * random01(seed + 1.0f), ground);
			if (i % 4 == 0) {
				mesh.addFrustum(spot, 0.55f, 0.15f, 0.6f, 6, bush);
				continue;
			}
			mesh.addBlock(spot + glm::vec3(0.0f, 0.3f, 0.0f), glm::vec3(0.22f), petals[i % 3]);
		}
	}
}

// Little sailboat: hull, mast and sail.
// 小帆船：船身、桅杆與帆。
void addBoat(Mesh& mesh, const glm::vec3& spot) {
	const glm::vec4 hull(0.56f, 0.26f, 0.30f, 0.0f);
	const glm::vec4 sail(1.0f, 0.90f, 0.78f, 0.0f);
	mesh.addBlock(spot + glm::vec3(0.0f, 0.35f, 0.0f), glm::vec3(1.4f, 0.6f, 3.2f), hull);
	mesh.addBeam(spot + glm::vec3(0.0f, 0.6f, 0.0f), spot + glm::vec3(0.0f, 4.6f, 0.0f), 0.14f,
	             hull);
	const glm::vec3 foot = spot + glm::vec3(0.0f, 1.1f, 0.0f);
	const glm::vec3 top = spot + glm::vec3(0.0f, 4.5f, 0.0f);
	mesh.addTriangle(foot, foot + glm::vec3(0.0f, 0.0f, 1.8f), top, sail);
	mesh.addTriangle(foot, top, foot + glm::vec3(0.0f, 0.0f, -1.3f), sail);
}

// Boats at sea and red buoys with lights.
// 海上的船與帶燈的紅色浮標。
void addHarbour(Mesh& mesh) {
	const glm::vec3 boats[5] = {{-8.0f, 0.0f, 30.0f},
	                            {40.0f, 0.0f, -34.0f},
	                            {-44.0f, 0.0f, -2.0f},
	                            {70.0f, 0.0f, 30.0f},
	                            {-78.0f, 0.0f, 24.0f}};
	for (const glm::vec3& spot : boats) {
		addBoat(mesh, spot);
	}
	for (int i = 0; i < 14; ++i) {
		const float angle = i * 0.449f;
		const glm::vec3 spot(std::cos(angle) * 72.0f, -0.2f, std::sin(angle) * 72.0f - 8.0f);
		mesh.addFrustum(spot, 0.7f, 0.35f, 1.3f, 7, glm::vec4(0.9f, 0.24f, 0.26f, 0.0f));
		mesh.addBlock(spot + glm::vec3(0.0f, 1.6f, 0.0f), glm::vec3(0.35f),
		              glm::vec4(1.0f, 0.72f, 0.3f, 1.0f));
	}
}

// Glowing specks drifting above the islands.
// 浮在島嶼上方的螢光點。
void addFireflies(Mesh& mesh) {
	const glm::vec4 glow(1.0f, 0.92f, 0.45f, 1.0f);
	for (const Island& island : ISLANDS) {
		for (int i = 0; i < 24; ++i) {
			const float seed = island.center.z + i * 2.11f;
			const float height = 4.0f + 5.0f * random01(seed + 2.0f);
			mesh.addBlock(around(island, random01(seed) * 6.28f, random01(seed + 1.0f), height),
			              glm::vec3(0.12f), glow);
		}
	}
}

}  // namespace

void buildDetail(Mesh& mesh, int layer) {
	if (layer == 0) {
		addPlants(mesh);
		return;
	}
	if (layer == 1) {
		addHarbour(mesh);
		return;
	}
	addFireflies(mesh);
}

}  // namespace render
