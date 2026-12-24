// c++17 + glm 1.0.3 + nlohmann/json 3.12.0
// Shooting mode: seagulls dive at the train and the hero throws light orbs.
// 射擊模式：海鷗撲向列車，主角丟出光彈。
#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace core {

// Offsets are in the hero's local axes (x right, y up, z forward), so the flock
// turns with the train and stays in front.
// 位置用主角的局部座標（x 右、y 上、z 前），鳥群隨列車轉向，保持在前方。
struct Gull {
	int id;
	glm::vec3 offset;
	float health;
	float age;
	bool isLeaving;
	bool isHurt;
};

struct Shot {
	glm::vec3 offset;
	glm::vec3 direction;
	int target;
	float life;
};

struct CombatText {
	std::string chinese;
	std::string english;
};

class Combat {
public:
	// Read the "combat" block of story.json; missing values keep their defaults.
	// 讀取 story.json 的 "combat" 區塊；缺少的值沿用預設。
	bool configure(const std::string& storyText);

	// Start a new fight.
	// 開始新的一局。
	void reset();

	// Move gulls and orbs by one frame.
	// 移動海鷗與光彈一幀。
	void update(float seconds);

	// Throw an orb along a ray given relative to the hero; false while cooling down.
	// 沿相對主角的射線丟光彈；冷卻中回傳 false。
	bool shoot(const glm::vec3& rayOrigin, const glm::vec3& rayDirection);

	const std::vector<Gull>& gulls() const;
	const std::vector<Shot>& shots() const;
	float heroHealth() const;
	float heroMaxHealth() const;
	float gullMaxHealth() const;
	bool isHeroHurt() const;
	int repelled() const;
	int goal() const;
	bool isWon() const;
	bool isLost() const;
	const CombatText& winText() const;
	const CombatText& loseText() const;

private:
	void spawn();
	void moveGulls(float seconds);
	void moveShots(float seconds);
	Gull* findGull(int id);

	// Repeatable random number in [0, 1).
	// 可重現的亂數，介於 [0, 1)。
	float random();

	std::vector<Gull> flock;
	std::vector<Shot> orbs;
	CombatText win{"海鷗回家了", "The gulls flew home"};
	CombatText lose{"被啄得站不住了", "Too many pecks"};
	float maxHealth = 100.0f;
	float peckDamage = 10.0f;
	float gullHealth = 3.0f;
	int gullsToWin = 15;
	float health = 100.0f;
	float spawnWait = 1.0f;
	float cooldown = 0.0f;
	int chased = 0;
	int nextId = 0;
	int seed = 0;
};

}  // namespace core
