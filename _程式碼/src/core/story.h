// c++17 + nlohmann/json 3.12.0
// Story loaded from assets/story/story.json: dialogue queue and sea lamps.
// 從 assets/story/story.json 載入的劇情：對話佇列與海燈。
#pragma once

#include <string>
#include <vector>

namespace core {

// One line of dialogue in both languages.
// 一句雙語對白。
struct DialogLine {
	std::string portrait;
	std::string speakerChinese;
	std::string speakerEnglish;
	std::string textChinese;
	std::string textEnglish;
};

using Conversation = std::vector<DialogLine>;

struct Goal {
	std::string chinese;
	std::string english;
};

class Story {
public:
	// Replace the story with the file content; on error the dialogue shows why.
	// 以檔案內容取代劇情；出錯時由對話框顯示原因。
	bool load(const std::string& text);

	// Line currently on screen, or nullptr when nobody is talking.
	// 目前顯示的對白；沒人說話時為 nullptr。
	const DialogLine* line() const;

	// Number that changes whenever a new line appears.
	// 每出現新對白就改變的序號。
	int lineSerial() const;

	// Go to the next line.
	// 換下一句。
	void advance();

	// Remember which lamp the train is beside (-1 for none).
	// 記住列車旁邊是哪一盞燈（沒有則 -1）。
	void setNearbyLamp(int index);

	// Light the nearby lamp; false when there is nothing to light.
	// 點亮旁邊的燈；沒有可點的燈時回傳 false。
	bool lightNearbyLamp();

	// Light every lamp and play the ending.
	// 點亮全部的燈並播放結局。
	void finish();

	bool canLight() const;
	bool isLit(int index) const;
	int litCount() const;
	int lampCount() const;
	float lampSpot(int index) const;
	bool isComplete() const;
	const Goal& goal() const;

private:
	void play(const Conversation& conversation);

	Conversation opening;
	std::vector<Conversation> afterLamp;
	Conversation ending;
	Conversation playing;
	std::vector<float> spots;
	std::vector<bool> lamps;
	Goal lightingGoal;
	Goal doneGoal;
	int current = 0;
	int serial = 0;
	int nearby = -1;
};

}  // namespace core
