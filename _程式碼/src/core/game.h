// c++17 + glm 1.0.3 + nlohmann/json 3.12.0
// Game state and the REST-like interface used by the UI.
// 遊戲狀態，以及 UI 使用的仿 REST 接口。
#pragma once

#include "core/combat.h"
#include "core/fork.h"
#include "core/jumps.h"
#include "core/quality.h"
#include "core/story.h"
#include "core/track.h"

#include <string>
#include <vector>

namespace core {

// How the picture is drawn.
// 畫面的繪製風格。
enum class RenderStyle { Cartoon, Realistic, Ascii, Pencil };

constexpr int STYLE_COUNT = 4;

// Story ride or seagull shooting.
// 劇情兜風或射擊海鷗。
enum class GameMode { Story, Shooting };

// Playing alone, sharing this train, or riding a friend's.
// 單人、開房，或加入朋友的列車。
enum class NetRole { Alone, Host, Guest };

// The car has four seats in a row; this is the distance between two.
// 車廂前後四個座位，這是相鄰兩座的間距。
constexpr float SEAT_SPACING = 2.0f;
constexpr int SEAT_COUNT = 4;

// Reply of one request: HTTP-like code and a JSON body.
// 一次請求的回覆：類 HTTP 狀態碼與 JSON 內容。
struct Response {
	int code;
	std::string body;
};

class Game {
public:
	// Advance the train by one frame.
	// 讓列車前進一幀。
	void update(float seconds);

	// Single entry point for every command from the UI.
	// UI 所有指令的唯一入口。
	Response handleRequest(const std::string& method, const std::string& path,
	                       const std::string& body);

	// Typed access for per-frame drawing.
	// 每幀繪圖用的型別化讀取。
	const Track& track() const;

	// Where a sea lamp stands, beside the rails.
	// 海燈在軌道旁的位置。
	glm::vec3 lampPosition(int index) const;

	const Story& story() const;

	GameMode mode() const;
	const Combat& combat() const;

	// Where the attackers of the lighthouse are heading.
	// 攻塔敵人的目標點。
	glm::vec3 towerPosition() const;

	// Combat events since the last call, for effects.
	// 上次呼叫後的戰鬥事件，供特效使用。
	std::vector<CombatEvent> takeCombatEvents();

	// Where the main character sits, in the head car.
	// 主角在車頭的位置。
	glm::vec3 heroPosition() const;

	// Speed of the train right now.
	// 列車目前的速度。
	float currentSpeed() const;

	// Motion comfort: level horizon and gentle acceleration.
	// 防暈：地平線保持水平、加速度放緩。
	bool isComfort() const;

	// Load dialogue, goals and lamp places from story.json text.
	// 由 story.json 內容載入台詞、目標與海燈位置。
	bool loadStory(const std::string& text);
	RenderStyle renderStyle() const;

	// What the current quality level switches on.
	// 目前畫質等級開啟的內容。
	QualitySettings quality() const;

	// Report the cost of the last frame to the quality governor.
	// 把上一幀的花費回報給畫質調節器。
	void addFrameTiming(float gpuMilliseconds, float frameMilliseconds);

	// Frame of a point some distance behind the train head.
	// 車頭往後某距離處的座標框。
	Frame trainFrame(float offsetBehind) const;
	// The same for another player's car; cars ride a quarter loop apart.
	// 其他玩家的車；每台相隔四分之一圈。
	Frame cartFrame(int cart, float offsetBehind) const;
	// Changes whenever the rails this player sees have changed.
	// 本機看到的鐵軌一改變就不同。
	int railsRevision() const;

	// Broken rails ahead: time left to press jump, and the blown stretch.
	// 前方斷軌：剩餘按鍵時間與被炸掉的路段。
	float jumpPrompt() const;
	float duckPrompt() const;
	const Jumps& jumps() const;
	const Fork& fork() const;
	float forkPrompt() const;
	float repairPrompt() const;

	// Multiplayer, see core/sync.cpp.
	// 多人連線，實作在 core/sync.cpp。
	NetRole role() const;
	// Own car, 0 is the head.
	// 自己坐的車廂，0 是車頭。
	int seat() const;
	// How many players are on the train.
	// 車上玩家人數。
	int crew() const;
	void setCrew(int count);
	void startHosting();
	void startGuest();
	void leaveNetwork();
	std::string exportSnapshot();
	bool importSnapshot(const std::string& text);
	bool applyGuestAction(const std::string& text, int seat = 1);
	// Lines a guest wants to send to the host.
	// 朋友端要送給房主的訊息。
	std::vector<std::string> takeGuestActions();

private:
	Response stateResponse() const;
	Response applySettings(const std::string& body);
	Response storyResponse() const;
	Response combatResponse() const;
	Response fireWeapon(const std::string& body);
	Response selectWeapon(const std::string& body);
	Response newTrack(const std::string& body);
	Response trackResponse() const;
	Response editPoint(const std::string& method, const std::string& body);
	Response saveTrack(const std::string& body);
	Response loadTrack(const std::string& body);

	// Keep the train on the loop after its length changed.
	// 軌道長度改變後讓列車留在軌道上。
	void rewrapTrain();

	// Faster downhill, slower uphill, changed gradually.
	// 下坡快、上坡慢，且逐漸變化。
	void updateSpeed(float seconds);
	void updateRails(float seconds);
	void updateGuestTrain(float seconds);
	void rememberEvents(const std::vector<CombatEvent>& events);
	// What one player's car meets on the rails.
	// 一位玩家的車在軌道上遇到的事。
	struct Cart {
		Jumps rails;
		Fork split;
	};

	Response pressJump(int cart);
	Response pressRepair(int cart);
	Response throwSwitch(int cart, int side);
	void updateFork(int cart, float seconds);
	void updateCart(int cart, float seconds);
	void updatePace(float seconds);
	float cartDistance(int cart) const;
	glm::vec3 heroAt(int cart) const;
	void resetRails();

	// Slow down near lamps and stop while people talk.
	// 靠近燈時減速，對話時停車。
	void updateThrottle(float seconds);
	int nearbyLamp() const;

	Track coaster;
	QualityGovernor governor;
	Story tale;
	Combat fight;
	Cart carts[SEAT_COUNT];
	float pace = 1.0f;
	std::vector<CombatEvent> pending;
	std::vector<std::string> outbox;
	NetRole netRole = NetRole::Alone;
	int ownSeat = 0;
	int crewSize = 1;
	GameMode playMode = GameMode::Story;
	RenderStyle style = RenderStyle::Realistic;
	float throttle = 0.0f;
	float distance = 0.0f;
	float parameter = 0.0f;
	float speed = 11.0f;
	float velocity = 11.0f;
	bool isRunning = true;
	bool isArcLength = true;
	bool isAutoSpeed = true;
	bool isComfortOn = true;
};

}  // namespace core
