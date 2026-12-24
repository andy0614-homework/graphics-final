// c++17 + opengl 3.3 (glad 2.0.8) + glm 1.0.3
// Tracers, blocky blood, splats on the sea and falling bodies.
// 曳光彈、方塊血、海面血跡與墜落的屍體。
#pragma once

#include "core/combat.h"
#include "render/mesh.h"

#include <vector>

namespace render {

// A defeated enemy tumbling into the sea.
// 被打下、翻滾落海的敵人。
struct Corpse {
	int type;
	glm::vec3 position;
	glm::vec3 velocity;
	float spin;
};

class Effects {
public:
	// React to what just happened; muzzle is where tracers start.
	// 依剛發生的事產生特效；muzzle 是曳光彈起點。
	void add(const std::vector<core::CombatEvent>& events, const glm::vec3& muzzle);

	void update(float seconds);
	void clear();

	// Draw particles, splats and tracers with the bound scene shader.
	// 用目前綁定的場景 shader 畫粒子、血跡與曳光彈。
	void draw();

	const std::vector<Corpse>& corpses() const;

	// Blood on the sea for the water shader: x, z, radius, strength.
	// 交給水 shader 的海面血漬：x、z、半徑、濃度。
	std::vector<glm::vec4> stains() const;

	// Recoil or swing amount of the held weapon, 1 right after use.
	// 手上武器的後座或揮動量，剛使用時為 1。
	float kick() const;

private:
	struct Drop {
		glm::vec3 position;
		glm::vec3 velocity;
		float size;
	};
	struct Splat {
		glm::vec3 position;
		float life;
		int seed;
		// How much blood has gathered here.
		// 這裡累積了多少血。
		float amount;
	};
	struct Tracer {
		glm::vec3 from;
		glm::vec3 to;
		float life;
	};

	void burst(const glm::vec3& spot, int count, float force);
	void addSplat(const glm::vec3& spot);
	float random();

	std::vector<Drop> drops;
	// Fire and debris of explosions.
	// 爆炸的火光與碎片。
	std::vector<Drop> sparks;
	std::vector<Splat> splats;
	std::vector<Tracer> tracers;
	std::vector<Corpse> bodies;
	Mesh mesh;
	float recoil = 0.0f;
	int seed = 0;
};

}  // namespace render
