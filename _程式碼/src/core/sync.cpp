// c++17 + glm 1.0.3 + nlohmann/json 3.12.0
// Multiplayer: the host describes the shared train, guests copy it.
// 多人：房主描述共用列車的狀態，朋友照抄。
#include "core/game.h"
#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

namespace core {
namespace {

using Json = nlohmann::json;

// Events kept while waiting for the next snapshot.
// 等待下一次快照時最多保留的事件數。
constexpr size_t MAX_PENDING = 256;

Json point(const glm::vec3& value) {
	return Json::array({value.x, value.y, value.z});
}

glm::vec3 toPoint(const Json& value) {
	return {value.at(0).get<float>(), value.at(1).get<float>(), value.at(2).get<float>()};
}

}  // namespace

NetRole Game::role() const {
	return netRole;
}

int Game::seat() const {
	return ownSeat;
}

int Game::crew() const {
	return crewSize;
}

void Game::setCrew(int count) {
	crewSize = std::clamp(count, 1, SEAT_COUNT);
}

void Game::startHosting() {
	netRole = NetRole::Host;
	ownSeat = 0;
	pending.clear();
	// Everyone starts a fresh shooting game together.
	// 大家一起從頭開始射擊模式。
	playMode = GameMode::Shooting;
	isRunning = true;
	fight.reset();
	resetRails();
}

void Game::startGuest() {
	netRole = NetRole::Guest;
	playMode = GameMode::Shooting;
	isRunning = true;
	fight.reset();
	fight.isMirror = true;
	outbox.clear();
}

void Game::leaveNetwork() {
	netRole = NetRole::Alone;
	ownSeat = 0;
	crewSize = 1;
	pending.clear();
	outbox.clear();
	fight.isMirror = false;
	fight.reset();
	resetRails();
}

std::vector<std::string> Game::takeGuestActions() {
	std::vector<std::string> taken;
	taken.swap(outbox);
	return taken;
}

bool Game::applyGuestAction(const std::string& text, int seat) {
	if (seat <= 0 || seat >= SEAT_COUNT) {
		return false;
	}
	try {
		const Json action = Json::parse(text);
		const std::string name = action.at("do").get<std::string>();
		if (name == "jump") {
			pressJump(seat);
			return true;
		}
		if (name == "duck") {
			carts[seat].rails.duck(cartDistance(seat), currentSpeed());
			return true;
		}
		if (name == "repair") {
			pressRepair(seat);
			return true;
		}
		if (name == "left" || name == "right") {
			int side = FORK_LEFT;
			if (name == "right") {
				side = FORK_RIGHT;
			}
			throwSwitch(seat, side);
			return true;
		}
		if (name != "fire" || !isRunning) {
			return false;
		}
		const int weapon = action.at("weapon").get<int>();
		if (weapon < 0 || weapon >= static_cast<int>(fight.weapons().size())) {
			return false;
		}
		const glm::vec3 origin = toPoint(action.at("origin"));
		const glm::vec3 direction = toPoint(action.at("direction"));
		if (!(glm::length(direction) > 0.001f) || !std::isfinite(glm::length(origin))) {
			return false;
		}
		fight.remoteShot(weapon, origin, glm::normalize(direction));
		return true;
	} catch (const Json::exception& error) {
		LOG_WARN(std::string("bad guest action: ") + error.what());
		return false;
	}
}

void Game::rememberEvents(const std::vector<CombatEvent>& events) {
	for (const CombatEvent& event : events) {
		// Gunshots and reloads stay with the player who made them.
		// 槍聲與換彈只屬於動手的玩家。
		const bool isPrivate =
		    event.kind == CombatEventKind::Shot || event.kind == CombatEventKind::Reload;
		if (!isPrivate && pending.size() < MAX_PENDING) {
			pending.push_back(event);
		}
	}
}

std::string Game::exportSnapshot() {
	Json enemies = Json::array();
	for (const Enemy& enemy : fight.flock) {
		enemies.push_back({enemy.id, enemy.type, point(enemy.position), enemy.health, enemy.age,
		                   enemy.isHurt, enemy.isTowerHunter, enemy.windUp, enemy.fullHealth,
		                   enemy.victim});
	}
	Json events = Json::array();
	for (const CombatEvent& event : pending) {
		events.push_back({static_cast<int>(event.kind), point(event.position), point(event.from),
		                  event.type, event.damage, event.isCritical, event.seat});
	}
	pending.clear();
	Json cars = Json::array();
	for (const Cart& cart : carts) {
		const Jumps& rails = cart.rails;
		const Fork& split = cart.split;
		cars.push_back({{rails.blown.start, rails.blown.end, rails.jump.start, rails.jump.end,
		                 rails.beam, rails.ducking, rails.isArmed, rails.isBraced},
		                {split.begin, split.fault, split.chosen, split.isLocked, split.isGapped,
		                 split.isDone, split.taps, split.hasPicked}});
	}
	const Json state = {
	    {"track", coaster.toText()},
	    {"train", {distance, velocity, throttle, isRunning, crewSize}},
	    {"fight",
		 {static_cast<int>(fight.stage), fight.hero, fight.tower, fight.current, fight.quota,
		  fight.seaQuota, fight.isBossWaiting, fight.streak, fight.broken}},
	    {"beach", fight.beach},
	    {"enemies", enemies},
	    {"events", events},
	    {"cars", cars},
	};
	return state.dump();
}

bool Game::importSnapshot(const std::string& text) {
	try {
		const Json state = Json::parse(text);
		if (state.contains("seat")) {
			ownSeat = std::clamp(state.at("seat").get<int>(), 0, SEAT_COUNT - 1);
			return true;
		}
		const std::string loop = state.at("track").get<std::string>();
		if (loop != coaster.toText() && coaster.fromText(loop)) {
			resetRails();
		}
		const Json& train = state.at("train");
		distance = std::fmod(std::fabs(train.at(0).get<float>()), coaster.length());
		velocity = train.at(1).get<float>();
		throttle = train.at(2).get<float>();
		isRunning = train.at(3).get<bool>();
		// Never trust a count used as an array bound.
		// 拿來當陣列上限的數字不能照單全收。
		crewSize = std::clamp(train.at(4).get<int>(), 1, SEAT_COUNT);
		parameter = coaster.parameterAt(distance);

		const Json& values = state.at("fight");
		const int level = values.at(3).get<int>();
		if (level != fight.current) {
			fight.refill();
		}
		fight.stage = static_cast<CombatPhase>(values.at(0).get<int>());
		fight.hero = values.at(1).get<float>();
		fight.tower = values.at(2).get<float>();
		fight.current = level;
		fight.quota = values.at(4).get<int>();
		fight.seaQuota = values.at(5).get<int>();
		fight.isBossWaiting = values.at(6).get<bool>();
		fight.streak = values.at(7).get<int>();
		fight.broken = values.at(8).get<int>();
		const auto beach = state.at("beach").get<std::vector<float>>();
		if (beach.size() == fight.beach.size()) {
			fight.beach = beach;
		}

		const int typeCount = static_cast<int>(fight.types.size());
		fight.flock.clear();
		for (const Json& item : state.at("enemies")) {
			const int type = item.at(1).get<int>();
			const int victim = item.at(9).get<int>();
			if (type < 0 || type >= typeCount || victim >= BEACH_PEOPLE) {
				continue;
			}
			fight.flock.push_back({item.at(0).get<int>(), type, toPoint(item.at(2)),
			                       item.at(3).get<float>(), item.at(4).get<float>(),
			                       item.at(5).get<bool>(), item.at(6).get<bool>(),
			                       item.at(7).get<float>(), item.at(8).get<float>(), victim});
		}
		for (const Json& item : state.at("events")) {
			const int kind = item.at(0).get<int>();
			const int type = item.at(3).get<int>();
			// Hit and kill events name an enemy type; reject unknown ones.
			// 命中與擊落事件帶敵人種類，未知的丟掉。
			if (kind < 0 || kind > static_cast<int>(CombatEventKind::Supply) || type < 0) {
				continue;
			}
			const bool isEnemyEvent = kind == static_cast<int>(CombatEventKind::Hit) ||
			                          kind == static_cast<int>(CombatEventKind::Kill);
			if (isEnemyEvent && type >= typeCount) {
				continue;
			}
			const int seat = item.at(6).get<int>();
			if (seat >= 0 && seat != ownSeat) {
				continue;
			}
			if (static_cast<CombatEventKind>(kind) == CombatEventKind::Supply) {
				fight.resupply();
			}
			fight.events.push_back({static_cast<CombatEventKind>(kind), toPoint(item.at(1)),
			                        toPoint(item.at(2)), type, item.at(4).get<float>(),
			                        item.at(5).get<bool>(), seat});
		}
		const Json& cars = state.at("cars");
		for (int i = 0; i < SEAT_COUNT; ++i) {
			Jumps& rails = carts[i].rails;
			Fork& split = carts[i].split;
			const Json& rail = cars.at(i).at(0);
			const Json& fork = cars.at(i).at(1);
			const float forkStart = fork.at(0).get<float>();
			if (forkStart != split.begin) {
				++split.changes;
			}
			split.begin = forkStart;
			split.fault = fork.at(1).get<int>();
			split.chosen = fork.at(2).get<int>();
			split.isLocked = fork.at(3).get<bool>();
			split.isGapped = fork.at(4).get<bool>();
			split.isDone = fork.at(5).get<bool>();
			split.taps = fork.at(6).get<int>();
			split.hasPicked = fork.at(7).get<bool>();

			const float blownStart = rail.at(0).get<float>();
			const float beam = rail.at(4).get<float>();
			// A change of the rails means the mesh must be rebuilt.
			// 鐵軌有變化就要重建網格。
			if (blownStart != rails.blown.start || beam != rails.beam) {
				++rails.changes;
			}
			rails.blown = {blownStart, rail.at(1).get<float>()};
			rails.jump = {rail.at(2).get<float>(), rail.at(3).get<float>()};
			rails.beam = beam;
			rails.ducking = rail.at(5).get<float>();
			rails.isArmed = rail.at(6).get<bool>();
			rails.isBraced = rail.at(7).get<bool>();
		}

		return true;
	} catch (const Json::exception& error) {
		LOG_WARN(std::string("bad snapshot: ") + error.what());
		return false;
	}
}

}  // namespace core
