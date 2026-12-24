// c++17 + glm 1.0.3 + nlohmann/json 3.12.0
// Levels, enemies and weapons.
// 關卡、敵人與武器。
#include "core/combat.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

namespace core {
namespace {

using Json = nlohmann::json;

// A rush lasts at least this long and at most this long.
// 衝刺階段的最短與最長秒數。
constexpr float RUSH_MIN_SECONDS = 8.0f;
constexpr float RUSH_MAX_SECONDS = 30.0f;
constexpr float CLEARED_SECONDS = 3.0f;
// Horizontal distance from the lighthouse where the defence starts.
// 離燈塔多近（水平距離）開始守塔。
constexpr float DEFEND_DISTANCE = 45.0f;
// Enemies strike from arm's length so they never fill the screen.
// 敵人在一段距離外攻擊，不會糊住整個畫面。
constexpr float HERO_REACH = 4.5f;
constexpr float TOWER_REACH = 0.8f;
constexpr float CRITICAL_BONUS = 2.0f;
constexpr float MELEE_CONE = 0.55f;
// The boss keeps this distance and rests between blows.
// Boss 保持的距離，以及兩次出手間的喘息。
constexpr float BOSS_REACH = 24.0f;
constexpr float BOSS_REST = 4.0f;
constexpr float BOSS_TURN = 0.35f;
constexpr float BOSS_MINION_SECONDS = 10.0f;
// The beach: ring radius, height, and where creatures surface.
// 沙灘：環半徑、高度，以及海中生物浮出的距離。
constexpr float BEACH_RADIUS = 10.6f;
constexpr float BEACH_HEIGHT = 0.9f;
constexpr float SURFACE_RADIUS = 23.0f;
constexpr float SWIM_RADIUS = 19.0f;
constexpr float SHARK_START = 36.0f;
// Huggers sit this far in front of the face and nibble at this pace.
// 黏臉怪停在臉前的距離與啃咬間隔。
constexpr float HUG_DISTANCE = 3.2f;
constexpr float HUG_REACH = 5.0f;
constexpr float HUG_BITE_SECONDS = 1.5f;
// Circlers orbit for a while, then dive.
// 盤旋怪繞一陣子後俯衝。
constexpr float ORBIT_RADIUS = 14.0f;
constexpr float ORBIT_TURN = 0.9f;
constexpr float ORBIT_SECONDS = 8.0f;
constexpr float BITE_REACH = 2.0f;
// A combo ends after this long without a kill or a jump.
// 這麼久沒有擊落或跳躍，連擊就中斷。
constexpr float COMBO_SECONDS = 6.0f;
// A smaller cheer comes this often.
// 較小的喝采間隔。
constexpr int COMBO_CHEER_EVERY = 5;
constexpr float MISS_DAMAGE = 12.0f;
// A repaired circuit heals the tower; while any is broken the tower decays.
// 修好一處燈塔回血；只要還有故障燈塔就持續受損。
constexpr float REPAIR_HEAL = 40.0f;
// Mashing the box is also the way to get your own health back.
// 連打電箱同時是主角回血的方法。
constexpr float REPAIR_HERO_HEAL = 35.0f;
constexpr float POWER_DRAIN = 0.5f;
constexpr float SEA_SPAWN_SECONDS = 3.5f;
constexpr float CIRCLE_SECONDS = 4.0f;
constexpr int CIRCLE_MOST = 3;
constexpr float HUG_SECONDS = 30.0f;
// Most birds stay back and only swoop now and then; one in DIVER_EVERY comes in close.
// 多數的鳥保持距離、偶爾俯衝；每 DIVER_EVERY 隻才有一隻衝到臉前。
constexpr int DIVER_EVERY = 4;
constexpr float STAND_OFF = 13.0f;
constexpr float SWOOP_REACH = 7.0f;
constexpr float SWOOP_AFTER = 5.0f;
constexpr float SWOOP_REST = 5.0f;
// A swoop hurts less than a bird that crashes into you, since it can come again.
// 俯衝可以一再發生，傷害比直接撞上來得輕。
constexpr float SWOOP_HURT = 0.5f;

bool isSeaType(int type) {
	return type == CRAB_TYPE || type == OCTOPUS_TYPE || type == SHARK_TYPE;
}

CombatText readText(const Json& block, const CombatText& fallback) {
	return {block.value("zh", fallback.chinese), block.value("en", fallback.english)};
}

Weapon readWeapon(const Json& item, const Weapon& base) {
	Weapon weapon = base;
	weapon.name = readText(item, base.name);
	weapon.damage = item.value("damage", base.damage);
	weapon.interval = item.value("interval", base.interval);
	weapon.range = item.value("range", base.range);
	weapon.magazine = item.value("magazine", base.magazine);
	weapon.reserve = item.value("reserve", base.reserve);
	weapon.reloadSeconds = item.value("reload", base.reloadSeconds);
	return weapon;
}

EnemyType readEnemy(const Json& item, const EnemyType& base) {
	EnemyType type = base;
	type.name = readText(item, base.name);
	type.health = item.value("health", base.health);
	type.speed = item.value("speed", base.speed);
	type.damage = item.value("damage", base.damage);
	type.fromLevel = item.value("fromLevel", base.fromLevel);
	return type;
}

}  // namespace

float lighthouseDistance(const glm::vec3& origin, const glm::vec3& ray, float reach) {
	// Cut the ray with a circle on the ground plane, then check the height.
	// 在地面投影上與圓求交，再檢查高度。
	const float x = origin.x - LIGHTHOUSE_X;
	const float z = origin.z - LIGHTHOUSE_Z;
	const float a = ray.x * ray.x + ray.z * ray.z;
	const float b = 2.0f * (x * ray.x + z * ray.z);
	const float c = x * x + z * z - LIGHTHOUSE_RADIUS * LIGHTHOUSE_RADIUS;
	const float under = b * b - 4.0f * a * c;
	if (a < 0.000001f || under < 0.0f) {
		return reach;
	}
	const float along = (-b - std::sqrt(under)) / (2.0f * a);
	const float height = origin.y + ray.y * along;
	if (along < 0.0f || along > reach || height < 0.0f || height > LIGHTHOUSE_TOP) {
		return reach;
	}
	return along;
}

void Combat::keepOutOfTower(Enemy& enemy) const {
	const float room = LIGHTHOUSE_RADIUS + types[enemy.type].radius * 0.5f;
	const float x = enemy.position.x - LIGHTHOUSE_X;
	const float z = enemy.position.z - LIGHTHOUSE_Z;
	const float flat = std::sqrt(x * x + z * z);
	if (flat >= room || flat < 0.001f || enemy.position.y > LIGHTHOUSE_TOP) {
		return;
	}
	enemy.position.x = LIGHTHOUSE_X + x / flat * room;
	enemy.position.z = LIGHTHOUSE_Z + z / flat * room;
}

glm::vec3 beachSpot(const glm::vec3& tower, int index) {
	const float angle = 6.2831853f * index / BEACH_PEOPLE + 0.3f;
	float radius = BEACH_RADIUS;
	float height = BEACH_HEIGHT;
	if (index >= FIRST_SWIMMER) {
		radius = SWIM_RADIUS;
		height = 0.0f;
	}
	return {tower.x + std::cos(angle) * radius, height, tower.z + std::sin(angle) * radius};
}

// Order matters: the models in the renderer follow the same order.
// 順序固定：renderer 的模型依同樣順序。
Combat::Combat()
    : arsenal{{{"手槍", "Pistol"}, 2.0f, 0.28f, 160.0f, false, false, 18, 0.7f},
	          {{"狙擊槍", "Sniper"}, 8.0f, 1.1f, 320.0f, false, false, 8, 1.3f, 32},
	          {{"步槍", "Rifle"}, 1.0f, 0.1f, 160.0f, true, false, 45, 1.0f, 180},
	          {{"鐵鏟", "Shovel"}, 6.0f, 0.55f, 9.0f, false, true, 0, 0.0f}},
      types{{{"呆海鷗", "Derp gull"}, 4.0f, 7.0f, 8.0f, 1.9f, 1},
	        {{"雨燕", "Swift"}, 2.0f, 12.0f, 5.0f, 1.4f, 2},
	        {{"貓頭鷹", "Owl"}, 10.0f, 4.0f, 15.0f, 2.4f, 3},
	        {{"老鷹", "Eagle"}, 20.0f, 5.0f, 22.0f, 3.0f, 4},
	        {{"烏鴉", "Crow"}, 6.0f, 8.0f, 9.0f, 1.8f, 1},
	        {{"海鷗王", "Gull King"}, 36.0f, 6.0f, 14.0f, 5.5f, 1},
	        {{"螃蟹", "Crab"}, 4.0f, 2.2f, 6.0f, 3.0f, 1},
	        {{"章魚", "Octopus"}, 8.0f, 1.8f, 9.0f, 3.2f, 2},
	        {{"鯊魚", "Shark"}, 8.0f, 3.2f, 8.0f, 3.0f, 1},
	        {{"黏臉鸚鵡", "Face parrot"}, 2.0f, 11.0f, 3.0f, 1.3f, 1},
	        {{"盤旋禿鷹", "Circling vulture"}, 6.0f, 9.0f, 6.0f, 2.2f, 1}},
      win{"燈塔保住了，列車平安！", "The lighthouse stands. The train is safe!"},
      lose{"守不住了……", "We could not hold them..."} {
	beach.assign(BEACH_PEOPLE, PERSON_HEALTH);
	refill();
}

void Combat::readConfig(const std::string& storyText) {
	const Json file = Json::parse(storyText);
	if (!file.contains("combat")) {
		return;
	}
	const Json& block = file.at("combat");
	heroMax = block.value("heroHealth", heroMax);
	towerMax = block.value("towerHealth", towerMax);
	lastLevel = block.value("levels", lastLevel);
	const Json weaponList = block.value("weapons", Json::array());
	for (size_t i = 0; i < weaponList.size() && i < arsenal.size(); ++i) {
		arsenal[i] = readWeapon(weaponList.at(i), arsenal[i]);
	}
	const Json enemyList = block.value("enemies", Json::array());
	for (size_t i = 0; i < enemyList.size() && i < types.size(); ++i) {
		types[i] = readEnemy(enemyList.at(i), types[i]);
	}
	win = readText(block.value("win", Json::object()), win);
	lose = readText(block.value("lose", Json::object()), lose);
}

bool Combat::configure(const std::string& storyText) {
	try {
		readConfig(storyText);
	} catch (const Json::exception& error) {
		LOG_WARN(std::string("story.json combat block: ") + error.what());
		return false;
	}
	reset();
	return true;
}

void Combat::reset() {
	hero = heroMax;
	tower = towerMax;
	cooldown = 0.0f;
	streak = 0;
	events.clear();
	startLevel(1);
}

void Combat::startLevel(int number) {
	current = number;
	flock.clear();
	stage = CombatPhase::Rush;
	phaseTime = 0.0f;
	spawnWait = 2.0f;
	quota = 0;
	isBossWaiting = true;
	// The storm knocks out more circuits on later levels.
	// 關卡越後面，壞掉的電路越多。
	broken = 1 + number / 2;
	events.push_back({CombatEventKind::PowerCut, {}, {}, 0, 0.0f, false});
	// Everyone is back on the beach at the start of a level.
	// 每關開始時遊客都回到沙灘。
	beach.assign(BEACH_PEOPLE, PERSON_HEALTH);
	seaQuota = 0;
	seaWait = 4.0f;
	circleWait = 1.0f;
	hugWait = 10.0f;
	refill();
}

void Combat::refill() {
	loaded.clear();
	for (const Weapon& weapon : arsenal) {
		loaded.push_back(weapon.magazine);
	}
	reloading = 0.0f;
	spare.clear();
	for (const Weapon& weapon : arsenal) {
		spare.push_back(weapon.reserve);
	}
}

void Combat::resupply() {
	// The station also loads every gun, so you can shoot at once.
	// 彈藥站順便幫每把槍裝滿，拿到就能開火。
	refill();
}

int Combat::reserveAmmo() const {
	if (arsenal[held].reserve == 0) {
		return -1;
	}
	return spare[held];
}

bool Combat::reload() {
	const Weapon& weapon = arsenal[held];
	const bool isDry = weapon.reserve > 0 && spare[held] == 0;
	if (reloading > 0.0f || weapon.magazine == 0 || loaded[held] >= weapon.magazine || isDry) {
		return false;
	}
	reloading = weapon.reloadSeconds;
	events.push_back({CombatEventKind::Reload, {}, {}, held, 0.0f, false});
	return true;
}

void Combat::updateReload(float seconds) {
	if (reloading <= 0.0f) {
		return;
	}
	reloading = std::max(reloading - seconds, 0.0f);
	if (reloading == 0.0f) {
		int added = arsenal[held].magazine - loaded[held];
		if (arsenal[held].reserve > 0) {
			added = std::min(added, spare[held]);
			spare[held] -= added;
		}
		loaded[held] += added;
	}
}

int Combat::ammo() const {
	return loaded[held];
}

float Combat::reloadLeft() const {
	return reloading;
}

float Combat::random() {
	++seed;
	const float value = std::sin(static_cast<float>(seed) * 12.9898f) * 43758.5453f;
	return value - std::floor(value);
}

// Newer, stranger types appear as the levels go up; the boss is never random.
// 關卡越高，出現越多奇怪的種類；Boss 不會隨機出現。
int Combat::pickType() {
	std::vector<int> unlocked;
	for (size_t i = 0; i < types.size(); ++i) {
		const int type = static_cast<int>(i);
		const bool isFlier = type < BOSS_TYPE || type == CIRCLER_TYPE;
		if (isFlier && types[i].fromLevel <= current) {
			unlocked.push_back(static_cast<int>(i));
		}
	}
	if (unlocked.empty()) {
		return 0;
	}
	const int count = static_cast<int>(unlocked.size());
	return unlocked[std::min(static_cast<int>(random() * count), count - 1)];
}

void Combat::spawn(const Battlefield& field, bool isTowerHunter) {
	spawnType(field, isTowerHunter, pickType());
}

void Combat::spawnType(const Battlefield& field, bool isTowerHunter, int type) {
	const float angle = random() * 6.2831853f;
	const float distance = 26.0f + random() * 12.0f;
	const glm::vec3 around(std::cos(angle) * distance, 5.0f + random() * 12.0f,
	                       std::sin(angle) * distance);
	// Spawn around the player this one will chase.
	// 生在它要追的玩家附近。
	Enemy next{};
	next.id = nextId;
	glm::vec3 center = viewFor(next, field).hero;
	if (isTowerHunter) {
		center = field.tower;
	}
	const float health = types[type].health;
	// Huggers only ever want your face.
	// 黏臉怪只找你的臉。
	if (type == HUGGER_TYPE) {
		isTowerHunter = false;
		center = field.hero;
	}
	flock.push_back({nextId, type, center + around, health, random() * 3.0f, false, isTowerHunter,
	                 0.0f, health, -1});
	++nextId;
}

void Combat::spawnRegulars(float seconds, const Battlefield& field) {
	// Stop once the level's flock is out, or it could never be cleared.
	// 本關敵人出完就停，否則永遠清不完。
	const bool isArriving =
	    stage == CombatPhase::Rush || (stage == CombatPhase::Defend && quota > 0);
	if (!isArriving) {
		return;
	}
	int circling = 0;
	int hugging = 0;
	for (const Enemy& enemy : flock) {
		if (enemy.type == CIRCLER_TYPE && enemy.isTowerHunter) {
			++circling;
		}
		if (enemy.type == HUGGER_TYPE) {
			++hugging;
		}
	}
	circleWait -= seconds;
	if (circleWait <= 0.0f && circling < std::min(2 + current / 2, CIRCLE_MOST)) {
		spawnType(field, true, CIRCLER_TYPE);
		circleWait = CIRCLE_SECONDS;
	}
	hugWait -= seconds;
	if (hugWait <= 0.0f && hugging == 0 && types[HUGGER_TYPE].fromLevel <= current) {
		spawnType(field, false, HUGGER_TYPE);
		hugWait = HUG_SECONDS;
	}
}

void Combat::spawnBoss(const Battlefield& field) {
	const glm::vec3 spot = field.hero + glm::vec3(0.0f, 16.0f, -36.0f);
	const float health = types[BOSS_TYPE].health * (0.6f + 0.4f * current);
	// Its health bar shows from the start.
	// Boss 血條一出場就顯示。
	flock.push_back({nextId, BOSS_TYPE, spot, health, 0.0f, true, false, 0.0f, health, -1});
	++nextId;
	isBossWaiting = false;
	minionWait = BOSS_MINION_SECONDS;
	// A breath before the big fight.
	// 大戰前喘口氣。
	hero = std::min(hero + heroMax * 0.35f, heroMax);
	events.push_back({CombatEventKind::BossArrive, spot, spot, BOSS_TYPE, 0.0f, false});
}

int Combat::pickPerson() {
	std::vector<int> standing;
	for (size_t i = 0; i < beach.size(); ++i) {
		if (beach[i] > 0.0f) {
			standing.push_back(static_cast<int>(i));
		}
	}
	if (standing.empty()) {
		return -1;
	}
	const int count = static_cast<int>(standing.size());
	return standing[std::min(static_cast<int>(random() * count), count - 1)];
}

void Combat::spawnSeaCreature(const Battlefield& field) {
	const int victim = pickPerson();
	if (victim < 0) {
		return;
	}
	const bool isSwimmer = victim >= FIRST_SWIMMER;
	int type = CRAB_TYPE;
	if (isSwimmer) {
		type = SHARK_TYPE;
	} else if (types[OCTOPUS_TYPE].fromLevel <= current && random() < 0.4f) {
		type = OCTOPUS_TYPE;
	}
	// Surface straight out to sea from the chosen person.
	// 從目標外側的海面浮出。
	const glm::vec3 spot = beachSpot(field.tower, victim);
	const glm::vec3 outward =
	    glm::normalize(glm::vec3(spot.x - field.tower.x, 0.0f, spot.z - field.tower.z));
	float reach = SURFACE_RADIUS - BEACH_RADIUS;
	if (isSwimmer) {
		reach = SHARK_START - SWIM_RADIUS;
	}
	glm::vec3 start = spot + outward * reach;
	start.y = 0.0f;
	const float health = types[type].health;
	flock.push_back({nextId, type, start, health, 0.0f, false, false, 0.0f, health, victim});
	++nextId;
}

void Combat::moveSeaCreature(Enemy& creature, float seconds, const Battlefield& field) {
	const bool isShark = creature.type == SHARK_TYPE;
	if (creature.victim < 0 || beach[creature.victim] <= 0.0f) {
		creature.victim = -1;
		creature.windUp = 0.0f;
		// Sharks stay in the water; the others stay on land.
		// 鯊魚只咬游泳的，其餘只咬沙灘上的。
		for (int i = 0; i < BEACH_PEOPLE; ++i) {
			if (beach[i] > 0.0f && (i >= FIRST_SWIMMER) == isShark) {
				creature.victim = i;
			}
		}
	}
	if (creature.victim < 0) {
		return;
	}
	const EnemyType& type = types[creature.type];
	const glm::vec3 goal = beachSpot(field.tower, creature.victim);
	const glm::vec3 to = goal - creature.position;
	if (glm::length(to) > BITE_REACH) {
		creature.position += glm::normalize(to) * type.speed * seconds;
		return;
	}
	creature.windUp += seconds;
	if (creature.windUp >= ATTACK_WINDUP) {
		beach[creature.victim] = std::max(beach[creature.victim] - type.damage, 0.0f);
		events.push_back({CombatEventKind::PersonHit, goal, creature.position, creature.type,
		                  type.damage, false});
		creature.windUp = 0.0f;
	}
}

void Combat::moveBoss(Enemy& boss, float seconds, const Battlefield& field) {
	boss.position += field.heroMoved;
	const glm::vec3 offset = boss.position - field.hero;
	const float turn = BOSS_TURN * seconds;
	glm::vec3 flat(offset.x * std::cos(turn) - offset.z * std::sin(turn), 0.0f,
	               offset.x * std::sin(turn) + offset.z * std::cos(turn));
	float distance = glm::length(flat);
	if (distance > 0.001f) {
		const float closer =
		    std::max(distance - types[BOSS_TYPE].speed * seconds, BOSS_REACH * 0.9f);
		flat *= closer / distance;
		distance = closer;
	}
	float height = offset.y + (6.0f - offset.y) * std::min(seconds, 1.0f);
	height += std::sin(boss.age * 2.0f) * 3.0f * seconds;
	boss.position = field.hero + glm::vec3(flat.x, height, flat.z);

	// Negative wind-up is the rest after a blow.
	// 蓄力值為負代表出手後的喘息。
	if (distance > BOSS_REACH) {
		return;
	}
	boss.windUp += seconds;
	if (boss.windUp >= ATTACK_WINDUP) {
		const float damage = types[BOSS_TYPE].damage;
		hero = std::max(hero - damage, 0.0f);
		events.push_back(
		    {CombatEventKind::HeroHit, field.hero, boss.position, BOSS_TYPE, damage, false});
		boss.windUp = -BOSS_REST;
	}
}

void Combat::moveSkirmisher(Enemy& bird, float seconds, const Battlefield& field) {
	bird.position += field.heroMoved;
	const glm::vec3 to = field.hero - bird.position;
	const float distance = std::max(glm::length(to), 0.001f);
	const float speed = types[bird.type].speed * (1.0f + 0.08f * (current - 1));
	const glm::vec3 step = to / distance * speed * seconds;
	// Wind-up counts the wait; past the limit it swoops, hits and backs off.
	// 蓄力值計等待時間；到點俯衝、打一下、退開。
	bird.windUp += seconds;
	if (bird.windUp > SWOOP_AFTER) {
		bird.position += step * 1.5f;
		if (distance <= SWOOP_REACH) {
			strike(bird, false, field.hero, SWOOP_HURT);
			bird.windUp = -SWOOP_REST;
		}
		return;
	}
	if (distance > STAND_OFF + 1.0f) {
		// Still on the way: the countdown has not started.
		// 還在路上，先不倒數。
		bird.position += step;
		bird.windUp = std::min(bird.windUp, 0.0f);
	} else if (distance < STAND_OFF - 1.0f) {
		bird.position -= step;
	}
	// Drift sideways so it is a moving target rather than a wall in your face.
	// 橫向飄移，是移動靶而不是擋在臉前。
	const glm::vec3 side = glm::cross(to / distance, glm::vec3(0.0f, 1.0f, 0.0f));
	bird.position += side * std::cos(bird.age * 1.3f + bird.id) * 5.0f * seconds;
	const float height = field.hero.y + 3.0f - bird.position.y;
	bird.position.y += height * std::min(seconds, 1.0f);
}

void Combat::strike(const Enemy& enemy, bool isTower, const glm::vec3& spot, float strength) {
	const float damage = types[enemy.type].damage * strength;
	CombatEventKind kind = CombatEventKind::HeroHit;
	if (isTower) {
		kind = CombatEventKind::TowerHit;
		tower = std::max(tower - damage, 0.0f);
	} else {
		hero = std::max(hero - damage, 0.0f);
		streak = 0;
	}
	events.push_back({kind, spot, enemy.position, enemy.type, damage, false});
}

void Combat::moveHugger(Enemy& hugger, float seconds, const Battlefield& field) {
	hugger.position += field.heroMoved;
	const glm::vec3 face = field.hero + field.ahead * HUG_DISTANCE + glm::vec3(0.0f, 0.5f, 0.0f);
	const glm::vec3 to = face - hugger.position;
	const float distance = glm::length(to);
	if (distance > HUG_REACH) {
		hugger.position += to / distance * types[hugger.type].speed * seconds;
		return;
	}
	// Close enough: it clings and flutters in front of the eyes.
	// 貼上來了：在眼前撲騰。
	hugger.position += to * std::min(seconds * 8.0f, 1.0f);
	hugger.position.y += std::sin(hugger.age * 11.0f) * seconds;
	hugger.windUp += seconds;
	if (hugger.windUp >= HUG_BITE_SECONDS) {
		hugger.windUp = 0.0f;
		strike(hugger, false, field.hero);
	}
}

void Combat::moveCircler(Enemy& bird, float seconds, const Battlefield& field) {
	glm::vec3 centre = field.tower;
	float room = LIGHTHOUSE_RADIUS + HERO_REACH * 0.5f;
	if (!bird.isTowerHunter) {
		bird.position += field.heroMoved;
		centre = field.hero;
		room = SWOOP_REACH;
	}
	const glm::vec3 offset = bird.position - centre;
	const float speed = types[bird.type].speed;
	float distance = glm::length(glm::vec2(offset.x, offset.z));
	// Age counts the orbit, then the dive; a hit sends it round again.
	// 用年齡分盤旋與俯衝；命中後重新繞圈。
	if (bird.age > ORBIT_SECONDS) {
		if (distance <= room && std::abs(offset.y) < HERO_REACH) {
			strike(bird, bird.isTowerHunter, centre);
			bird.age = 0.0f;
			return;
		}
		bird.position -= glm::normalize(offset) * speed * seconds;
		return;
	}
	const float turn = ORBIT_TURN * seconds;
	glm::vec2 flat(offset.x * std::cos(turn) - offset.z * std::sin(turn),
	               offset.x * std::sin(turn) + offset.z * std::cos(turn));
	if (distance > 0.001f) {
		float wanted = std::max(distance - speed * seconds, ORBIT_RADIUS);
		if (distance < ORBIT_RADIUS) {
			wanted = std::min(distance + speed * seconds, ORBIT_RADIUS);
		}
		flat *= wanted / distance;
	}
	const float height = offset.y + (6.0f - offset.y) * std::min(seconds, 1.0f);
	bird.position = centre + glm::vec3(flat.x, height, flat.y);
	// Still far away means the circle has not started yet.
	// 還很遠就先不開始倒數。
	if (distance > ORBIT_RADIUS + 3.0f) {
		bird.age = std::min(bird.age, 0.5f);
	}
}

void Combat::spawnEnemies(float seconds, const Battlefield& field) {
	if (stage == CombatPhase::Defend && quota == 0 && isBossWaiting) {
		spawnBoss(field);
	}
	// While the boss lives it keeps calling helpers.
	// Boss 還活著時會不斷叫幫手。
	for (const Enemy& enemy : flock) {
		if (enemy.type == BOSS_TYPE) {
			minionWait -= seconds;
		}
	}
	if (stage == CombatPhase::Defend && !isBossWaiting && minionWait <= 0.0f) {
		minionWait = BOSS_MINION_SECONDS;
		spawn(field, false);
	}
	seaWait -= seconds;
	if (stage == CombatPhase::Defend && seaQuota > 0 && seaWait <= 0.0f) {
		spawnSeaCreature(field);
		--seaQuota;
		seaWait = SEA_SPAWN_SECONDS;
	}
	spawnRegulars(seconds, field);
	spawnWait -= seconds;
	if (spawnWait > 0.0f) {
		return;
	}
	if (stage == CombatPhase::Rush) {
		if (flock.size() < 6) {
			spawn(field, false);
		}
		spawnWait = 1.8f - 0.2f * current;
		return;
	}
	if (stage == CombatPhase::Defend && quota > 0) {
		spawn(field, random() < 0.4f);
		--quota;
		spawnWait = std::max(1.5f - 0.15f * current, 0.7f);
	}
}

void Combat::advancePhase(float seconds, const Battlefield& field) {
	phaseTime += seconds;
	if (stage == CombatPhase::Rush) {
		glm::vec3 away = field.hero - field.tower;
		away.y = 0.0f;
		const bool isNear = glm::length(away) < DEFEND_DISTANCE;
		if ((isNear && phaseTime > RUSH_MIN_SECONDS) || phaseTime > RUSH_MAX_SECONDS) {
			stage = CombatPhase::Defend;
			quota = 8 + 3 * current;
			seaQuota = 2 + current;
			phaseTime = 0.0f;
		}
		return;
	}
	const bool isAllSpawned = quota == 0 && seaQuota == 0 && !isBossWaiting && broken == 0;
	if (stage == CombatPhase::Defend && isAllSpawned && flock.empty()) {
		stage = CombatPhase::Cleared;
		phaseTime = 0.0f;
		if (current >= lastLevel) {
			stage = CombatPhase::Won;
		}
		return;
	}
	if (stage == CombatPhase::Cleared && phaseTime > CLEARED_SECONDS) {
		// A short breather restores some health.
		// 過關休息，回復部分血量。
		hero = std::min(hero + heroMax * 0.6f, heroMax);
		tower = std::min(tower + towerMax * 0.6f, towerMax);
		startLevel(current + 1);
	}
}

int Combat::targetSeat(const Enemy& enemy, const Battlefield& field) {
	return enemy.id % (static_cast<int>(field.friends.size()) + 1);
}

Battlefield Combat::viewFor(const Enemy& enemy, const Battlefield& field) {
	Battlefield view = field;
	const int seat = targetSeat(enemy, field);
	if (seat > 0) {
		view.hero = field.friends[seat - 1].hero;
		view.heroMoved = field.friends[seat - 1].moved;
		view.ahead = field.friends[seat - 1].ahead;
	}
	return view;
}

void Combat::moveEnemies(float seconds, const Battlefield& shared) {
	std::vector<Enemy> alive;
	for (Enemy& enemy : flock) {
		const size_t before = events.size();
		const int seat = targetSeat(enemy, shared);
		const EnemyType& type = types[enemy.type];
		const Battlefield field = viewFor(enemy, shared);
		enemy.age += seconds;
		if (isSeaType(enemy.type)) {
			moveSeaCreature(enemy, seconds, field);
			alive.push_back(enemy);
			tagHurt(before, seat);
			continue;
		}
		if (enemy.type == BOSS_TYPE) {
			moveBoss(enemy, seconds, field);
			alive.push_back(enemy);
			tagHurt(before, seat);
			continue;
		}
		if (enemy.type == HUGGER_TYPE) {
			moveHugger(enemy, seconds, field);
			alive.push_back(enemy);
			tagHurt(before, seat);
			continue;
		}
		if (enemy.type == CIRCLER_TYPE) {
			moveCircler(enemy, seconds, field);
			keepOutOfTower(enemy);
			alive.push_back(enemy);
			tagHurt(before, seat);
			continue;
		}
		if (!enemy.isTowerHunter && enemy.id % DIVER_EVERY != 0) {
			moveSkirmisher(enemy, seconds, field);
			keepOutOfTower(enemy);
			alive.push_back(enemy);
			tagHurt(before, seat);
			continue;
		}
		glm::vec3 goal = field.tower;
		float reach = TOWER_REACH;
		if (!enemy.isTowerHunter) {
			// Train hunters ride along with the train while closing in.
			// 追列車的敵人一邊跟著列車移動一邊逼近。
			enemy.position += field.heroMoved;
			goal = field.hero;
			reach = HERO_REACH;
		}
		const glm::vec3 toGoal = goal - enemy.position;
		bool isThere = glm::length(toGoal) < reach;
		if (enemy.isTowerHunter) {
			// Tower hunters strike the wall, not the middle of the tower.
			// 攻塔的敵人打在塔壁上，不是塔心。
			const float wall = LIGHTHOUSE_RADIUS + type.radius * 0.5f + TOWER_REACH;
			const bool isAgainst = glm::length(glm::vec2(toGoal.x, toGoal.z)) < wall;
			isThere = isAgainst && std::abs(toGoal.y) < 4.0f;
		}
		if (isThere) {
			enemy.windUp += seconds;
			if (enemy.windUp < ATTACK_WINDUP) {
				alive.push_back(enemy);
				tagHurt(before, seat);
				continue;
			}
			CombatEventKind kind = CombatEventKind::HeroHit;
			if (enemy.isTowerHunter) {
				kind = CombatEventKind::TowerHit;
				tower = std::max(tower - type.damage, 0.0f);
			} else {
				hero = std::max(hero - type.damage, 0.0f);
				streak = 0;
			}
			events.push_back({kind, goal, enemy.position, enemy.type, type.damage, false});
			tagHurt(before, seat);
			continue;
		}
		const float speed = type.speed * (1.0f + 0.08f * (current - 1));
		enemy.position += glm::normalize(toGoal) * speed * seconds;
		enemy.position.y += std::sin(enemy.age * 3.0f) * 1.6f * seconds;
		if (enemy.type == CROW_TYPE) {
			// Crows swerve from side to side.
			// 烏鴉左右蛇行。
			const glm::vec3 side = glm::cross(glm::normalize(toGoal), glm::vec3(0.0f, 1.0f, 0.0f));
			enemy.position += side * std::cos(enemy.age * 2.6f) * 11.0f * seconds;
		}
		keepOutOfTower(enemy);
		alive.push_back(enemy);
		tagHurt(before, seat);
	}
	flock = alive;
}

void Combat::tagHurt(size_t from, int seat) {
	for (size_t i = from; i < events.size(); ++i) {
		if (events[i].kind == CombatEventKind::HeroHit) {
			events[i].seat = seat;
		}
	}
}

void Combat::update(float seconds, const Battlefield& field) {
	cooldown = std::max(cooldown - seconds, 0.0f);
	updateReload(seconds);
	streakTime -= seconds;
	if (streakTime <= 0.0f) {
		streak = 0;
	}
	if (stage == CombatPhase::Won || stage == CombatPhase::Lost) {
		return;
	}
	advancePhase(seconds, field);
	if (broken > 0 && stage == CombatPhase::Defend) {
		tower = std::max(tower - POWER_DRAIN * seconds, 0.0f);
	}
	spawnEnemies(seconds, field);
	moveEnemies(seconds, field);
	if (hero <= 0.0f || tower <= 0.0f || peopleLeft() == 0) {
		stage = CombatPhase::Lost;
	}
}

// Nearest enemy crossed by the ray; the upper part of a body is the head.
// 射線碰到的最近敵人；身體上半部算頭部。
int Combat::pickTarget(const glm::vec3& origin, const glm::vec3& ray, float& distance,
                       bool& isCritical) const {
	int target = -1;
	for (size_t i = 0; i < flock.size(); ++i) {
		const float radius = types[flock[i].type].radius;
		const float along = glm::dot(flock[i].position - origin, ray);
		const glm::vec3 offset = origin + ray * along - flock[i].position;
		if (along > 0.0f && along < distance && glm::length(offset) < radius) {
			distance = along;
			target = static_cast<int>(i);
			isCritical = offset.y > radius * 0.35f;
		}
	}
	return target;
}

void Combat::damageEnemy(size_t index, float damage, const glm::vec3& spot, bool isCritical) {
	Enemy& enemy = flock[index];
	enemy.isHurt = true;
	enemy.health -= damage;
	CombatEventKind kind = CombatEventKind::Hit;
	if (enemy.health <= 0.0f) {
		kind = CombatEventKind::Kill;
	}
	events.push_back({kind, spot, enemy.position, enemy.type, damage, isCritical});
	if (kind == CombatEventKind::Kill) {
		flock.erase(flock.begin() + static_cast<std::ptrdiff_t>(index));
		addCombo(1);
	}
}

void Combat::resolveShot(int index, const glm::vec3& origin, const glm::vec3& ray) {
	const Weapon& weapon = arsenal[index];
	float distance = weapon.range;
	bool isCritical = false;
	int target = pickTarget(origin, ray, distance, isCritical);
	if (weapon.isMelee) {
		// A swing also catches anything close in front.
		// 揮鏟也會打到正前方貼近的敵人。
		for (size_t i = 0; i < flock.size(); ++i) {
			const glm::vec3 to = flock[i].position - origin;
			const bool isInFront = glm::dot(glm::normalize(to), ray) > MELEE_CONE;
			if (target < 0 && isInFront && glm::length(to) < weapon.range) {
				target = static_cast<int>(i);
				distance = glm::length(to);
			}
		}
	}
	// The tower is solid: nothing behind it can be hit.
	// 燈塔是實體：塔後面的打不到。
	const float wall = lighthouseDistance(origin, ray, distance);
	if (wall < distance) {
		distance = wall;
		target = -1;
	}
	const glm::vec3 spot = origin + ray * distance;
	events.push_back({CombatEventKind::Shot, spot, origin, index, 0.0f, false});
	// Guests leave the damage to the host.
	// 朋友端不算傷害，交給房主。
	if (target >= 0 && !isMirror) {
		float damage = weapon.damage;
		if (isCritical) {
			damage *= CRITICAL_BONUS;
		}
		damageEnemy(static_cast<size_t>(target), damage, spot, isCritical);
	}
}

void Combat::remoteShot(int weapon, const glm::vec3& origin, const glm::vec3& direction) {
	if (stage != CombatPhase::Won && stage != CombatPhase::Lost) {
		resolveShot(weapon, origin, direction);
	}
}

void Combat::updateMirror(float seconds) {
	cooldown = std::max(cooldown - seconds, 0.0f);
	updateReload(seconds);
	for (Enemy& enemy : flock) {
		enemy.age += seconds;
	}
}

bool Combat::fire(const glm::vec3& origin, const glm::vec3& direction) {
	const bool isOver = stage == CombatPhase::Won || stage == CombatPhase::Lost;
	if (cooldown > 0.0f || reloading > 0.0f || isOver || glm::length(direction) < 0.001f) {
		return false;
	}
	const Weapon& weapon = arsenal[held];
	if (weapon.magazine > 0 && loaded[held] == 0) {
		// An empty gun swaps to the pistol while it has rounds, or when no spares are left.
		// 打光時若手槍有子彈、或已沒有備彈，就直接換手槍。
		const bool isDry = weapon.reserve > 0 && spare[held] == 0;
		if (held != 0 && (loaded[0] > 0 || isDry)) {
			selectWeapon(0);
			return false;
		}
		reload();
		return false;
	}
	cooldown = weapon.interval;
	resolveShot(held, origin, glm::normalize(direction));
	// The last round starts the reload by itself.
	// 打完最後一發自動換彈。
	if (weapon.magazine > 0 && --loaded[held] == 0) {
		reload();
	}
	return true;
}

void Combat::selectWeapon(int index) {
	const int count = static_cast<int>(arsenal.size());
	const int wanted = (index % count + count) % count;
	// Switching weapons cancels a reload.
	// 換武器會取消換彈。
	if (wanted != held) {
		reloading = 0.0f;
		previousHeld = held;
	}
	held = wanted;
}

int Combat::lastWeapon() const {
	return previousHeld;
}

std::vector<CombatEvent> Combat::takeEvents() {
	std::vector<CombatEvent> taken;
	taken.swap(events);
	return taken;
}

const std::vector<Enemy>& Combat::enemies() const {
	return flock;
}

const std::vector<Weapon>& Combat::weapons() const {
	return arsenal;
}

const std::vector<EnemyType>& Combat::enemyTypes() const {
	return types;
}

void Combat::addCombo(int amount) {
	const int before = streak;
	streak += amount;
	streakTime = COMBO_SECONDS;
	if (streak / COMBO_CHEER_EVERY == before / COMBO_CHEER_EVERY) {
		return;
	}
	events.push_back({CombatEventKind::Combo, {}, {}, streak, 0.0f, false});
}

int Combat::faults() const {
	return broken;
}

int Combat::combo() const {
	return streak;
}

void Combat::addRailEvent(CombatEventKind kind, const glm::vec3& spot, int seat) {
	events.push_back({kind, spot, spot, 0, 0.0f, false, seat});
	if (kind == CombatEventKind::Repair) {
		broken = std::max(broken - 1, 0);
		tower = std::min(tower + REPAIR_HEAL, towerMax);
		hero = std::min(hero + REPAIR_HERO_HEAL, heroMax);
		addCombo(5);
	} else if (kind == CombatEventKind::JumpGood) {
		addCombo(3);
	} else if (kind == CombatEventKind::Ducked) {
		addCombo(3);
	} else if (kind == CombatEventKind::JumpMiss) {
		streak = 0;
		hero = std::max(hero - MISS_DAMAGE, 0.0f);
	}
}

const std::vector<float>& Combat::people() const {
	return beach;
}

int Combat::peopleLeft() const {
	int standing = 0;
	for (const float health : beach) {
		if (health > 0.0f) {
			++standing;
		}
	}
	return standing;
}

int Combat::weaponIndex() const {
	return held;
}

CombatPhase Combat::phase() const {
	return stage;
}

int Combat::level() const {
	return current;
}

int Combat::levelCount() const {
	return lastLevel;
}

int Combat::remaining() const {
	return quota + seaQuota + static_cast<int>(flock.size());
}

float Combat::heroHealth() const {
	return hero;
}

float Combat::heroMaxHealth() const {
	return heroMax;
}

float Combat::towerHealth() const {
	return tower;
}

float Combat::towerMaxHealth() const {
	return towerMax;
}

const CombatText& Combat::winText() const {
	return win;
}

const CombatText& Combat::loseText() const {
	return lose;
}

}  // namespace core
