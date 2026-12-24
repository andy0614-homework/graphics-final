// c++17 + glm 1.0.3
// Checks of the curve maths: C1 joints, constant speed and the request interface.
// 曲線數學檢查：C1 接點、等速與請求接口。
#include "net/lan.h"
#include "core/game.h"

#include <chrono>
#include <thread>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {

int failures = 0;

// Report one failed expectation.
// 回報一個未通過的檢查。
void expect(bool isTrue, const char* what) {
	if (!isTrue) {
		std::printf("FAIL: %s\n", what);
		++failures;
	}
}

// Tangent just before and after every control point must agree.
// 每個控制點前後的切線必須一致。
void testContinuity(core::SplineType type) {
	core::Track track;
	track.setType(type);
	const int count = static_cast<int>(track.points().size());
	for (int i = 0; i < count; ++i) {
		const float u = static_cast<float>(i);
		const glm::vec3 before = track.frameAt(u - 0.0005f).forward;
		const glm::vec3 after = track.frameAt(u + 0.0005f).forward;
		expect(glm::dot(before, after) > 0.999f, "tangent continuity at a control point");
	}
}

// Equal distances must give equal spacing along the curve.
// 相同距離應得到相同的實際間隔。
void testArcLength() {
	const core::Track track;
	const float step = 2.0f;
	for (float distance = 0.0f; distance < track.length(); distance += step) {
		const glm::vec3 from = track.frameAt(track.parameterAt(distance)).position;
		const glm::vec3 to = track.frameAt(track.parameterAt(distance + step)).position;
		expect(std::abs(glm::length(to - from) - step) < 0.1f, "arc-length spacing");
	}
}

void testRequests() {
	core::Game game;
	expect(game.handleRequest("GET", "/state", "").code == 200, "state");
	expect(game.handleRequest("PUT", "/settings", "{\"speed\":5}").code == 200, "settings");
	expect(game.handleRequest("PUT", "/settings", "not json").code == 400, "bad body");
	expect(game.handleRequest("GET", "/none", "").code == 404, "unknown path");
}

// Slow frames lower the level; a calm GPU raises it again.
// 慢幀會降級；GPU 輕鬆時再升級。
void testQuality() {
	core::QualityGovernor governor;
	for (int i = 0; i < 400; ++i) {
		governor.addSample(25.0f, 30.0f);
	}
	expect(governor.level() == 0, "slow frames reach the lowest level");
	for (int i = 0; i < 3000; ++i) {
		governor.addSample(3.0f, 16.7f);
	}
	expect(governor.level() == core::QUALITY_LEVEL_COUNT - 1, "a fast GPU reaches the top level");
	governor.setAuto(false);
	governor.setLevel(1);
	for (int i = 0; i < 600; ++i) {
		governor.addSample(30.0f, 40.0f);
	}
	expect(governor.level() == 1, "manual level is kept");
}

// Load the real story file, talk through it and finish.
// 載入實際劇情檔，走完對話與點燈。
void testStory() {
	std::ifstream file(std::filesystem::u8path(STORY_FILE), std::ios::binary);
	const std::string text((std::istreambuf_iterator<char>(file)),
	                       std::istreambuf_iterator<char>());
	core::Story story;
	expect(story.load(text), "story.json is valid");
	expect(story.line() != nullptr, "story opens with dialogue");
	expect(!story.lightNearbyLamp(), "no lamp while talking");
	while (story.line() != nullptr) {
		story.advance();
	}
	for (int i = 0; i < story.lampCount(); ++i) {
		story.setNearbyLamp(i);
		expect(story.lightNearbyLamp(), "lamp can be lit");
		while (story.line() != nullptr) {
			story.advance();
		}
	}
	expect(story.isComplete(), "all lamps lit");
	expect(!story.load("{broken"), "broken file is rejected");
	expect(story.line() != nullptr, "broken file explains itself");
}

// Enemies hurt the hero and the tower; aimed sniping clears every level.
// 敵人會打主角與燈塔；瞄準射擊能過完所有關卡。
void testCombat() {
	const core::Battlefield field{
	    {0.0f, 10.0f, -60.0f}, {0.0f, 0.0f, 0.0f}, {-4.0f, 20.0f, -34.0f}};
	core::Combat idle;
	for (int i = 0; i < 60 * 200; ++i) {
		idle.update(1.0f / 60.0f, field);
	}
	expect(idle.phase() == core::CombatPhase::Lost, "unopposed enemies win");

	core::Combat shore;
	int bites = 0;
	for (int i = 0; i < 60 * 60; ++i) {
		shore.update(1.0f / 60.0f, field);
		for (const core::CombatEvent& event : shore.takeEvents()) {
			if (event.kind == core::CombatEventKind::PersonHit) {
				++bites;
			}
		}
	}
	expect(bites > 0, "sea creatures bite the people on the beach");

	core::Combat fight;
	fight.selectWeapon(2);
	int kills = 0;
	int bosses = 0;
	int highest = 1;
	core::Battlefield ride = field;
	for (int i = 0; i < 60 * 900; ++i) {
		// The train goes round, so enemies cannot hide behind the tower forever.
		// 列車繞行，敵人無法一直躲在燈塔後。
		const float angle = i / 60.0f * 0.3f;
		const glm::vec3 next(core::LIGHTHOUSE_X + std::cos(angle) * 30.0f, 10.0f,
		                     core::LIGHTHOUSE_Z + std::sin(angle) * 30.0f);
		ride.heroMoved = next - ride.hero;
		if (i == 0) {
			ride.heroMoved = glm::vec3(0.0f);
		}
		ride.hero = next;
		fight.update(1.0f / 60.0f, ride);
		highest = std::max(highest, fight.level());
		// The player also gets a repair in every half minute.
		// 玩家大約每半分鐘修好一處電路。
		if (i % (60 * 30) == 0) {
			fight.addRailEvent(core::CombatEventKind::Repair, ride.hero);
		}
		// Ammunition boxes come by about as often.
		// 彈藥箱大約一樣頻繁。
		if (i % (60 * 30) == 60 * 15) {
			fight.resupply();
			fight.selectWeapon(2);
		}
		// A player deals with the closest visible one, lighthouse attackers first once it is worn.
		// 玩家先打看得到的最近目標，燈塔受損時攻塔的優先。
		float best = 1000.0f;
		glm::vec3 aim(0.0f);
		for (const core::Enemy& enemy : fight.enemies()) {
			const glm::vec3 to = enemy.position - ride.hero;
			const float away = glm::length(to);
			const float open = core::lighthouseDistance(ride.hero, to / away, away);
			float urgency = away;
			if (enemy.isTowerHunter && fight.towerHealth() < 220.0f) {
				urgency -= 30.0f;
			}
			if (urgency < best && open >= away) {
				best = urgency;
				aim = to;
			}
		}
		if (best < 1000.0f) {
			fight.fire(ride.hero, aim);
		}

		for (const core::CombatEvent& event : fight.takeEvents()) {
			if (event.kind == core::CombatEventKind::Kill) {
				++kills;
			}
			if (event.kind == core::CombatEventKind::BossArrive) {
				++bosses;
			}
		}
	}
	expect(highest == fight.levelCount() && kills > 30, "levels advance");
	expect(bosses == fight.levelCount(), "one boss per level");
	core::Combat rifle;
	rifle.selectWeapon(2);
	for (int i = 0; i < 60 * 60; ++i) {
		rifle.update(1.0f / 60.0f, field);
		if (rifle.weaponIndex() == 2) {
			rifle.fire(field.hero, {0.0f, 1.0f, 0.0f});
		}
	}
	expect(rifle.weaponIndex() == 0, "a dry rifle falls back to the pistol");
	expect(rifle.reserveAmmo() < 0, "the pistol never runs out");
	rifle.selectWeapon(2);
	rifle.resupply();
	expect(rifle.reserveAmmo() == 180, "an ammunition box refills the spares");
	expect(rifle.ammo() == 45, "an ammunition box loads the gun too");
	core::Combat gun;
	for (int i = 0; i < 18; ++i) {
		gun.update(0.5f, field);
		gun.fire(field.hero, {0.0f, -1.0f, 0.0f});
	}
	expect(gun.ammo() == 0 && gun.reloadLeft() > 0.0f, "empty magazine reloads");
	expect(!gun.fire(field.hero, {0.0f, -1.0f, 0.0f}), "no shot while reloading");
	gun.update(2.0f, field);
	expect(gun.ammo() == 18, "reload refills");
	fight.selectWeapon(-1);
	expect(fight.weaponIndex() == 3, "weapon index wraps");
	expect(!fight.configure("{broken"), "broken combat block is rejected");
}

// A random loop stays smooth, long and above the sea.
// 隨機軌道仍平滑、夠長、在海面上。
void testRandomTrack() {
	const core::Track first;
	for (unsigned int seed = 1; seed < 40; ++seed) {
		core::Track track;
		track.randomize(seed);
		expect(track.length() > first.length() * 1.2f, "random loop is larger");
		for (const glm::vec3& point : track.points()) {
			expect(point.y > 2.0f && point.y < 40.0f, "height in range");
		}
		const int count = static_cast<int>(track.points().size());
		bool isBroken = false;
		float lowestUp = 1.0f;
		for (int i = 0; i < count * 16; ++i) {
			const core::Frame frame = track.frameAt(i / 16.0f);
			isBroken = isBroken || track.isGapAt(i / 16.0f);
			lowestUp = std::min(lowestUp, frame.up.y);
			expect(std::abs(glm::length(frame.up) - 1.0f) < 0.01f, "unit up vector");
		}
		expect(isBroken, "random loop has a gap");
		expect(lowestUp < -0.8f, "random loop turns upside down");
		core::Track copy;
		expect(copy.fromText(track.toText()) && copy.toText() == track.toText(), "gap survives");
		for (int i = 0; i < count; ++i) {
			const float u = static_cast<float>(i);
			const glm::vec3 before = track.frameAt(u - 0.0005f).forward;
			const glm::vec3 after = track.frameAt(u + 0.0005f).forward;
			expect(glm::dot(before, after) > 0.999f, "random loop continuity");
		}
	}
}

// The speed follows the slope and stays in a safe range.
// 速度隨坡度變化且在合理範圍。
void testSpeed() {
	core::Game game;
	float slowest = 1000.0f;
	float fastest = 0.0f;
	for (int i = 0; i < 60 * 60; ++i) {
		game.update(1.0f / 60.0f);
		if (i > 600) {
			slowest = std::min(slowest, game.currentSpeed());
			fastest = std::max(fastest, game.currentSpeed());
		}
	}
	expect(slowest > 4.0f && fastest < 25.0f, "speed stays in range");
	expect(fastest - slowest > 4.0f, "speed changes with the slope");
	expect(game.handleRequest("POST", "/combat/fire", "{}").code == 409, "no shot in story mode");
	expect(game.handleRequest("PUT", "/settings", "{\"mode\":1}").code == 200, "mode");
	expect(game.handleRequest("POST", "/combat/fire", "{}").code == 400, "bad shot body");
}

// Add, move and remove control points, then save and load them.
// 控制點新增、移動、刪除，再存檔與讀檔。
void testTrackEditing() {
	core::Game game;
	const size_t count = game.track().points().size();
	expect(game.handleRequest("POST", "/track/point", "{\"after\":0}").code == 200, "add point");
	expect(game.track().points().size() == count + 1, "one more point");
	const std::string move = "{\"index\":1,\"position\":[3,9,4]}";
	expect(game.handleRequest("PUT", "/track/point", move).code == 200, "move point");
	expect(game.track().points()[1] == glm::vec3(3.0f, 9.0f, 4.0f), "moved position");

	const std::string file = "{\"path\":\"track_test.txt\"}";
	expect(game.handleRequest("POST", "/track/save", file).code == 200, "save");
	const std::string saved = game.track().toText();
	expect(game.handleRequest("DELETE", "/track/point", "{\"index\":1}").code == 200, "remove");
	expect(game.track().points().size() == count, "one point less");
	expect(game.handleRequest("POST", "/track/load", file).code == 200, "load");
	expect(game.track().toText() == saved, "loaded track equals the saved one");

	core::Track track;
	expect(!track.fromText("3\n0 0 0\n1 1 1\n2 2 2\n"), "too few points");
	expect(!track.fromText("4\n0 1 0\n"), "missing lines");
	expect(!track.fromText("4\n0 1 0\n0 1 0\n0 1 0\n0 1 0\n"), "stacked points");
	while (track.removePoint(0)) {
	}
	expect(static_cast<int>(track.points().size()) == core::MIN_POINTS, "keeps the minimum");
	expect(game.handleRequest("POST", "/track/load", "{\"path\":\"none.txt\"}").code == 400,
	       "missing file");
	std::filesystem::remove("track_test.txt");
}

}  // namespace

// Missing a broken rail hurts; pressing in time does not.
// 沒跳過斷軌會受傷；及時按鍵則成功。
void testJumps() {
	core::Track track;
	track.randomize(7);
	for (int attempt = 0; attempt < 2; ++attempt) {
		core::Jumps jumps;
		jumps.reset(track);
		int cleared = 0;
		int missed = 0;
		int blown = 0;
		float distance = 0.0f;
		for (int i = 0; i < 60 * 90; ++i) {
			distance = std::fmod(distance + 10.0f / 60.0f, track.length());
			if (attempt == 1) {
				jumps.press(distance, 10.0f);
			}
			const core::JumpResult result = jumps.update(1.0f / 60.0f, distance, 10.0f, track);
			cleared += result == core::JumpResult::Cleared;
			missed += result == core::JumpResult::Missed;
			blown += result == core::JumpResult::Exploded;
		}
		expect(blown > 0, "rails get blown up");
		if (attempt == 0) {
			expect(missed > 0 && cleared == 0, "no press means a miss");
		} else {
			expect(cleared > 0 && missed == 0, "pressing in time clears");
		}
	}
}

// Ducking passes under the beam, standing still hits it.
// 蹲下可通過橫樑，站著會撞到。
void testBeam() {
	core::Track track;
	track.randomize(7);
	for (int attempt = 0; attempt < 2; ++attempt) {
		core::Jumps jumps;
		jumps.reset(track);
		int ducked = 0;
		int bumped = 0;
		float distance = 0.0f;
		for (int i = 0; i < 60 * 90; ++i) {
			distance = std::fmod(distance + 10.0f / 60.0f, track.length());
			if (attempt == 1) {
				jumps.duck(distance, 10.0f);
			}
			const core::JumpResult result = jumps.update(1.0f / 60.0f, distance, 10.0f, track);
			ducked += result == core::JumpResult::Ducked;
			bumped += result == core::JumpResult::Bumped;
		}
		if (attempt == 0) {
			expect(bumped > 0 && ducked == 0, "standing hits the beam");
		} else {
			expect(ducked > bumped, "ducking passes the beam");
		}
	}
}

// The tower stops a shot aimed through it, and only then.
// 穿過燈塔的射線會被擋下，沒穿過則不受影響。
void testLighthouse() {
	const glm::vec3 eye(core::LIGHTHOUSE_X - 20.0f, 10.0f, core::LIGHTHOUSE_Z);
	const float through = core::lighthouseDistance(eye, {1.0f, 0.0f, 0.0f}, 100.0f);
	expect(through < 20.0f && through > 15.0f, "the tower wall stops the ray");
	expect(core::lighthouseDistance(eye, {0.0f, 0.0f, 1.0f}, 100.0f) == 100.0f, "a miss passes");
	const glm::vec3 high(eye.x, core::LIGHTHOUSE_TOP + 5.0f, eye.z);
	expect(core::lighthouseDistance(high, {1.0f, 0.0f, 0.0f}, 100.0f) == 100.0f,
	       "shots clear the roof");
}

// Forks appear, can be switched, and the box can be fixed on the faulty branch.
// 岔路會出現、可扳道，切到故障線能修好電箱。
void testFork() {
	core::Track track;
	track.randomize(7);
	core::Fork fork;
	fork.reset(track);
	int repaired = 0;
	int missed = 0;
	int entered = 0;
	int supplied = 0;
	float distance = 0.0f;
	for (int i = 0; i < 60 * 300; ++i) {
		distance = std::fmod(distance + 10.0f / 60.0f, track.length());
		const core::ForkResult result = fork.update(1.0f / 60.0f, distance, 10.0f, true, track);
		// Take turns: repair, go to the box but skip it, take the ammunition.
		// 輪流：修好、到電箱不修、去拿彈藥。
		if (result == core::ForkResult::Ahead && entered % 3 != 2) {
			expect(fork.choose(fork.faultSide()), "switch can be thrown ahead of the fork");
		}
		if (result == core::ForkResult::Entered) {
			++entered;
			expect(!fork.choose(core::FORK_RIGHT), "switch locks at the fork");
		}
		if (entered % 3 != 2) {
			repaired += fork.repair(distance, 10.0f);
		}
		missed += result == core::ForkResult::Missed;
		supplied += result == core::ForkResult::Supplied;
	}
	expect(repaired > 0 && missed > 0, "the box is fixed only from its own branch");
	expect(supplied > 0, "the other branch hands out ammunition");
}

// Host and friend on this computer: the friend sees the same fight.
// 本機開房加入：朋友看到同一場戰鬥。
void testLan() {
	core::Game host;
	core::Game guest;
	net::Lan server;
	net::Lan client;
	expect(server.host(host, true), "host listens");
	expect(client.join(guest, "127.0.0.1"), "guest connects");
	for (int i = 0; i < 60 * 12; ++i) {
		host.update(1.0f / 60.0f);
		host.takeCombatEvents();
		guest.update(1.0f / 60.0f);
		server.update(host);
		client.update(guest);
		std::this_thread::sleep_for(std::chrono::microseconds(200));
	}
	expect(client.status() == net::Status::Joined, "guest joined");
	expect(guest.seat() == 1 && guest.crew() == 2, "guest sits in the second car");
	expect(!host.combat().enemies().empty(), "host has enemies");
	const size_t seen = guest.combat().enemies().size();
	const size_t real = host.combat().enemies().size();
	expect(seen + 1 >= real && real + 1 >= seen, "guest sees the same enemies");
	expect(!host.applyGuestAction("not json"), "bad input is rejected");
	expect(!host.applyGuestAction("{\"do\":\"duck\"}", 9), "an unknown seat is rejected");
	const glm::vec3 first = host.cartFrame(0, 0.0f).position;
	const glm::vec3 second = host.cartFrame(1, 0.0f).position;
	expect(glm::length(first - second) > 10.0f, "each player has a car of their own");
	const glm::vec3 guestHero = guest.heroPosition();
	expect(glm::length(guestHero - host.heroPosition()) > 10.0f, "the guest rides elsewhere");
	client.leave(guest);
	expect(guest.role() == core::NetRole::Alone, "leaving returns to single player");
}

int main() {
	testLan();
	testFork();
	testLighthouse();
	testBeam();
	testJumps();
	testTrackEditing();
	testCombat();
	testRandomTrack();
	testSpeed();
	testStory();
	testQuality();
	testContinuity(core::SplineType::CatmullRom);
	testContinuity(core::SplineType::BSpline);
	testArcLength();
	testRequests();
	std::printf("failures: %d\n", failures);
	if (failures > 0) {
		return 1;
	}
	return 0;
}
