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
constexpr float TOWER_REACH = 3.5f;
constexpr float CRITICAL_BONUS = 2.0f;
constexpr float MELEE_CONE = 0.55f;
// The boss keeps this distance and rests between blows.
// Boss 保持的距離，以及兩次出手間的喘息。
constexpr float BOSS_REACH = 24.0f;
constexpr float BOSS_REST = 4.0f;
constexpr float BOSS_TURN = 0.35f;
constexpr float BOSS_MINION_SECONDS = 10.0f;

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

// Order matters: the models in the renderer follow the same order.
// 順序固定：renderer 的模型依同樣順序。
Combat::Combat()
    : arsenal{{{"手槍", "Pistol"}, 2.0f, 0.28f, 160.0f, false, false, 12, 1.1f},
	          {{"狙擊槍", "Sniper"}, 8.0f, 1.1f, 320.0f, false, false, 5, 2.2f},
	          {{"步槍", "Rifle"}, 1.0f, 0.1f, 160.0f, true, false, 30, 1.8f},
	          {{"鐵鏟", "Shovel"}, 6.0f, 0.55f, 6.0f, false, true, 0, 0.0f}},
      types{{{"呆海鷗", "Derp gull"}, 4.0f, 7.0f, 8.0f, 1.9f, 1},
	        {{"飛魚", "Flying fish"}, 2.0f, 12.0f, 5.0f, 1.4f, 2},
	        {{"水母氣球", "Jelly balloon"}, 10.0f, 4.0f, 15.0f, 2.6f, 3},
	        {{"怪飛碟", "Odd saucer"}, 20.0f, 5.0f, 22.0f, 3.2f, 4},
	        {{"氣鼓河豚", "Puffed blowfish"}, 6.0f, 8.0f, 9.0f, 1.8f, 1},
	        {{"海鷗王", "Gull King"}, 36.0f, 6.0f, 14.0f, 5.5f, 1}},
      win{"燈塔保住了，列車平安！", "The lighthouse stands. The train is safe!"},
      lose{"守不住了……", "We could not hold them..."} {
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
	refill();
}

void Combat::refill() {
	loaded.clear();
	for (const Weapon& weapon : arsenal) {
		loaded.push_back(weapon.magazine);
	}
	reloading = 0.0f;
}

bool Combat::reload() {
	const Weapon& weapon = arsenal[held];
	if (reloading > 0.0f || weapon.magazine == 0 || loaded[held] >= weapon.magazine) {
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
		loaded[held] = arsenal[held].magazine;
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
		if (static_cast<int>(i) != BOSS_TYPE && types[i].fromLevel <= current) {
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
	const float angle = random() * 6.2831853f;
	const float distance = 26.0f + random() * 12.0f;
	const glm::vec3 around(std::cos(angle) * distance, 5.0f + random() * 12.0f,
	                       std::sin(angle) * distance);
	glm::vec3 center = field.hero;
	if (isTowerHunter) {
		center = field.tower;
	}
	const int type = pickType();
	const float health = types[type].health;
	flock.push_back({nextId, type, center + around, health, random() * 3.0f, false, isTowerHunter,
	                 0.0f, health});
	++nextId;
}

void Combat::spawnBoss(const Battlefield& field) {
	const glm::vec3 spot = field.hero + glm::vec3(0.0f, 16.0f, -36.0f);
	const float health = types[BOSS_TYPE].health * (0.6f + 0.4f * current);
	// Its health bar shows from the start.
	// Boss 血條一出場就顯示。
	flock.push_back({nextId, BOSS_TYPE, spot, health, 0.0f, true, false, 0.0f, health});
	++nextId;
	isBossWaiting = false;
	minionWait = BOSS_MINION_SECONDS;
	// A breath before the big fight.
	// 大戰前喘口氣。
	hero = std::min(hero + heroMax * 0.35f, heroMax);
	events.push_back({CombatEventKind::BossArrive, spot, spot, BOSS_TYPE, 0.0f, false});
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
	spawnWait -= seconds;
	if (spawnWait > 0.0f) {
		return;
	}
	if (stage == CombatPhase::Rush) {
		if (flock.size() < 3) {
			spawn(field, false);
		}
		spawnWait = 3.0f - 0.3f * current;
		return;
	}
	if (stage == CombatPhase::Defend && quota > 0) {
		spawn(field, random() < 0.65f);
		--quota;
		spawnWait = std::max(2.4f - 0.25f * current, 1.2f);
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
			quota = 4 + 3 * current;
			phaseTime = 0.0f;
		}
		return;
	}
	if (stage == CombatPhase::Defend && quota == 0 && !isBossWaiting && flock.empty()) {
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
		hero = std::min(hero + heroMax * 0.3f, heroMax);
		tower = std::min(tower + towerMax * 0.2f, towerMax);
		startLevel(current + 1);
	}
}

void Combat::moveEnemies(float seconds, const Battlefield& field) {
	std::vector<Enemy> alive;
	for (Enemy& enemy : flock) {
		const EnemyType& type = types[enemy.type];
		enemy.age += seconds;
		if (enemy.type == BOSS_TYPE) {
			moveBoss(enemy, seconds, field);
			alive.push_back(enemy);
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
		if (glm::length(toGoal) < reach) {
			enemy.windUp += seconds;
			if (enemy.windUp < ATTACK_WINDUP) {
				alive.push_back(enemy);
				continue;
			}
			CombatEventKind kind = CombatEventKind::HeroHit;
			if (enemy.isTowerHunter) {
				kind = CombatEventKind::TowerHit;
				tower = std::max(tower - type.damage, 0.0f);
			} else {
				hero = std::max(hero - type.damage, 0.0f);
			}
			events.push_back({kind, goal, enemy.position, enemy.type, type.damage, false});
			continue;
		}
		const float speed = type.speed * (1.0f + 0.08f * (current - 1));
		enemy.position += glm::normalize(toGoal) * speed * seconds;
		enemy.position.y += std::sin(enemy.age * 3.0f) * 1.6f * seconds;
		if (enemy.type == PUFFER_TYPE) {
			// Blowfish swerve from side to side.
			// 河豚左右蛇行。
			const glm::vec3 side = glm::cross(glm::normalize(toGoal), glm::vec3(0.0f, 1.0f, 0.0f));
			enemy.position += side * std::cos(enemy.age * 2.6f) * 11.0f * seconds;
		}
		alive.push_back(enemy);
	}
	flock = alive;
}

void Combat::update(float seconds, const Battlefield& field) {
	cooldown = std::max(cooldown - seconds, 0.0f);
	updateReload(seconds);
	if (stage == CombatPhase::Won || stage == CombatPhase::Lost) {
		return;
	}
	advancePhase(seconds, field);
	spawnEnemies(seconds, field);
	moveEnemies(seconds, field);
	if (hero <= 0.0f || tower <= 0.0f) {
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
	}
}

bool Combat::fire(const glm::vec3& origin, const glm::vec3& direction) {
	const bool isOver = stage == CombatPhase::Won || stage == CombatPhase::Lost;
	if (cooldown > 0.0f || reloading > 0.0f || isOver || glm::length(direction) < 0.001f) {
		return false;
	}
	const Weapon& weapon = arsenal[held];
	if (weapon.magazine > 0 && loaded[held] == 0) {
		reload();
		return false;
	}
	cooldown = weapon.interval;
	const glm::vec3 ray = glm::normalize(direction);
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
	const glm::vec3 spot = origin + ray * distance;
	events.push_back({CombatEventKind::Shot, spot, origin, held, 0.0f, false});
	if (target >= 0) {
		float damage = weapon.damage;
		if (isCritical) {
			damage *= CRITICAL_BONUS;
		}
		damageEnemy(static_cast<size_t>(target), damage, spot, isCritical);
	}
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
	}
	held = wanted;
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
	return quota + static_cast<int>(flock.size());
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
