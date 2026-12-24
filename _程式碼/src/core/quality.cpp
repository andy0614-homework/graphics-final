// c++17
// Quality governor: quick to lower, slow to raise, so it does not oscillate.
// 畫質調節器：降得快、升得慢，避免來回震盪。
#include "core/quality.h"

#include <algorithm>

namespace core {
namespace {

constexpr float WINDOW_MILLISECONDS = 1000.0f;
constexpr float STALL_FRAME = 100.0f;
constexpr float SLOW_FRAME = 17.8f;
constexpr float HEAVY_GPU = 14.5f;
constexpr float LIGHT_GPU = 8.5f;
constexpr int CALM_WINDOWS_TO_RAISE = 3;
constexpr int COOLDOWN_WINDOWS = 2;
constexpr int PROBATION_WINDOWS = 8;

const QualitySettings LEVELS[QUALITY_LEVEL_COUNT] = {
    {0.60f, 0.25f, 1, 3, 0}, {0.80f, 0.35f, 2, 4, 0},  {1.00f, 0.50f, 3, 6, 1},
    {1.00f, 0.75f, 4, 8, 2}, {1.50f, 1.00f, 5, 10, 3},
};

}  // namespace

void QualityGovernor::addSample(float gpuMilliseconds, float frameMilliseconds) {
	// A stall (start-up, window drag) says nothing about the quality level.
	// 啟動或拖曳視窗造成的卡頓與畫質無關。
	if (frameMilliseconds > STALL_FRAME) {
		return;
	}

	gpuSum += gpuMilliseconds;
	frameSum += frameMilliseconds;
	++sampleCount;
	if (frameSum < WINDOW_MILLISECONDS) {
		return;
	}

	lastGpu = gpuSum / sampleCount;
	const float averageFrame = frameSum / sampleCount;
	gpuSum = 0.0f;
	frameSum = 0.0f;
	sampleCount = 0;
	judgeWindow(lastGpu, averageFrame);
}

void QualityGovernor::judgeWindow(float averageGpu, float averageFrame) {
	++windowsSinceRaise;
	if (!isAutomatic) {
		return;
	}
	if (cooldownWindows > 0) {
		--cooldownWindows;
		return;
	}
	if (averageFrame > SLOW_FRAME || averageGpu > HEAVY_GPU) {
		lower();
		return;
	}
	if (averageGpu > LIGHT_GPU || currentLevel >= ceiling) {
		calmWindows = 0;
		return;
	}
	++calmWindows;
	if (calmWindows >= CALM_WINDOWS_TO_RAISE) {
		++currentLevel;
		calmWindows = 0;
		windowsSinceRaise = 0;
		cooldownWindows = COOLDOWN_WINDOWS;
	}
}

void QualityGovernor::lower() {
	calmWindows = 0;
	if (currentLevel == 0) {
		return;
	}
	--currentLevel;
	cooldownWindows = COOLDOWN_WINDOWS;

	// A raise that failed right away is not tried again.
	// 剛升級就撐不住時，不再嘗試該等級。
	if (windowsSinceRaise <= PROBATION_WINDOWS) {
		ceiling = currentLevel;
	}
}

void QualityGovernor::setAuto(bool isEnabled) {
	isAutomatic = isEnabled;
	ceiling = QUALITY_LEVEL_COUNT - 1;
	calmWindows = 0;
}

void QualityGovernor::setLevel(int newLevel) {
	currentLevel = std::clamp(newLevel, 0, QUALITY_LEVEL_COUNT - 1);
}

bool QualityGovernor::isAuto() const {
	return isAutomatic;
}

int QualityGovernor::level() const {
	return currentLevel;
}

float QualityGovernor::gpuMilliseconds() const {
	return lastGpu;
}

QualitySettings QualityGovernor::settings() const {
	return LEVELS[currentLevel];
}

}  // namespace core
