// c++17
// Story script and progress: dialogue queue and the five sea lamps.
// 劇情腳本與進度：對話佇列與五盞海上燈。
#pragma once

#include <array>
#include <string>

namespace core {

constexpr int LAMP_COUNT = 5;

// One line of dialogue in both languages.
// 一句雙語對白。
struct DialogLine {
	const char* speakerChinese;
	const char* speakerEnglish;
	const char* textChinese;
	const char* textEnglish;
};

class Story {
public:
	// Start at the opening conversation.
	// 從開場對話開始。
	Story();

	// Line currently on screen, or nullptr when nobody is talking.
	// 目前顯示的對白；沒人說話時為 nullptr。
	const DialogLine* line() const;

	// Script position of the current line.
	// 目前對白在腳本中的位置。
	int lineIndex() const;

	// Light every lamp and play the ending.
	// 點亮全部的燈並播放結局。
	void finish();

	// Go to the next line.
	// 換下一句。
	void advance();

	// Remember which lamp the train is beside (-1 for none).
	// 記住列車旁邊是哪一盞燈（沒有則 -1）。
	void setNearbyLamp(int index);

	// Light the nearby lamp; false when there is nothing to light.
	// 點亮旁邊的燈；沒有可點的燈時回傳 false。
	bool lightNearbyLamp();

	bool canLight() const;
	bool isLit(int index) const;
	int litCount() const;
	bool isComplete() const;

private:
	// Show the conversation between two script indices.
	// 播放腳本中兩個索引之間的對話。
	void play(int first, int last);

	std::array<bool, LAMP_COUNT> lamps = {};
	int current = 0;
	int end = 0;
	int nearby = -1;
};

}  // namespace core
