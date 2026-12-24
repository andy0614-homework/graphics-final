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
	// Rounds per magazine; 0 never needs reloading.
	// 彈匣容量；0 代表不用換彈。
	int magazine;
	float reloadSeconds;
	// Spare rounds beyond the magazine; 0 means they never run out.
	// 彈匣以外的備彈；0 代表無限。
	int reserve = 0;
};

struct EnemyType {
	CombatText name;
	float health;
	float speed;
	float damage;
	float radius;
	int fromLevel;
};

// Fixed places in the enemy type list.
// 敵人種類清單中的固定位置。
// Types before the boss are birds; types after it crawl out of the sea.
// Boss 之前的種類是鳥；之後的從海裡爬上岸。
constexpr int CROW_TYPE = 4;
constexpr int BOSS_TYPE = 5;
constexpr int CRAB_TYPE = 6;
constexpr int OCTOPUS_TYPE = 7;
constexpr int SHARK_TYPE = 8;
// Clings in front of your face; only swatting it gets your view back.
// 黏在臉前面，打掉才看得清楚。
constexpr int HUGGER_TYPE = 9;
// Circles around and dives now and then.
// 繞圈盤旋，不時俯衝。
constexpr int CIRCLER_TYPE = 10;

// The lighthouse stands here and blocks both bullets and enemies.
// 燈塔的位置；子彈與敵人都穿不過去。
constexpr float LIGHTHOUSE_X = -4.0f;
constexpr float LIGHTHOUSE_Z = -34.0f;
constexpr float LIGHTHOUSE_RADIUS = 3.3f;
constexpr float LIGHTHOUSE_TOP = 29.0f;

// How far a ray travels before it meets the tower; reach when it misses.
// 射線碰到燈塔前走多遠；沒碰到回傳 reach。
float lighthouseDistance(const glm::vec3& origin, const glm::vec3& ray, float reach);

// People on the lighthouse beach.
// 燈塔沙灘上的遊客。
constexpr int BEACH_PEOPLE = 6;
// The first ones lie on the sand, the rest are swimming.
// 前幾位躺在沙灘，其餘在海裡游泳。
constexpr int FIRST_SWIMMER = 3;
constexpr float PERSON_HEALTH = 45.0f;

// Where one of them lies, given the lighthouse target point.
// 依燈塔目標點算出某位遊客的位置。
glm::vec3 beachSpot(const glm::vec3& tower, int index);

struct Enemy {
	int id;
	int type;
	glm::vec3 position;
	float health;
	float age;
	bool isHurt;
	bool isTowerHunter;
	// Seconds spent winding up beside the target.
	// 貼近目標後的蓄力秒數。
	float windUp;
	float fullHealth;
	// Which beach person a sea creature is after; -1 for birds.
	// 海中生物盯上的遊客；鳥類為 -1。
	int victim;
};

enum class CombatEventKind {
	Shot,
	Hit,
	Kill,
	HeroHit,
	TowerHit,
	Reload,
	BossArrive,
	PersonHit,
	Explosion,
	Jump,
	JumpGood,
	JumpMiss,
	Combo,
	Beam,
	Ducked,
	ForkAhead,
	Repair,
	PowerCut,
	RepairMissed,
	Supply
};

// Something that just happened, for effects and on-screen text.
// 剛發生的事，供特效與畫面文字使用。
struct CombatEvent {
	CombatEventKind kind;
	glm::vec3 position;
	glm::vec3 from;
	int type;
	float damage;
	bool isCritical;
	// The one player it concerns; -1 for everyone.
	// 只跟某位玩家有關時填座號；-1 代表所有人。
	int seat = -1;
};

// Another player's car, for the enemies to chase.
// 其他玩家的車，供敵人追擊。
struct Rider {
	glm::vec3 hero;
	glm::vec3 moved;
	glm::vec3 ahead;
};

// Rush: fast ride. Defend: crawl past the lighthouse and fight the wave.
// Rush：高速衝刺。Defend：慢速繞燈塔打一波。
// Time to swat an enemy before its blow lands.
// 敵人出手前可以打掉它的時間。
constexpr float ATTACK_WINDUP = 3.0f;

enum class CombatPhase { Rush, Defend, Cleared, Won, Lost };

// Where things are this frame.
// 本幀各物件的位置。
struct Battlefield {
	glm::vec3 hero;
	glm::vec3 heroMoved;
	glm::vec3 tower;
	// The way the hero faces.
	// 主角面向的方向。
	glm::vec3 ahead{0.0f, 0.0f, 1.0f};
	// Seats 1 and up; empty when playing alone.
	// 1 號座以後的玩家；單人時為空。
	std::vector<Rider> friends;
};

class Combat {
public:
	friend class Game;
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
	// A friend's shot: no ammo or cooldown here, they track their own.
	// 朋友的射擊：彈藥與冷卻由對方自己管。
	void remoteShot(int weapon, const glm::vec3& origin, const glm::vec3& direction);

	// Start changing the magazine; false when there is no need.
	// 開始換彈匣；不需要時回傳 false。
	bool reload();
	int ammo() const;
	// Spare rounds of the held weapon; negative when unlimited.
	// 手上武器的備彈；無限時為負值。
	int reserveAmmo() const;
	// Take an ammunition box: every weapon gets its spare rounds back.
	// 拿到彈藥箱：所有武器備彈補滿。
	void resupply();
	// Seconds left of the current reload, 0 when ready.
	// 換彈剩餘秒數，可射擊時為 0。
	float reloadLeft() const;

	// Hand over the events since the last call.
	// 交出上次呼叫後發生的事件。
	std::vector<CombatEvent> takeEvents();

	const std::vector<Enemy>& enemies() const;
	// Health of each beach person; 0 means they are gone.
	// 每位遊客的血量；0 代表倒下。
	const std::vector<float>& people() const;
	int peopleLeft() const;

	// Rail events: an explosion, the take-off and how the jump ended.
	// 軌道事件：爆炸、起跳與跳躍結果。
	void addRailEvent(CombatEventKind kind, const glm::vec3& spot, int seat = -1);
	// Kills and good jumps in a row.
	// 連續擊落與成功跳躍次數。
	int combo() const;
	// Broken circuits still to repair on this level.
	// 本關還沒修好的電路數。
	int faults() const;
	const std::vector<Weapon>& weapons() const;
	const std::vector<EnemyType>& enemyTypes() const;
	int weaponIndex() const;
	// The weapon held before this one.
	// 上一把武器。
	int lastWeapon() const;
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
	void refill();
	void addCombo(int amount);
	void updateReload(float seconds);
	void resolveShot(int index, const glm::vec3& origin, const glm::vec3& ray);
	// Guests only run their own gun; the rest comes from the host.
	// 朋友端只跑自己的槍，其他由房主傳來。
	void updateMirror(float seconds);
	void advancePhase(float seconds, const Battlefield& field);
	void spawnEnemies(float seconds, const Battlefield& field);
	void spawn(const Battlefield& field, bool isTowerHunter);
	void spawnType(const Battlefield& field, bool isTowerHunter, int type);
	// Keep vultures over the lighthouse and at most one face-hugger.
	// 燈塔上方常駐禿鷹，黏臉怪最多一隻。
	void spawnRegulars(float seconds, const Battlefield& field);
	void moveEnemies(float seconds, const Battlefield& field);
	void moveSkirmisher(Enemy& bird, float seconds, const Battlefield& field);
	// The same field as seen by whoever this enemy is after.
	// 以這隻敵人盯上的玩家為主角的戰場。
	static Battlefield viewFor(const Enemy& enemy, const Battlefield& field);
	static int targetSeat(const Enemy& enemy, const Battlefield& field);
	void tagHurt(size_t from, int seat);
	// Keep a flier outside the tower walls.
	// 把飛行物擋在塔身外面。
	void keepOutOfTower(Enemy& enemy) const;
	void spawnBoss(const Battlefield& field);
	void moveHugger(Enemy& hugger, float seconds, const Battlefield& field);
	void moveCircler(Enemy& bird, float seconds, const Battlefield& field);
	// Damage the hero or the tower and tell the UI.
	// 對主角或燈塔造成傷害並通知 UI。
	void strike(const Enemy& enemy, bool isTower, const glm::vec3& spot, float strength = 1.0f);
	void spawnSeaCreature(const Battlefield& field);
	// Crawl to a person and bite until shot.
	// 爬向遊客，不打掉就一直咬。
	void moveSeaCreature(Enemy& creature, float seconds, const Battlefield& field);
	// A random person who is still standing, -1 when none.
	// 隨機挑一位還在的遊客，沒有則為 -1。
	int pickPerson();
	// The boss circles the train and strikes again and again.
	// Boss 繞著列車盤旋，反覆出手。
	void moveBoss(Enemy& boss, float seconds, const Battlefield& field);
	void damageEnemy(size_t index, float damage, const glm::vec3& spot, bool isCritical);
	int pickTarget(const glm::vec3& origin, const glm::vec3& ray, float& distance,
	               bool& isCritical) const;
	int pickType();

	// Repeatable random number in [0, 1).
	// 可重現的亂數，介於 [0, 1)。
	float random();

	bool isMirror = false;
	std::vector<Weapon> arsenal;
	std::vector<EnemyType> types;
	std::vector<Enemy> flock;
	std::vector<CombatEvent> events;
	CombatText win;
	CombatText lose;
	CombatPhase stage = CombatPhase::Rush;
	float heroMax = 100.0f;
	std::vector<int> spare;
	float towerMax = 320.0f;
	float hero = 140.0f;
	float tower = 320.0f;
	float spawnWait = 2.0f;
	float phaseTime = 0.0f;
	float cooldown = 0.0f;
	std::vector<int> loaded;
	float reloading = 0.0f;
	int previousHeld = 0;
	bool isBossWaiting = true;
	int streak = 0;
	int broken = 0;
	float streakTime = 0.0f;
	std::vector<float> beach;
	int seaQuota = 0;
	float circleWait = 0.0f;
	float hugWait = 10.0f;
	float seaWait = 0.0f;
	float minionWait = 0.0f;
	int lastLevel = 5;
	int current = 1;
	int quota = 0;
	int held = 0;
	int nextId = 0;
	int seed = 0;
};

}  // namespace core
