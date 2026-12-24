// c++17 + glm 1.0.3
// Fork placement, the switch and the shape of the two branches.
// 岔路的放置、扳道與兩條支線的形狀。
#include "core/fork.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

constexpr float FIRST_SECONDS = 7.0f;
constexpr float NEXT_SECONDS = 10.0f;
// The branches move apart and back over this distance.
// 支線分開與併回的距離。
constexpr float RAMP = 16.0f;
constexpr float SPREAD = 3.0f;
constexpr float GAP_FROM = 20.0f;
constexpr float GAP_LENGTH = 8.0f;
// The box stands past the gap, and can be fixed this long before reaching it.
// 電箱在斷軌之後；到達前這段時間內可以修。
constexpr float BOX_FROM = 36.0f;
constexpr float REPAIR_SECONDS = 2.4f;
constexpr float REPAIR_SHORTEST = 10.0f;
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
	isPassed = false;
	isDone = false;
	++changes;
	taps = 0;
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
		fault = FORK_LEFT;
		if (random() % 1000 < 500) {
			fault = FORK_RIGHT;
		}
		// Doing nothing takes the empty branch; going to the box is a choice.
		// 不扳道會走空的那條，要修電箱得自己切過去。
		chosen = -fault;
		isGapped = random() % 1000 < 500;
		isLocked = false;
		isPassed = false;
		isDone = false;
		taps = 0;
		hasPicked = false;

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
	const bool isBehind = past > BOX_FROM + 1.0f && past < length * 0.5f;
	if (!isPassed && isBehind) {
		isPassed = true;
		// The other branch passes an ammunition box, taken without a key.
		// 另一條支線經過彈藥箱，不用按鍵就拿到。
		if (chosen != fault) {
			return ForkResult::Supplied;
		}
		if (!isDone) {
			return ForkResult::Missed;
		}
	}
	if (isPassed && past > LENGTH + TAIL && past < length * 0.5f) {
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
	hasPicked = true;
	return true;
}

bool Fork::isPicked() const {
	return hasPicked;
}

float Fork::repairPrompt(float distance, float speed) const {
	if (begin < 0.0f || !isLocked || isPassed || isDone || chosen != fault) {
		return 0.0f;
	}
	const float window = std::max(speed * REPAIR_SECONDS, REPAIR_SHORTEST);
	const float left = ahead(distance, boxAt());
	if (left > window) {
		return 0.0f;
	}
	return std::max(left / window, 0.02f);
}

bool Fork::repair(float distance, float speed) {
	if (repairPrompt(distance, speed) <= 0.0f) {
		return false;
	}
	++taps;
	if (taps >= TAPS) {
		isDone = true;
		++changes;
	}
	return true;
}

int Fork::tapCount() const {
	return taps;
}

bool Fork::isFixed() const {
	return isDone;
}

bool Fork::hasGap() const {
	return isGapped;
}

float Fork::boxAt() const {
	return std::fmod(begin + BOX_FROM, length);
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

int Fork::faultSide() const {
	return fault;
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
