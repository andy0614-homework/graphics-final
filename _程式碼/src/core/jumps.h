// c++17 + glm 1.0.3
// Broken and blown-up rails that the train has to jump.
// 需要跳過去的斷軌與被炸斷的軌道。
#pragma once

#include "core/track.h"

#include <vector>

namespace core {

// What happened to the rails during one update.
// 一次更新中軌道發生的事。
enum class JumpResult { None, Exploded, Cleared, Missed, BeamAhead, Ducked, Bumped };

class Jumps {
public:
	friend class Game;
	// Forget everything and find the broken parts of this track.
	// 清空狀態，找出這條軌道的斷軌。
	void reset(const Track& track);

	// Move with the train; distance is the head's place on the loop.
	// 隨列車推進；distance 為車頭在環線上的位置。
	JumpResult update(float seconds, float distance, float speed, const Track& track);

	// The player presses the jump key; true when a jump starts.
	// 玩家按下跳躍鍵；成功起跳回傳 true。
	bool press(float distance, float speed);

	// Stop new explosions and beams while a fork is on the way.
	// 岔路將到時不再產生爆炸與橫樑。
	void hold(bool isOn);
	// True when nothing blown or hanging is on the rails.
	// 軌道上沒有炸斷段與橫樑。
	bool isEmpty() const;
	// Break the rails here, used by the risky branch of a fork.
	// 在此處斷軌，供岔路的危險支線使用。
	void breakAt(float start, float end);

	// Time left to press, 1 down to 0; 0 when nothing is near.
	// 剩餘按鍵時間 1 到 0；附近沒有斷軌時為 0。
	float prompt(float distance, float speed) const;

	// Crouch for a moment to pass under a beam.
	// 短暫蹲下以通過橫樑。
	void duck(float distance, float speed);
	// 0 standing, 1 fully crouched.
	// 0 站立、1 完全蹲下。
	float crouch() const;
	// Where the low beam hangs; negative when there is none.
	// 低樑位置；沒有時為負值。
	float beamAt() const;
	// Time left before the beam arrives, 1 down to 0.
	// 橫樑到達前的剩餘時間 1 到 0。
	float beamPrompt(float distance, float speed) const;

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
	bool isFlat(float start, float stretch, const Track& track) const;
	// Far enough from every fixed gap to be answered on its own.
	// 離固定斷軌夠遠，才能分開反應。
	bool isApart(float start) const;
	JumpResult updateBeam(float seconds, float moved, float distance, float speed,
	                      const Track& track);

	std::vector<Range> fixed;
	Range blown{-1.0f, -1.0f};
	Range jump{-1.0f, -1.0f};
	float length = 1.0f;
	float blowWait = 9.0f;
	float previous = 0.0f;
	bool isArmed = false;
	float beam = -1.0f;
	float beamWait = 16.0f;
	float ducking = 0.0f;
	int changes = 0;
	bool isHeld = false;
	// Stay down until the beam has passed.
	// 橫樑過去前都保持蹲下。
	bool isBraced = false;
	// Quiet time left before the next hazard.
	// 下一個障礙出現前的喘息時間。
	float rest = 0.0f;
};

}  // namespace core
