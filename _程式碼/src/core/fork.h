// c++17 + glm 1.0.3
// A fork in the rails: the players pick the left or the right branch.
// 軌道岔路：玩家選左線或右線。
#pragma once

#include "core/track.h"

#include <random>

namespace core {

// What happened to the fork during one update.
// 一次更新中岔路發生的事。
enum class ForkResult { None, Ahead, Entered, Supplied, Repaired };

// Left and right as sides of the rails.
// 軌道的左側與右側。
constexpr int FORK_LEFT = -1;
constexpr int FORK_RIGHT = 1;

class Fork {
public:
	friend class Game;
	// Forget the fork and start waiting for the next one.
	// 清掉岔路，重新等待下一個。
	void reset(const Track& track);

	// Move with the train. isClear tells that no other rail event is in the way.
	// 隨列車推進；isClear 代表前方沒有其他軌道事件。
	ForkResult update(float seconds, float distance, float speed, bool isClear, const Track& track);

	// Throw the switch; true while it can still be changed.
	// 扳道；還來得及改時回傳 true。
	bool choose(int wanted);
	// The jump was missed, so this branch pays nothing.
	// 沒跳過斷軌，這條路沒有獎勵。
	void fail();

	// True while a fork is due or on the rails.
	// 岔路即將出現或正在軌道上。
	bool isBusy() const;
	bool isActive() const;
	// Time left to choose, 1 down to 0; 0 when locked or absent.
	// 剩餘選擇時間 1 到 0；已鎖定或沒有岔路時為 0。
	float prompt(float distance, float speed) const;
	int side() const;
	// The side with the broken rail and the tower repair.
	// 有斷軌、可修燈塔的那一側。
	int riskSide() const;
	float start() const;
	float gapStart() const;
	float gapEnd() const;
	int revision() const;

	// Whether this place lies on the split stretch.
	// 此位置是否在分岔路段。
	bool covers(float distance) const;
	// Move a frame of the main line onto one branch.
	// 把主線座標框移到某一條支線上。
	void shift(Frame& frame, float distance, int branch) const;

	// Length of the split stretch.
	// 分岔路段長度。
	static constexpr float LENGTH = 48.0f;

private:
	float ahead(float from, float to) const;
	float offset(float distance) const;
	bool isRoom(float place, const Track& track) const;

	std::minstd_rand random{7};
	float begin = -1.0f;
	float length = 1.0f;
	float wait = 12.0f;
	float previous = 0.0f;
	int chosen = FORK_LEFT;
	int risk = FORK_RIGHT;
	bool isLocked = false;
	bool isPaid = false;
	bool isFailed = false;
	int changes = 0;
};

}  // namespace core
