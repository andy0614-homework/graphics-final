// c++17
// The script of "The Last Lighthouse Line".
// 《最後一班燈塔列車》劇本。
#include "core/story.h"

namespace core {
namespace {

#define CONDUCTOR "列車長　阿燈", "Conductor Ember"
#define PASSENGER "你", "You"
#define KEEPER "守塔人　汐婆婆", "Keeper Marea"

// Conversation ranges: opening, one per lamp, then the ending.
// 對話區段：開場、每盞燈一段、結局。
const DialogLine SCRIPT[] = {
    // 0..3 opening 開場
    {CONDUCTOR, "歡迎搭乘最後一班燈塔列車。太陽下山以後，這片海就沒有光了。",
     "Welcome aboard the last Lighthouse Line. After sunset, this sea has no light left."},
    {PASSENGER, "燈塔呢？遠遠看起來還立著。",
     "What about the lighthouse? It still looks like it is standing."},
    {CONDUCTOR, "立著，但是睡著了。要沿路點亮五盞海燈，它才會醒。",
     "Standing, but asleep. Light the five sea lamps along the way and it will wake."},
    {CONDUCTOR, "列車經過燈旁邊時，按 E 就能點燈。錯過也沒關係，我們再繞一圈。",
     "When we pass a lamp, press E to light it. Miss one and we simply go round again."},
    // 4..5 first lamp 第一盞
    {CONDUCTOR, "第一盞亮了。以前每到這時候，漁船會按兩聲喇叭打招呼。",
     "That is the first. Boats used to sound their horns twice right about now."},
    {PASSENGER, "現在聽不到了嗎？", "And now they do not?"},
    // 6..7 second lamp 第二盞
    {CONDUCTOR, "汐婆婆每天替這些燈擦玻璃，擦了四十年。",
     "Marea polished the glass of these lamps every day for forty years."},
    {CONDUCTOR, "去年冬天，她說眼睛看不清楚，就沒有再出門了。",
     "Last winter she said her eyes had dimmed, and stopped going out."},
    // 8..9 third lamp 第三盞
    {PASSENGER, "島上的屋子還亮著窗。", "The houses on the islands still have lit windows."},
    {CONDUCTOR, "他們在等。只是沒有人想當第一個說出口。",
     "They are waiting. No one wants to be the first to say it."},
    // 10..11 fourth lamp 第四盞
    {CONDUCTOR, "快到最高點了，抓緊扶手！", "Nearly at the top. Hold on tight!"},
    {PASSENGER, "從這裡看得到整片海。", "From up here I can see the whole sea."},
    // 12..15 ending 結局
    {CONDUCTOR, "五盞都亮了。看燈塔。", "All five are lit. Look at the lighthouse."},
    {KEEPER, "……是誰點的燈？亮到我在床上都看見了。",
     "...Who lit the lamps? So bright I could see them from my bed."},
    {PASSENGER, "是最後一班列車的乘客。", "A passenger on the last train."},
    {KEEPER, "那就不是最後一班了。明天傍晚，記得再來。",
     "Then it was not the last train. Come back tomorrow evening."},
};

#undef CONDUCTOR
#undef PASSENGER
#undef KEEPER

constexpr int OPENING_END = 4;
constexpr int LINES_PER_LAMP = 2;
constexpr int ENDING_FIRST = 12;
constexpr int ENDING_END = 16;

}  // namespace

Story::Story() {
	play(0, OPENING_END);
}

void Story::play(int first, int last) {
	current = first;
	end = last;
}

const DialogLine* Story::line() const {
	if (current >= end) {
		return nullptr;
	}
	return &SCRIPT[current];
}

int Story::lineIndex() const {
	return current;
}

void Story::finish() {
	lamps.fill(true);
	play(ENDING_FIRST, ENDING_END);
}

void Story::advance() {
	if (current < end) {
		++current;
	}
}

void Story::setNearbyLamp(int index) {
	nearby = index;
}

bool Story::canLight() const {
	return line() == nullptr && nearby >= 0 && !lamps[nearby];
}

bool Story::lightNearbyLamp() {
	if (!canLight()) {
		return false;
	}
	lamps[nearby] = true;

	// Conversations follow the number lit, so any order works.
	// 對話依已點亮數量播放，點燈順序不拘。
	if (isComplete()) {
		play(ENDING_FIRST, ENDING_END);
		return true;
	}
	const int first = OPENING_END + (litCount() - 1) * LINES_PER_LAMP;
	play(first, first + LINES_PER_LAMP);
	return true;
}

bool Story::isLit(int index) const {
	return lamps[index];
}

int Story::litCount() const {
	int count = 0;
	for (bool isOn : lamps) {
		if (isOn) {
			++count;
		}
	}
	return count;
}

bool Story::isComplete() const {
	return litCount() == LAMP_COUNT;
}

}  // namespace core
