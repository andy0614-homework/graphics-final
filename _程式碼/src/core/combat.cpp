// c++17 + glm 1.0.3 + nlohmann/json 3.12.0
// Gull behaviour, orbs and health.
// 海鷗行為、光彈與血量。
#include "core/combat.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

namespace core {
namespace {

using Json = nlohmann::json;

constexpr float GULL_SPEED = 6.5f;
constexpr float LEAVE_SPEED = 14.0f;
constexpr float LEAVE_DISTANCE = 40.0f;
constexpr float PECK_REACH = 1.4f;
constexpr float ORB_SPEED = 70.0f;
constexpr float ORB_LIFE = 1.2f;
constexpr float HIT_REACH = 1.3f;
// How close the aim ray must pass for the orb to home in.
// 瞄準射線離海鷗多近就自動追蹤。
constexpr float AIM_ASSIST = 2.4f;
constexpr float SHOT_COOLDOWN = 0.22f;
constexpr float FREE_AIM_RANGE = 45.0f;

CombatText readText(const Json& block, const char* key, const CombatText& fallback) {
	if (!block.contains(key)) {
		return fallback;
	}
	return {block.at(key).at("zh").get<std::string>(), block.at(key).at("en").get<std::string>()};
}

}  // namespace

bool Combat::configure(const std::string& storyText) {
	try {
		const Json file = Json::parse(storyText);
		if (file.contains("combat")) {
			const Json& block = file.at("combat");
			maxHealth = block.value("heroHealth", maxHealth);
			peckDamage = block.value("peckDamage", peckDamage);
			gullHealth = block.value("gullHealth", gullHealth);
			gullsToWin = block.value("gullsToWin", gullsToWin);
			win = readText(block, "win", win);
			lose = readText(block, "lose", lose);
		}
	} catch (const Json::exception& error) {
		LOG_WARN(std::string("story.json combat block: ") + error.what());
		return false;
	}
	reset();
	return true;
}

void Combat::reset() {
	flock.clear();
	orbs.clear();
	health = maxHealth;
	spawnWait = 1.0f;
	cooldown = 0.0f;
	chased = 0;
}

float Combat::random() {
	++seed;
	const float value = std::sin(static_cast<float>(seed) * 12.9898f) * 43758.5453f;
	return value - std::floor(value);
}

void Combat::spawn() {
	const float ahead = 14.0f + random() * 18.0f;
	const float across = (random() - 0.5f) * 44.0f;
	const float high = 7.0f + random() * 9.0f;
	const glm::vec3 offset(across, high, ahead);
	flock.push_back({nextId, offset, gullHealth, random() * 3.0f, false, false});
	++nextId;
}

void Combat::update(float seconds) {
	if (isWon() || isLost()) {
		return;
	}
	cooldown = std::max(cooldown - seconds, 0.0f);

	// The flock grows and arrives faster as gulls are chased away.
	// 趕走越多，海鷗來得越快越多。
	const float progress = static_cast<float>(chased) / std::max(gullsToWin, 1);
	const int limit = 3 + static_cast<int>(progress * 3.0f);
	spawnWait -= seconds;
	if (spawnWait <= 0.0f && static_cast<int>(flock.size()) < limit) {
		spawn();
		spawnWait = 2.2f - progress;
	}
	moveShots(seconds);
	moveGulls(seconds);
}

void Combat::moveGulls(float seconds) {
	for (Gull& gull : flock) {
		gull.age += seconds;
		const float distance = glm::length(gull.offset);
		const glm::vec3 away = gull.offset / std::max(distance, 0.001f);
		if (gull.isLeaving) {
			const glm::vec3 flee = glm::normalize(away + glm::vec3(0.0f, 1.0f, 0.0f));
			gull.offset += flee * LEAVE_SPEED * seconds;
			continue;
		}
		gull.offset -= away * GULL_SPEED * seconds;
		gull.offset.y += std::sin(gull.age * 3.0f) * 1.5f * seconds;
		if (glm::length(gull.offset) < PECK_REACH) {
			health = std::max(health - peckDamage, 0.0f);
			gull.isLeaving = true;
		}
	}
	const auto isGone = [](const Gull& gull) {
		return gull.isLeaving && glm::length(gull.offset) > LEAVE_DISTANCE;
	};
	flock.erase(std::remove_if(flock.begin(), flock.end(), isGone), flock.end());
}

Gull* Combat::findGull(int id) {
	for (Gull& gull : flock) {
		if (gull.id == id && !gull.isLeaving) {
			return &gull;
		}
	}
	return nullptr;
}

void Combat::moveShots(float seconds) {
	for (Shot& shot : orbs) {
		shot.life -= seconds;
		Gull* gull = findGull(shot.target);
		if (gull != nullptr) {
			shot.direction = glm::normalize(gull->offset - shot.offset);
		}
		shot.offset += shot.direction * ORB_SPEED * seconds;
		if (gull == nullptr || glm::length(gull->offset - shot.offset) > HIT_REACH) {
			continue;
		}
		shot.life = 0.0f;
		gull->isHurt = true;
		gull->health -= 1.0f;
		if (gull->health <= 0.0f) {
			gull->isLeaving = true;
			++chased;
		}
	}
	const auto isSpent = [](const Shot& shot) { return shot.life <= 0.0f; };
	orbs.erase(std::remove_if(orbs.begin(), orbs.end(), isSpent), orbs.end());
}

bool Combat::shoot(const glm::vec3& rayOrigin, const glm::vec3& rayDirection) {
	if (cooldown > 0.0f || isWon() || isLost() || glm::length(rayDirection) < 0.001f) {
		return false;
	}
	cooldown = SHOT_COOLDOWN;
	const glm::vec3 ray = glm::normalize(rayDirection);

	int target = -1;
	float best = AIM_ASSIST;
	for (const Gull& gull : flock) {
		const float along = glm::dot(gull.offset - rayOrigin, ray);
		const float miss = glm::length(gull.offset - (rayOrigin + ray * along));
		if (!gull.isLeaving && along > 0.0f && miss < best) {
			best = miss;
			target = gull.id;
		}
	}
	const glm::vec3 aim = rayOrigin + ray * FREE_AIM_RANGE;
	const glm::vec3 hand(0.0f, 0.6f, 0.0f);
	orbs.push_back({hand, glm::normalize(aim - hand), target, ORB_LIFE});
	return true;
}

const std::vector<Gull>& Combat::gulls() const {
	return flock;
}

const std::vector<Shot>& Combat::shots() const {
	return orbs;
}

float Combat::heroHealth() const {
	return health;
}

float Combat::heroMaxHealth() const {
	return maxHealth;
}

float Combat::gullMaxHealth() const {
	return gullHealth;
}

bool Combat::isHeroHurt() const {
	return health < maxHealth;
}

int Combat::repelled() const {
	return chased;
}

int Combat::goal() const {
	return gullsToWin;
}

bool Combat::isWon() const {
	return chased >= gullsToWin;
}

bool Combat::isLost() const {
	return health <= 0.0f;
}

const CombatText& Combat::winText() const {
	return win;
}

const CombatText& Combat::loseText() const {
	return lose;
}

}  // namespace core
