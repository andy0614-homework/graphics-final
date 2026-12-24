// c++17 + glm 1.0.3
// Fork placement, the switch and the shape of the two branches.
// 岔路的放置、扳道與兩條支線的形狀。
#include "core/fork.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

constexpr float FIRST_SECONDS = 7.0f;
constexpr float NEXT_SECONDS = 22.0f;
// The branches move apart and back over this distance.
// 支線分開與併回的距離。
constexpr float RAMP = 16.0f;
constexpr float SPREAD = 3.0f;
constexpr float GAP_FROM = 20.0f;
constexpr float GAP_LENGTH = 8.0f;
// The sign appears this many seconds ahead.
// 指示牌提前出現的秒數。
constexpr float WARNING_SECONDS = 5.0f;
constexpr float WARNING_SHORTEST = 45.0f;
// Kept until the last car has left the branch.
// 等最後一節車廂離開支線才移除。
constexpr float TAIL = 24.0f;

}  // namespace

void Fork::reset(const Track& track) {
	length = track.length();
	begin = -1.0f;
	wait = FIRST_SECONDS;
	previous = 0.0f;
	chosen = FORK_LEFT;
	isLocked = false;
	isPaid = false;
	isFailed = false;
	++changes;
}

float Fork::ahead(float from, float to) const {
	const float gap = std::fmod(to - from, length);
	if (gap < 0.0f) {
		return gap + length;
	}
	return gap;
}

bool Fork::isRoom(float place, const Track& track) const {
	// Loops and built-in gaps cannot be split.
	// 迴圈與原有斷軌處不能分岔。
	for (float step = -4.0f; step <= LENGTH + 4.0f; step += 2.0f) {
		const float u = track.parameterAt(place + step);
		if (track.isGapAt(u) || track.frameAt(u).up.y < 0.8f) {
			return false;
		}
	}
	return true;
}

ForkResult Fork::update(float seconds, float distance, float speed, bool isClear,
                        const Track& track) {
	const float moved = ahead(previous, distance);
	const float before = previous;
	previous = distance;
	if (begin < 0.0f) {
		wait -= seconds;
		if (wait > 0.0f || !isClear || speed <= 2.0f) {
			return ForkResult::None;
		}
		const float reach = std::max(speed * WARNING_SECONDS, WARNING_SHORTEST);
		const float place = std::fmod(distance + reach, length);
		if (!isRoom(place, track)) {
			return ForkResult::None;
		}
		begin = place;
		risk = FORK_LEFT;
		if (random() % 1000 < 500) {
			risk = FORK_RIGHT;
		}
		// Doing nothing takes the safe branch; the risk is a choice.
		// 不扳道就走安全線，冒險要自己選。
		chosen = -risk;
		isLocked = false;
		isPaid = false;
		isFailed = false;
		++changes;
		return ForkResult::Ahead;
	}
	// A large step means the train was placed somewhere else.
	// 位移過大代表列車被重新放置。
	const bool isStep = moved > 0.0f && moved < 5.0f;
	if (!isLocked) {
		if (isStep && ahead(before, begin) <= moved) {
			isLocked = true;
			return ForkResult::Entered;
		}
		return ForkResult::None;
	}
	const float past = ahead(begin, distance);
	if (!isPaid && past >= LENGTH && past < length * 0.5f) {
		isPaid = true;
		if (isFailed) {
			return ForkResult::None;
		}
		if (chosen == risk) {
			return ForkResult::Repaired;
		}
		return ForkResult::Supplied;
	}
	if (isPaid && past > LENGTH + TAIL) {
		begin = -1.0f;
		wait = NEXT_SECONDS;
		++changes;
	}
	return ForkResult::None;
}

bool Fork::choose(int wanted) {
	if (begin < 0.0f || isLocked) {
		return false;
	}
	chosen = wanted;
	return true;
}

void Fork::fail() {
	if (isLocked && chosen == risk) {
		isFailed = true;
	}
}

bool Fork::isBusy() const {
	return begin >= 0.0f || wait <= 0.0f;
}

bool Fork::isActive() const {
	return begin >= 0.0f;
}

float Fork::prompt(float distance, float speed) const {
	if (begin < 0.0f || isLocked) {
		return 0.0f;
	}
	const float window = std::max(speed * WARNING_SECONDS, WARNING_SHORTEST);
	return std::min(std::max(ahead(distance, begin) / window, 0.02f), 1.0f);
}

int Fork::side() const {
	return chosen;
}

int Fork::riskSide() const {
	return risk;
}

float Fork::start() const {
	return begin;
}

float Fork::gapStart() const {
	return std::fmod(begin + GAP_FROM, length);
}

float Fork::gapEnd() const {
	return std::fmod(begin + GAP_FROM + GAP_LENGTH, length);
}

int Fork::revision() const {
	return changes;
}

bool Fork::covers(float distance) const {
	return begin >= 0.0f && ahead(begin, distance) < LENGTH;
}

float Fork::offset(float distance) const {
	if (!covers(distance)) {
		return 0.0f;
	}
	const float done = ahead(begin, distance);
	const float share = std::min(std::min(done, LENGTH - done) / RAMP, 1.0f);
	return SPREAD * share * share * (3.0f - 2.0f * share);
}

void Fork::shift(Frame& frame, float distance, int branch) const {
	if (!covers(distance)) {
		return;
	}
	const float side = static_cast<float>(branch);
	const float slope = (offset(distance + 0.5f) - offset(distance - 0.5f)) * side;
	frame.position += frame.right * (offset(distance) * side);
	// Turn the car the way the branch bends.
	// 車廂順著支線轉向。
	frame.forward = glm::normalize(frame.forward + frame.right * slope);
	const float lean = glm::dot(frame.right, frame.forward);
	frame.right = glm::normalize(frame.right - frame.forward * lean);
}

}  // namespace core
