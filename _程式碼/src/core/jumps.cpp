// c++17 + glm 1.0.3
// Jump timing and rail explosions.
// 跳躍時機與鐵軌爆炸。
#include "core/jumps.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

constexpr float BLOW_SECONDS = 14.0f;
constexpr float BLOWN_LENGTH = 8.0f;
// The press window in seconds and its shortest length.
// 按鍵時間（秒）與最短距離。
constexpr float PRESS_SECONDS = 1.6f;
constexpr float PRESS_SHORTEST = 9.0f;
constexpr float JUMP_HEIGHT = 4.0f;
constexpr float LANDING = 4.0f;
// How far behind the head the last car rides.
// 最後一節車廂落後車頭的距離。
constexpr float TRAIN_LENGTH = 12.0f;
constexpr float SCAN_STEP = 1.0f;

}  // namespace

void Jumps::reset(const Track& track) {
	length = track.length();
	fixed.clear();
	bool wasGap = false;
	for (float distance = 0.0f; distance < length; distance += SCAN_STEP) {
		const bool isGap = track.isGapAt(track.parameterAt(distance));
		if (isGap && !wasGap) {
			fixed.push_back({distance, distance + SCAN_STEP});
		} else if (isGap) {
			fixed.back().end = distance + SCAN_STEP;
		}
		wasGap = isGap;
	}
	blown = {-1.0f, -1.0f};
	jump = {-1.0f, -1.0f};
	isArmed = false;
	blowWait = 9.0f;
	previous = 0.0f;
	++changes;
}

float Jumps::ahead(float from, float to) const {
	const float gap = std::fmod(to - from, length);
	if (gap < 0.0f) {
		return gap + length;
	}
	return gap;
}

bool Jumps::findNext(float distance, Range& found, float& gap) const {
	gap = length;
	std::vector<Range> ranges = fixed;
	if (blown.start >= 0.0f) {
		ranges.push_back(blown);
	}
	for (const Range& range : ranges) {
		if (ahead(distance, range.start) < gap) {
			gap = ahead(distance, range.start);
			found = range;
		}
	}
	return gap < length;
}

bool Jumps::blow(float distance, float speed, const Track& track) {
	const float start = std::fmod(distance + std::max(speed * 4.0f, 30.0f), length);
	// Only flat track is blown, never a loop or next to a gap.
	// 只炸平坦段，不炸迴圈或斷軌旁。
	for (float step = -4.0f; step <= BLOWN_LENGTH + 4.0f; step += 2.0f) {
		const float u = track.parameterAt(start + step);
		if (track.isGapAt(u) || track.frameAt(u).up.y < 0.9f) {
			return false;
		}
	}
	blown = {start, std::fmod(start + BLOWN_LENGTH, length)};
	++changes;
	return true;
}

float Jumps::prompt(float distance, float speed) const {
	Range range{};
	float gap = 0.0f;
	const float window = std::max(speed * PRESS_SECONDS, PRESS_SHORTEST);
	if (isArmed || !findNext(distance, range, gap) || gap > window) {
		return 0.0f;
	}
	return std::max(gap / window, 0.02f);
}

bool Jumps::press(float distance, float speed) {
	Range range{};
	float gap = 0.0f;
	if (prompt(distance, speed) <= 0.0f || !findNext(distance, range, gap)) {
		return false;
	}
	isArmed = true;
	jump = {distance, std::fmod(range.end + LANDING, length)};
	return true;
}

float Jumps::lift(float distance) const {
	if (jump.start < 0.0f) {
		return 0.0f;
	}
	const float total = ahead(jump.start, jump.end);
	const float done = ahead(jump.start, distance);
	if (total <= 0.0f || done >= total) {
		return 0.0f;
	}
	return std::sin(3.14159265f * done / total) * JUMP_HEIGHT;
}

JumpResult Jumps::update(float seconds, float distance, float speed, const Track& track) {
	const float moved = ahead(previous, distance);
	JumpResult result = JumpResult::None;
	Range range{};
	float gap = 0.0f;
	// A large step means the train was placed somewhere else.
	// 位移過大代表列車被重新放置。
	if (moved < 5.0f && findNext(previous, range, gap) && gap <= moved && moved > 0.0f) {
		result = JumpResult::Missed;
		if (isArmed) {
			result = JumpResult::Cleared;
		}
		isArmed = false;
	}
	previous = distance;
	if (jump.start >= 0.0f && ahead(jump.end, distance) > TRAIN_LENGTH &&
	    ahead(jump.end, distance) < length * 0.5f) {
		jump = {-1.0f, -1.0f};
	}
	if (blown.start >= 0.0f) {
		const float past = ahead(blown.end, distance);
		if (past > TRAIN_LENGTH + 8.0f && past < length * 0.5f) {
			blown = {-1.0f, -1.0f};
			++changes;
		}
		return result;
	}
	blowWait -= seconds;
	if (blowWait <= 0.0f && speed > 2.0f && result == JumpResult::None &&
	    blow(distance, speed, track)) {
		blowWait = BLOW_SECONDS;
		return JumpResult::Exploded;
	}
	return result;
}

float Jumps::blownStart() const {
	return blown.start;
}

float Jumps::blownEnd() const {
	return blown.end;
}

int Jumps::revision() const {
	return changes;
}

}  // namespace core
