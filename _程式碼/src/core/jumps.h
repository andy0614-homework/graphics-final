// c++17 + glm 1.0.3
// Broken and blown-up rails that the train has to jump.
// 需要跳過去的斷軌與被炸斷的軌道。
#pragma once

#include "core/track.h"

#include <vector>

namespace core {

// What happened to the rails during one update.
// 一次更新中軌道發生的事。
enum class JumpResult { None, Exploded, Cleared, Missed };

class Jumps {
public:
	// Forget everything and find the broken parts of this track.
	// 清空狀態，找出這條軌道的斷軌。
	void reset(const Track& track);

	// Move with the train; distance is the head's place on the loop.
	// 隨列車推進；distance 為車頭在環線上的位置。
	JumpResult update(float seconds, float distance, float speed, const Track& track);

	// The player presses the jump key; true when a jump starts.
	// 玩家按下跳躍鍵；成功起跳回傳 true。
	bool press(float distance, float speed);

	// Time left to press, 1 down to 0; 0 when nothing is near.
	// 剩餘按鍵時間 1 到 0；附近沒有斷軌時為 0。
	float prompt(float distance, float speed) const;

	// Height of the car at this place while jumping.
	// 跳躍中某位置車廂的高度。
	float lift(float distance) const;

	// Blown-up stretch of rail; start is negative when there is none.
	// 被炸掉的路段；沒有時 start 為負值。
	float blownStart() const;
	float blownEnd() const;
	// Grows each time the rails change, so they can be rebuilt.
	// 鐵軌改變就加一，供重建網格。
	int revision() const;

private:
	struct Range {
		float start;
		float end;
	};

	float ahead(float from, float to) const;
	// The closest broken part in front of the train.
	// 列車前方最近的斷軌。
	bool findNext(float distance, Range& found, float& gap) const;
	bool blow(float distance, float speed, const Track& track);

	std::vector<Range> fixed;
	Range blown{-1.0f, -1.0f};
	Range jump{-1.0f, -1.0f};
	float length = 1.0f;
	float blowWait = 9.0f;
	float previous = 0.0f;
	bool isArmed = false;
	int changes = 0;
};

}  // namespace core
