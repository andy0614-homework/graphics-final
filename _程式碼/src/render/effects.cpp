// c++17 + opengl 3.3 (glad 2.0.8) + glm 1.0.3
// Effect simulation and drawing.
// 特效模擬與繪製。
#include "render/effects.h"

#include <algorithm>
#include <cmath>

namespace render {
namespace {

constexpr float GRAVITY = 18.0f;
// Where drops count as having reached the sea.
// 血滴視為落海的高度。
constexpr float SEA_LEVEL = 0.4f;
constexpr float SPLAT_SECONDS = 14.0f;
// Drops landing this close feed the same stain.
// 落點這麼近的血併成同一灘。
constexpr float MERGE_REACH = 2.0f;
constexpr float MOST_AMOUNT = 1.8f;
constexpr float TRACER_SECONDS = 0.09f;
constexpr float KICK_FADE = 6.0f;
// Matches the array size in water.frag.
// 需與 water.frag 的陣列大小一致。
constexpr size_t MAX_SPLATS = 48;

const glm::vec4 BLOOD(0.82f, 0.02f, 0.06f, 0.3f);
const glm::vec4 TRACER(1.0f, 0.90f, 0.55f, 1.0f);
const glm::vec4 CHIP(0.85f, 0.75f, 0.62f, 0.1f);

}  // namespace

float Effects::random() {
	++seed;
	const float value = std::sin(static_cast<float>(seed) * 12.9898f) * 43758.5453f;
	return value - std::floor(value);
}

void Effects::burst(const glm::vec3& spot, int count, float force) {
	for (int i = 0; i < count; ++i) {
		const glm::vec3 spread(random() - 0.5f, random() - 0.2f, random() - 0.5f);
		drops.push_back({spot, spread * force, 0.18f + random() * 0.32f});
	}
}

void Effects::addSplat(const glm::vec3& spot) {
	for (Splat& splat : splats) {
		const glm::vec2 apart(splat.position.x - spot.x, splat.position.z - spot.z);
		if (glm::length(apart) < MERGE_REACH) {
			splat.amount = std::min(splat.amount + 0.15f, MOST_AMOUNT);
			splat.life = std::max(splat.life, SPLAT_SECONDS * 0.6f);
			return;
		}
	}
	splats.push_back({{spot.x, SEA_LEVEL, spot.z}, SPLAT_SECONDS, seed, 0.6f});
	if (splats.size() > MAX_SPLATS) {
		splats.erase(splats.begin());
	}
}

std::vector<glm::vec4> Effects::stains() const {
	std::vector<glm::vec4> found;
	for (const Splat& splat : splats) {
		// Fresh blood is small and dense, then it spreads and thins out.
		// 剛落下時小而濃，之後暈開變淡。
		const float age = SPLAT_SECONDS - splat.life;
		const float spread = 1.0f - std::exp(-std::max(age, 0.0f) / 3.0f);
		const float radius = (0.9f + 3.2f * spread) * std::sqrt(splat.amount);
		const float strength = std::min(splat.life / 6.0f, 1.0f) * (1.0f - 0.35f * spread);
		found.push_back({splat.position.x, splat.position.z, radius, strength});
	}
	return found;
}

void Effects::add(const std::vector<core::CombatEvent>& events, const glm::vec3& muzzle) {
	for (const core::CombatEvent& event : events) {
		if (event.kind == core::CombatEventKind::Shot) {
			recoil = 1.0f;
			// The shovel (index 3) has no tracer.
			// 鐵鏟（編號 3）沒有曳光。
			if (event.type != 3) {
				tracers.push_back({muzzle, event.position, TRACER_SECONDS});
			}
			continue;
		}
		if (event.kind == core::CombatEventKind::Explosion) {
			for (int i = 0; i < 140; ++i) {
				const glm::vec3 spread(random() - 0.5f, random(), random() - 0.5f);
				sparks.push_back({event.position, spread * 26.0f, 0.3f + random() * 0.8f});
			}
			continue;
		}
		if (event.kind == core::CombatEventKind::Hit) {
			burst(event.position, 28, 10.0f);
			continue;
		}
		if (event.kind == core::CombatEventKind::Kill) {
			burst(event.position, 70, 15.0f);
			const glm::vec3 push = glm::normalize(event.position - muzzle) * 9.0f;
			bodies.push_back({event.type, event.from, push + glm::vec3(0.0f, 6.0f, 0.0f), 0.0f});
			continue;
		}
		const bool isBlow = event.kind == core::CombatEventKind::HeroHit ||
		                    event.kind == core::CombatEventKind::TowerHit ||
		                    event.kind == core::CombatEventKind::PersonHit;
		if (isBlow) {
			burst(event.position, 24, 10.0f);
		}
	}
}

void Effects::update(float seconds) {
	recoil = std::max(recoil - KICK_FADE * seconds, 0.0f);
	for (Drop& drop : drops) {
		drop.velocity.y -= GRAVITY * seconds;
		drop.position += drop.velocity * seconds;
		if (drop.position.y <= SEA_LEVEL && random() < 0.35f) {
			addSplat(drop.position);
		}
	}
	const auto isSunk = [](const Drop& drop) { return drop.position.y <= SEA_LEVEL; };
	drops.erase(std::remove_if(drops.begin(), drops.end(), isSunk), drops.end());

	for (Drop& spark : sparks) {
		spark.velocity.y -= GRAVITY * seconds;
		spark.position += spark.velocity * seconds;
		spark.size -= 0.35f * seconds;
	}
	const auto isBurnt = [](const Drop& spark) { return spark.size <= 0.05f; };
	sparks.erase(std::remove_if(sparks.begin(), sparks.end(), isBurnt), sparks.end());

	for (Corpse& body : bodies) {
		body.velocity.y -= GRAVITY * seconds;
		body.position += body.velocity * seconds;
		body.spin += 7.0f * seconds;
		if (body.position.y <= SEA_LEVEL) {
			addSplat(body.position);
			addSplat(body.position + glm::vec3(1.2f, 0.0f, 0.8f));
		}
	}
	const auto isDown = [](const Corpse& body) { return body.position.y <= SEA_LEVEL; };
	bodies.erase(std::remove_if(bodies.begin(), bodies.end(), isDown), bodies.end());

	for (Splat& splat : splats) {
		splat.life -= seconds;
	}
	const auto isFaded = [](const Splat& splat) { return splat.life <= 0.0f; };
	splats.erase(std::remove_if(splats.begin(), splats.end(), isFaded), splats.end());

	for (Tracer& tracer : tracers) {
		tracer.life -= seconds;
	}
	const auto isGone = [](const Tracer& tracer) { return tracer.life <= 0.0f; };
	tracers.erase(std::remove_if(tracers.begin(), tracers.end(), isGone), tracers.end());
}

void Effects::clear() {
	drops.clear();
	sparks.clear();
	splats.clear();
	tracers.clear();
	bodies.clear();
}

void Effects::draw() {
	mesh.clear();
	for (const Drop& drop : drops) {
		mesh.addBlock(drop.position, glm::vec3(drop.size), BLOOD);
	}
	for (const Drop& spark : sparks) {
		glm::vec4 flame(1.0f, 0.62f, 0.12f, 1.0f);
		if (spark.size < 0.45f) {
			flame = glm::vec4(0.35f, 0.3f, 0.34f, 0.0f);
		}
		mesh.addBlock(spark.position, glm::vec3(spark.size), flame);
	}
	for (const Tracer& tracer : tracers) {
		// A short bright dash that travels to the target, thin at the tail.
		// 一小段亮線飛向目標，尾端較細。
		const float done = 1.0f - tracer.life / TRACER_SECONDS;
		const glm::vec3 head = glm::mix(tracer.from, tracer.to, std::min(done + 0.35f, 1.0f));
		const glm::vec3 tail = glm::mix(tracer.from, tracer.to, done);
		const glm::vec3 middle = glm::mix(tail, head, 0.6f);
		mesh.addBeam(tail, middle, 0.025f, TRACER);
		mesh.addBeam(middle, head, 0.07f, TRACER);
		mesh.addBlock(tracer.to, glm::vec3(0.3f * (tracer.life / TRACER_SECONDS)), CHIP);
	}
	mesh.upload();
	mesh.draw();
}

const std::vector<Corpse>& Effects::corpses() const {
	return bodies;
}

float Effects::kick() const {
	return recoil;
}

}  // namespace render
