// c++17 + glm 1.0.3 + nlohmann/json 3.12.0
// Shooting mode: levels of strange fliers that attack the train and the lighthouse.
// 射擊模式：一關關的怪飛行物，攻擊列車與燈塔。
#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace core {

struct CombatText {
	std::string chinese;
	std::string english;
};

struct Weapon {
	CombatText name;
	float damage;
	float interval;
	float range;
	bool isAutomatic;
	bool isMelee;
};

struct EnemyType {
	CombatText name;
	float health;
	float speed;
	float damage;
	float radius;
	int fromLevel;
};

struct Enemy {
	int id;
	int type;
	glm::vec3 position;
	float health;
	float age;
	bool isHurt;
	bool isTowerHunter;
};

enum class CombatEventKind { Shot, Hit, Kill, HeroHit, TowerHit };

// Something that just happened, for effects and on-screen text.
// 剛發生的事，供特效與畫面文字使用。
struct CombatEvent {
	CombatEventKind kind;
	glm::vec3 position;
	glm::vec3 from;
	int type;
	float damage;
	bool isCritical;
};

// Rush: fast ride. Defend: crawl past the lighthouse and fight the wave.
// Rush：高速衝刺。Defend：慢速繞燈塔打一波。
enum class CombatPhase { Rush, Defend, Cleared, Won, Lost };

// Where things are this frame.
// 本幀各物件的位置。
struct Battlefield {
	glm::vec3 hero;
	glm::vec3 heroMoved;
	glm::vec3 tower;
};

class Combat {
public:
	Combat();

	// Read the "combat" block of story.json; missing values keep their defaults.
	// 讀取 story.json 的 "combat" 區塊；缺少的值沿用預設。
	bool configure(const std::string& storyText);

	// Start again from level 1.
	// 從第 1 關重新開始。
	void reset();

	void update(float seconds, const Battlefield& field);

	// Use the current weapon along a ray; false while cooling down.
	// 沿射線使用目前武器；冷卻中回傳 false。
	bool fire(const glm::vec3& origin, const glm::vec3& direction);

	void selectWeapon(int index);

	// Hand over the events since the last call.
	// 交出上次呼叫後發生的事件。
	std::vector<CombatEvent> takeEvents();

	const std::vector<Enemy>& enemies() const;
	const std::vector<Weapon>& weapons() const;
	const std::vector<EnemyType>& enemyTypes() const;
	int weaponIndex() const;
	CombatPhase phase() const;
	int level() const;
	int levelCount() const;
	int remaining() const;
	float heroHealth() const;
	float heroMaxHealth() const;
	float towerHealth() const;
	float towerMaxHealth() const;
	const CombatText& winText() const;
	const CombatText& loseText() const;

private:
	void readConfig(const std::string& storyText);
	void startLevel(int number);
	void advancePhase(float seconds, const Battlefield& field);
	void spawnEnemies(float seconds, const Battlefield& field);
	void spawn(const Battlefield& field, bool isTowerHunter);
	void moveEnemies(float seconds, const Battlefield& field);
	void damageEnemy(size_t index, float damage, const glm::vec3& spot, bool isCritical);
	int pickTarget(const glm::vec3& origin, const glm::vec3& ray, float& distance,
	               bool& isCritical) const;
	int pickType();

	// Repeatable random number in [0, 1).
	// 可重現的亂數，介於 [0, 1)。
	float random();

	std::vector<Weapon> arsenal;
	std::vector<EnemyType> types;
	std::vector<Enemy> flock;
	std::vector<CombatEvent> events;
	CombatText win;
	CombatText lose;
	CombatPhase stage = CombatPhase::Rush;
	float heroMax = 100.0f;
	float towerMax = 200.0f;
	float hero = 100.0f;
	float tower = 200.0f;
	float spawnWait = 2.0f;
	float phaseTime = 0.0f;
	float cooldown = 0.0f;
	int lastLevel = 5;
	int current = 1;
	int quota = 0;
	int held = 0;
	int nextId = 0;
	int seed = 0;
};

}  // namespace core
