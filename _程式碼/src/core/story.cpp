// c++17 + nlohmann/json 3.12.0
// Story loading and progress.
// 劇情載入與進度。
#include "core/story.h"

#include "core/log.h"

#include <algorithm>
#include <nlohmann/json.hpp>

namespace core {
namespace {

using Json = nlohmann::json;

// Turn a JSON array of lines into a conversation.
// 把 JSON 台詞陣列轉成一段對話。
Conversation readConversation(const Json& lines, const Json& speakers) {
	Conversation conversation;
	for (const Json& item : lines) {
		const std::string who = item.at("who").get<std::string>();
		const Json& speaker = speakers.at(who);
		conversation.push_back(
		    {who, speaker.at("zh").get<std::string>(), speaker.at("en").get<std::string>(),
		     item.at("zh").get<std::string>(), item.at("en").get<std::string>()});
	}
	return conversation;
}

Goal readGoal(const Json& goal) {
	return {goal.at("zh").get<std::string>(), goal.at("en").get<std::string>()};
}

}  // namespace

bool Story::load(const std::string& text) {
	*this = Story();
	try {
		const Json file = Json::parse(text);
		const Json& speakers = file.at("speakers");
		opening = readConversation(file.at("opening"), speakers);
		for (const Json& talk : file.at("afterLamp")) {
			afterLamp.push_back(readConversation(talk, speakers));
		}
		ending = readConversation(file.at("ending"), speakers);
		spots = file.at("lampSpots").get<std::vector<float>>();
		lightingGoal = readGoal(file.at("goals").at("lighting"));
		doneGoal = readGoal(file.at("goals").at("done"));
	} catch (const Json::exception& error) {
		LOG_ERROR(std::string("story.json: ") + error.what());
		spots.clear();
		const std::string reason = error.what();
		play({{"conductor", "story.json", "story.json", "劇情檔讀取失敗：" + reason,
		       "Story file error: " + reason}});
		return false;
	}
	lamps.assign(spots.size(), false);
	play(opening);
	return true;
}

void Story::play(const Conversation& conversation) {
	playing = conversation;
	current = 0;
	++serial;
}

const DialogLine* Story::line() const {
	if (current >= static_cast<int>(playing.size())) {
		return nullptr;
	}
	return &playing[current];
}

int Story::lineSerial() const {
	return serial;
}

void Story::advance() {
	if (line() != nullptr) {
		++current;
		++serial;
	}
}

void Story::setNearbyLamp(int index) {
	nearby = index;
}

bool Story::canLight() const {
	return line() == nullptr && nearby >= 0 && nearby < lampCount() && !lamps[nearby];
}

bool Story::lightNearbyLamp() {
	if (!canLight()) {
		return false;
	}
	lamps[nearby] = true;

	// Conversations follow the number lit, so any order works.
	// 對話依已點亮數量播放，點燈順序不拘。
	if (isComplete()) {
		play(ending);
		return true;
	}
	const int index = litCount() - 1;
	if (index < static_cast<int>(afterLamp.size())) {
		play(afterLamp[index]);
	}
	return true;
}

void Story::finish() {
	lamps.assign(spots.size(), true);
	play(ending);
}

bool Story::isLit(int index) const {
	return lamps[index];
}

int Story::litCount() const {
	return static_cast<int>(std::count(lamps.begin(), lamps.end(), true));
}

int Story::lampCount() const {
	return static_cast<int>(spots.size());
}

float Story::lampSpot(int index) const {
	return spots[index];
}

bool Story::isComplete() const {
	return lampCount() > 0 && litCount() == lampCount();
}

const Goal& Story::goal() const {
	if (isComplete()) {
		return doneGoal;
	}
	return lightingGoal;
}

}  // namespace core
