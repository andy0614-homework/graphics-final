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
constexpr float JUMP_HEIGHT = 2.2f;
constexpr float LANDING = 4.0f;
// How far behind the head the last car rides.
// 最後一節車廂落後車頭的距離。
constexpr float TRAIN_LENGTH = 16.0f;
constexpr float SCAN_STEP = 1.0f;
// Breathing room between two hazards, in seconds and in metres.
// 兩個障礙之間的喘息（秒與公尺）。
constexpr float REST_SECONDS = 4.0f;
constexpr float APART = 45.0f;
constexpr float BEAM_SECONDS = 11.0f;
constexpr float DUCK_SECONDS = 0.9f;
// The warning appears this many seconds ahead.
// 提示提前出現的秒數。
constexpr float BEAM_WARNING = 2.0f;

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
	beam = -1.0f;
	beamWait = 16.0f;
	ducking = 0.0f;
	isBraced = false;
	rest = 0.0f;
	previous = 0.0f;
	++changes;
}

void Jumps::hold(bool isOn) {
	isHeld = isOn;
}

bool Jumps::isEmpty() const {
	return blown.start < 0.0f && beam < 0.0f;
}

void Jumps::breakAt(float start, float end) {
	blown = {start, end};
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
	if (!isApart(start)) {
		return false;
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

bool Jumps::isApart(float start) const {
	for (const Range& range : fixed) {
		if (ahead(range.end, start) < APART || ahead(start, range.start) < APART) {
			return false;
		}
	}
	return true;
}

void Jumps::duck(float distance, float speed) {
	if (beamPrompt(distance, speed) > 0.0f) {
		isBraced = true;
	}
	if (ducking <= 0.0f) {
		ducking = DUCK_SECONDS;
	}
}

float Jumps::crouch() const {
	if (ducking <= 0.0f) {
		return 0.0f;
	}
	// Quick down and up, held in the middle.
	// 快速下蹲與起身，中間維持。
	return std::min(std::min(DUCK_SECONDS - ducking, ducking) * 6.0f, 1.0f);
}

float Jumps::beamAt() const {
	return beam;
}

float Jumps::beamPrompt(float distance, float speed) const {
	const float window = std::max(speed * BEAM_WARNING, PRESS_SHORTEST);
	if (beam < 0.0f || isBraced || ahead(distance, beam) > window) {
		return 0.0f;
	}
	return std::max(ahead(distance, beam) / window, 0.02f);
}

bool Jumps::isFlat(float start, float stretch, const Track& track) const {
	for (float step = -4.0f; step <= stretch + 4.0f; step += 2.0f) {
		const float u = track.parameterAt(start + step);
		if (track.isGapAt(u) || track.frameAt(u).up.y < 0.9f) {
			return false;
		}
	}
	return true;
}

JumpResult Jumps::updateBeam(float seconds, float moved, float distance, float speed,
                             const Track& track) {
	float held = 0.0f;
	if (isBraced && beam >= 0.0f) {
		held = DUCK_SECONDS * 0.5f;
	}
	ducking = std::max(ducking - seconds, held);
	if (beam >= 0.0f) {
		if (moved < 5.0f && moved > 0.0f && ahead(previous, beam) <= moved) {
			beam = -1.0f;
			isBraced = false;
			rest = REST_SECONDS;
			++changes;
			if (ducking > 0.0f) {
				return JumpResult::Ducked;
			}
			return JumpResult::Bumped;
		}
		return JumpResult::None;
	}
	beamWait -= seconds;
	const float start = std::fmod(distance + std::max(speed * 3.5f, 28.0f), length);
	// Never on top of a blown stretch.
	// 不放在被炸的路段上。
	const bool isClear = blown.start < 0.0f && rest <= 0.0f && isApart(start);
	if (isHeld || beamWait > 0.0f || speed <= 2.0f || !isClear || !isFlat(start, 0.0f, track)) {
		return JumpResult::None;
	}
	beam = start;
	beamWait = BEAM_SECONDS;
	++changes;
	return JumpResult::BeamAhead;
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
		rest = REST_SECONDS;
	}
	rest = std::max(rest - seconds, 0.0f);
	const JumpResult overhead = updateBeam(seconds, moved, distance, speed, track);
	previous = distance;
	if (result == JumpResult::None && overhead != JumpResult::None) {
		return overhead;
	}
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
	const bool isQuiet = beam < 0.0f && rest <= 0.0f;
	if (!isHeld && isQuiet && blowWait <= 0.0f && speed > 2.0f && result == JumpResult::None &&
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
