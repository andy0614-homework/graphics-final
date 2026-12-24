// c++17
// Keeps the game at 60 FPS by raising or lowering the quality level.
// 透過升降畫質等級讓遊戲維持 60 FPS。
#pragma once

namespace core {

constexpr int QUALITY_LEVEL_COUNT = 5;

// What one quality level switches on.
// 一個畫質等級實際開啟的內容。
struct QualitySettings {
	float renderScale;
	float reflectionScale;
	int blurPasses;
	int waveOctaves;
	int detailLayers;
};

class QualityGovernor {
public:
	// Feed one frame: GPU time and full frame interval, in milliseconds.
	// 餵入一幀：GPU 時間與整幀間隔（毫秒）。
	void addSample(float gpuMilliseconds, float frameMilliseconds);

	void setAuto(bool isEnabled);
	void setLevel(int newLevel);

	bool isAuto() const;
	int level() const;
	float gpuMilliseconds() const;
	QualitySettings settings() const;

private:
	// Judge the last one-second window.
	// 檢視最近一秒的取樣窗。
	void judgeWindow(float averageGpu, float averageFrame);
	void lower();

	bool isAutomatic = true;
	int currentLevel = 2;
	int ceiling = QUALITY_LEVEL_COUNT - 1;
	int calmWindows = 0;
	int cooldownWindows = 2;
	int windowsSinceRaise = 1000;
	int sampleCount = 0;
	float gpuSum = 0.0f;
	float frameSum = 0.0f;
	float lastGpu = 0.0f;
};

}  // namespace core
