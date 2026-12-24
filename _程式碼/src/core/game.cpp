// c++17 + nlohmann/json 3.12.0
// Train motion and request routing.
// 列車運動與請求分派。
#include "core/game.h"

#include "core/log.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>

namespace core {

using Json = nlohmann::json;

namespace {

constexpr float LAMP_REACH = 13.0f;
constexpr float LAMP_SIDE = 3.4f;

// Height above the highest rail, used so the speed never reaches zero.
// 高於最高軌道的高度，讓速度不會歸零。
constexpr float ENERGY_TOP = 30.0f;
// Crawl while defending, so aiming stays comfortable.
// 守塔時慢速前進，瞄準才不暈。
constexpr float DEFEND_SPEED = 3.5f;
// Top speed while aiming with motion comfort on.
// 防暈開啟時，射擊中的最高車速。
constexpr float AIMING_SPEED = 8.0f;
const glm::vec3 TOWER_TARGET(LIGHTHOUSE_X, 20.0f, LIGHTHOUSE_Z);
constexpr float SLOW_PACE = 0.4f;
constexpr float PACE_RATE = 3.0f;
// Matches where the fork keys appear on screen.
// 與畫面出現岔路按鍵的時機一致。
constexpr float SLOW_FORK = 0.55f;
constexpr float REFERENCE_SPEED = 11.0f;
constexpr float SOFT_GRAVITY = 6.0f;
constexpr float SOFT_ACCELERATION = 4.5f;
constexpr float WILD_GRAVITY = 10.0f;
constexpr float WILD_ACCELERATION = 10.0f;

}  // namespace

void Game::updateGuestTrain(float seconds) {
	// Glide between snapshots so the ride stays smooth.
	// 兩次快照之間自行滑行，畫面才順。
	distance = std::fmod(distance + currentSpeed() * seconds, coaster.length());
	parameter = coaster.parameterAt(distance);
	fight.updateMirror(seconds);
}

void Game::update(float seconds) {
	if (netRole == NetRole::Guest) {
		updateGuestTrain(seconds);
		return;
	}
	tale.setNearbyLamp(nearbyLamp());
	updateThrottle(seconds);
	if (!isRunning) {
		return;
	}
	updatePace(seconds);
	seconds *= pace;
	glm::vec3 before[SEAT_COUNT];
	for (int i = 0; i < SEAT_COUNT; ++i) {
		before[i] = heroAt(i);
	}
	updateSpeed(seconds);

	const float step = velocity * throttle * seconds;
	if (isArcLength) {
		distance = std::fmod(distance + step, coaster.length());
		parameter = coaster.parameterAt(distance);
	} else {
		// Without arc-length, the parameter advances evenly instead.
		// 關閉弧長時，改為參數等速前進。
		const float count = static_cast<float>(coaster.points().size());
		parameter = std::fmod(parameter + step * count / coaster.length(), count);
	}
	if (playMode == GameMode::Shooting) {
		updateRails(seconds);
		Battlefield field{
		    heroAt(0), heroAt(0) - before[0], TOWER_TARGET, cartFrame(0, 0.0f).forward, {}};
		for (int i = 1; i < crewSize; ++i) {
			field.friends.push_back({heroAt(i), heroAt(i) - before[i], cartFrame(i, 0.0f).forward});
		}
		fight.update(seconds, field);
	}
}

// Slow the world while a key is asked for. Alone only: it would slow friends too.
// 要按鍵時放慢世界；僅限單人，否則會拖慢別人。
void Game::updatePace(float seconds) {
	const float choosing = forkPrompt();
	// Slow only until a side is picked.
	// 選好邊就恢復速度。
	const bool isChoosing = choosing > 0.0f && choosing < SLOW_FORK && !fork().isPicked();
	const bool isAsked =
	    jumpPrompt() > 0.0f || duckPrompt() > 0.0f || repairPrompt() > 0.0f || isChoosing;
	float wanted = 1.0f;
	if (playMode == GameMode::Shooting && crewSize == 1 && isAsked) {
		wanted = SLOW_PACE;
	}
	// Ease in and out; a sudden jolt causes motion sickness.
	// 緩進緩出，突然變速會暈。
	const float step = PACE_RATE * seconds;
	pace += std::clamp(wanted - pace, -step, step);
}

void Game::updateRails(float seconds) {
	const bool isOver = fight.phase() == CombatPhase::Won || fight.phase() == CombatPhase::Lost;
	if (!isArcLength || isOver) {
		return;
	}
	for (int i = 0; i < crewSize; ++i) {
		updateCart(i, seconds);
	}
}

void Game::updateCart(int cart, float seconds) {
	updateFork(cart, seconds);
	Jumps& rails = carts[cart].rails;
	const JumpResult result = rails.update(seconds, cartDistance(cart), currentSpeed(), coaster);
	if (result == JumpResult::Exploded) {
		const float middle = rails.blownStart() + 4.0f;
		const glm::vec3 spot = coaster.frameAt(coaster.parameterAt(middle)).position;
		fight.addRailEvent(CombatEventKind::Explosion, spot, cart);
	} else if (result == JumpResult::Cleared) {
		fight.addRailEvent(CombatEventKind::JumpGood, heroAt(cart), cart);
	} else if (result == JumpResult::BeamAhead) {
		fight.addRailEvent(CombatEventKind::Beam, heroAt(cart), cart);
	} else if (result == JumpResult::Ducked) {
		fight.addRailEvent(CombatEventKind::Ducked, heroAt(cart), cart);
	} else if (result == JumpResult::Bumped || result == JumpResult::Missed) {
		fight.addRailEvent(CombatEventKind::JumpMiss, heroAt(cart), cart);
	}
}

void Game::updateFork(int cart, float seconds) {
	Jumps& rails = carts[cart].rails;
	Fork& split = carts[cart].split;
	const ForkResult result =
	    split.update(seconds, cartDistance(cart), currentSpeed(), rails.isEmpty(), coaster);
	rails.hold(split.isActive() || split.isBusy());
	if (result == ForkResult::Ahead) {
		fight.addRailEvent(CombatEventKind::ForkAhead, heroAt(cart), cart);
	}
	if (result == ForkResult::Supplied) {
		fight.addRailEvent(CombatEventKind::Supply, heroAt(cart), cart);
		// Guests refill when this event reaches them.
		// 朋友端收到事件時自己補彈。
		if (cart == ownSeat) {
			fight.resupply();
		}
	}
	if (result == ForkResult::Missed && fight.faults() > 0) {
		fight.addRailEvent(CombatEventKind::RepairMissed, heroAt(cart), cart);
	}
	const bool isFaultBranch = split.side() == split.faultSide();
	if (result == ForkResult::Entered && isFaultBranch && split.hasGap()) {
		rails.breakAt(split.gapStart(), split.gapEnd());
	}
}

Response Game::pressJump(int cart) {
	if (playMode != GameMode::Shooting ||
	    !carts[cart].rails.press(cartDistance(cart), currentSpeed())) {
		return {409, Json{{"error", "nothing to jump"}}.dump()};
	}
	fight.addRailEvent(CombatEventKind::Jump, heroAt(cart), cart);
	return combatResponse();
}

Response Game::pressRepair(int cart) {
	if (playMode != GameMode::Shooting ||
	    !carts[cart].split.repair(cartDistance(cart), currentSpeed())) {
		return {409, Json{{"error", "nothing to repair"}}.dump()};
	}
	// The circuit is back only after the last tap.
	// 敲完最後一下電路才接回。
	if (!carts[cart].split.isFixed()) {
		return combatResponse();
	}
	// Everyone hears that a circuit is back.
	// 電路接回來要讓大家都知道。
	fight.addRailEvent(CombatEventKind::Repair, heroAt(cart));
	return combatResponse();
}

float Game::repairPrompt() const {
	if (playMode != GameMode::Shooting) {
		return 0.0f;
	}
	return carts[ownSeat].split.repairPrompt(cartDistance(ownSeat), currentSpeed());
}

void Game::resetRails() {
	for (Cart& cart : carts) {
		cart.rails.reset(coaster);
		cart.split.reset(coaster);
	}
}

Response Game::throwSwitch(int cart, int side) {
	if (playMode != GameMode::Shooting || !carts[cart].split.choose(side)) {
		return {409, Json{{"error", "no switch ahead"}}.dump()};
	}
	return combatResponse();
}

const Fork& Game::fork() const {
	return carts[ownSeat].split;
}

float Game::forkPrompt() const {
	if (playMode != GameMode::Shooting) {
		return 0.0f;
	}
	return carts[ownSeat].split.prompt(cartDistance(ownSeat), currentSpeed());
}

float Game::jumpPrompt() const {
	if (playMode != GameMode::Shooting) {
		return 0.0f;
	}
	return carts[ownSeat].rails.prompt(cartDistance(ownSeat), currentSpeed());
}

float Game::duckPrompt() const {
	if (playMode != GameMode::Shooting) {
		return 0.0f;
	}
	return carts[ownSeat].rails.beamPrompt(cartDistance(ownSeat), currentSpeed());
}

const Jumps& Game::jumps() const {
	return carts[ownSeat].rails;
}

int Game::railsRevision() const {
	// The counters only grow; the seat keeps two cars from matching.
	// 計數只增不減；加上座號避免兩台車撞號。
	return jumps().revision() + fork().revision() + ownSeat * 100000;
}

float Game::cartDistance(int cart) const {
	const float length = coaster.length();
	const float apart = length / SEAT_COUNT * static_cast<float>(cart);
	return std::fmod(distance - apart + length, length);
}

glm::vec3 Game::heroAt(int cart) const {
	const Frame head = cartFrame(cart, 0.0f);
	return head.position + head.up * 2.2f;
}

const Track& Game::track() const {
	return coaster;
}

void Game::updateSpeed(float seconds) {
	if (!isAutoSpeed) {
		velocity = speed;
		return;
	}
	float gravity = WILD_GRAVITY;
	float limit = WILD_ACCELERATION;
	if (isComfortOn) {
		gravity = SOFT_GRAVITY;
		limit = SOFT_ACCELERATION;
	}
	// Energy conservation: height turns into speed.
	// 能量守恆：高度換成速度。
	const float drop = std::max(ENERGY_TOP - trainFrame(0.0f).position.y, 0.0f);
	float wanted = speed / REFERENCE_SPEED * std::sqrt(16.0f + 2.0f * gravity * drop);
	if (playMode == GameMode::Shooting && fight.phase() != CombatPhase::Rush) {
		wanted = DEFEND_SPEED;
	}
	if (playMode == GameMode::Shooting && isComfortOn) {
		wanted = std::min(wanted, AIMING_SPEED);
	}
	const float change = limit * seconds;
	velocity += std::clamp(wanted - velocity, -change, change);
}

void Game::updateThrottle(float seconds) {
	float wanted = 1.0f;
	if (tale.canLight()) {
		wanted = 0.45f;
	}
	if (tale.line() != nullptr) {
		wanted = 0.0f;
	}
	// The story waits while the player is fighting.
	// 射擊時劇情暫停，不影響車速。
	if (playMode == GameMode::Shooting) {
		wanted = 1.0f;
	}
	const float change = 1.6f * seconds;
	throttle += std::clamp(wanted - throttle, -change, change);
}

int Game::nearbyLamp() const {
	const glm::vec3 head = trainFrame(0.0f).position;
	for (int i = 0; i < tale.lampCount(); ++i) {
		if (glm::length(lampPosition(i) - head) < LAMP_REACH) {
			return i;
		}
	}
	return -1;
}

glm::vec3 Game::lampPosition(int index) const {
	const float travelled = tale.lampSpot(index) * coaster.length();
	const Frame frame = coaster.frameAt(coaster.parameterAt(travelled));
	return frame.position + frame.right * LAMP_SIDE + glm::vec3(0.0f, 1.2f, 0.0f);
}

GameMode Game::mode() const {
	return playMode;
}

const Combat& Game::combat() const {
	return fight;
}

glm::vec3 Game::heroPosition() const {
	return heroAt(ownSeat);
}

glm::vec3 Game::towerPosition() const {
	return TOWER_TARGET;
}

std::vector<CombatEvent> Game::takeCombatEvents() {
	const std::vector<CombatEvent> events = fight.takeEvents();
	if (netRole == NetRole::Host) {
		rememberEvents(events);
	}
	// Another player's warnings stay off this screen.
	// 別人的提示不顯示在這台畫面上。
	std::vector<CombatEvent> mine;
	for (const CombatEvent& event : events) {
		if (event.seat < 0 || event.seat == ownSeat) {
			mine.push_back(event);
		}
	}
	return mine;
}

float Game::currentSpeed() const {
	if (!isRunning) {
		return 0.0f;
	}
	return velocity * throttle;
}

bool Game::isComfort() const {
	return isComfortOn;
}

Response Game::combatResponse() const {
	const Json state = {
	    {"level", fight.level()},         {"phase", static_cast<int>(fight.phase())},
	    {"health", fight.heroHealth()},   {"tower", fight.towerHealth()},
	    {"remaining", fight.remaining()}, {"weapon", fight.weaponIndex()},
	    {"ammo", fight.ammo()},           {"reserve", fight.reserveAmmo()},
	};
	return {200, state.dump()};
}

Response Game::fireWeapon(const std::string& body) {
	if (playMode != GameMode::Shooting || !isRunning) {
		return {409, Json{{"error", "not in shooting mode or paused"}}.dump()};
	}
	try {
		const Json ray = Json::parse(body);
		const auto origin = ray.at("origin").get<std::array<float, 3>>();
		const auto direction = ray.at("direction").get<std::array<float, 3>>();
		const bool isFired = fight.fire(glm::vec3(origin[0], origin[1], origin[2]),
		                                glm::vec3(direction[0], direction[1], direction[2]));
		if (isFired && netRole == NetRole::Guest) {
			const Json action = {{"do", "fire"},
			                     {"weapon", fight.weaponIndex()},
			                     {"origin", origin},
			                     {"direction", direction}};
			outbox.push_back(action.dump());
		}
	} catch (const Json::exception& error) {
		LOG_ERROR("bad shot body '" + body + "': " + error.what());
		return {400, Json{{"error", "bad body"}}.dump()};
	}
	return combatResponse();
}

Response Game::selectWeapon(const std::string& body) {
	try {
		fight.selectWeapon(Json::parse(body).at("index").get<int>());
	} catch (const Json::exception& error) {
		LOG_ERROR("bad weapon body '" + body + "': " + error.what());
		return {400, Json{{"error", "bad body"}}.dump()};
	}
	return combatResponse();
}

Response Game::newTrack(const std::string& body) {
	try {
		coaster.randomize(Json::parse(body).at("seed").get<unsigned int>());
	} catch (const Json::exception& error) {
		LOG_ERROR("bad track body '" + body + "': " + error.what());
		return {400, Json{{"error", "bad body"}}.dump()};
	}
	distance = 0.0f;
	parameter = 0.0f;
	resetRails();
	return stateResponse();
}

void Game::rewrapTrain() {
	resetRails();
	distance = std::fmod(distance, coaster.length());
	if (isArcLength) {
		parameter = coaster.parameterAt(distance);
		return;
	}
	parameter = std::fmod(parameter, static_cast<float>(coaster.points().size()));
}

Response Game::trackResponse() const {
	Json points = Json::array();
	for (const glm::vec3& point : coaster.points()) {
		points.push_back({point.x, point.y, point.z});
	}
	return {200, Json{{"points", points}}.dump()};
}

Response Game::editPoint(const std::string& method, const std::string& body) {
	bool isDone = false;
	try {
		const Json request = Json::parse(body);
		if (method == "POST") {
			isDone = coaster.insertPoint(request.at("after").get<int>());
		} else if (method == "PUT") {
			const auto spot = request.at("position").get<std::array<float, 3>>();
			isDone = coaster.movePoint(request.at("index").get<int>(),
			                           glm::vec3(spot[0], spot[1], spot[2]));
		} else if (method == "DELETE") {
			isDone = coaster.removePoint(request.at("index").get<int>());
		}
	} catch (const Json::exception& error) {
		LOG_ERROR("bad point body '" + body + "': " + error.what());
		return {400, Json{{"error", "bad body"}}.dump()};
	}
	if (!isDone) {
		return {409, Json{{"error", "point cannot be changed"}}.dump()};
	}
	rewrapTrain();
	return trackResponse();
}

Response Game::saveTrack(const std::string& body) {
	try {
		const std::string path = Json::parse(body).at("path").get<std::string>();
		std::ofstream file(std::filesystem::u8path(path), std::ios::binary);
		file << coaster.toText();
		file.close();
		if (!file) {
			LOG_ERROR("cannot write track file " + path);
			return {500, Json{{"error", "cannot write file"}}.dump()};
		}
	} catch (const Json::exception& error) {
		LOG_ERROR("bad save body '" + body + "': " + error.what());
		return {400, Json{{"error", "bad body"}}.dump()};
	}
	return trackResponse();
}

Response Game::loadTrack(const std::string& body) {
	try {
		const std::string path = Json::parse(body).at("path").get<std::string>();
		std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
		const std::string text((std::istreambuf_iterator<char>(file)),
		                       std::istreambuf_iterator<char>());
		if (!coaster.fromText(text)) {
			LOG_ERROR("cannot load track file " + path);
			return {400, Json{{"error", "bad track file"}}.dump()};
		}
	} catch (const Json::exception& error) {
		LOG_ERROR("bad load body '" + body + "': " + error.what());
		return {400, Json{{"error", "bad body"}}.dump()};
	}
	distance = 0.0f;
	parameter = 0.0f;
	resetRails();
	return trackResponse();
}

RenderStyle Game::renderStyle() const {
	return style;
}

const Story& Game::story() const {
	return tale;
}

Response Game::storyResponse() const {
	Json state = {
	    {"talking", tale.line() != nullptr},
	    {"canLight", tale.canLight()},
	    {"lit", tale.litCount()},
	    {"total", tale.lampCount()},
	    {"goal", {{"zh", tale.goal().chinese}, {"en", tale.goal().english}}},
	    {"complete", tale.isComplete()},
	};
	const DialogLine* line = tale.line();
	if (line != nullptr) {
		state["portrait"] = line->portrait;
		state["line"] = tale.lineSerial();
		state["speaker"] = {{"zh", line->speakerChinese}, {"en", line->speakerEnglish}};
		state["text"] = {{"zh", line->textChinese}, {"en", line->textEnglish}};
	}
	return {200, state.dump()};
}

bool Game::loadStory(const std::string& content) {
	fight.configure(content);
	return tale.load(content);
}

QualitySettings Game::quality() const {
	return governor.settings();
}

void Game::addFrameTiming(float gpuMilliseconds, float frameMilliseconds) {
	const int previous = governor.level();
	governor.addSample(gpuMilliseconds, frameMilliseconds);
	if (governor.level() != previous) {
		LOG_INFO("quality level " + std::to_string(governor.level()) + ", gpu ms " +
		         std::to_string(governor.gpuMilliseconds()) + ", frame ms " +
		         std::to_string(frameMilliseconds));
	}
}

Frame Game::trainFrame(float offsetBehind) const {
	return cartFrame(ownSeat, offsetBehind);
}

Frame Game::cartFrame(int cart, float offsetBehind) const {
	if (isArcLength) {
		const float place = cartDistance(cart) - offsetBehind;
		const Cart& own = carts[cart];
		Frame frame = coaster.frameAt(coaster.parameterAt(place));
		// Follow the chosen branch of a fork.
		// 沿著選定的岔路支線走。
		own.split.shift(frame, place, own.split.side());
		// The rider sits lower while ducking.
		// 蹲下時乘客位置降低。
		const float height = own.rails.lift(place) - own.rails.crouch() * 1.1f;
		frame.position += frame.up * height;
		return frame;
	}
	const float count = static_cast<float>(coaster.points().size());
	const float behind = offsetBehind + coaster.length() / SEAT_COUNT * static_cast<float>(cart);
	return coaster.frameAt(parameter - behind * count / coaster.length());
}

Response Game::handleRequest(const std::string& method, const std::string& path,
                             const std::string& body) {
	// A shared train cannot be switched or edited.
	// 連線中不能切模式或改軌道。
	const bool isTrackWrite = method != "GET" && path.rfind("/track", 0) == 0;
	const bool isModeChange = path == "/settings" && body.find("\"mode\"") != std::string::npos;
	if (netRole != NetRole::Alone && (isTrackWrite || isModeChange)) {
		return {409, Json{{"error", "not while connected"}}.dump()};
	}
	if (netRole == NetRole::Guest &&
	    (path == "/combat/jump" || path == "/combat/duck" || path == "/combat/left" ||
	     path == "/combat/right" || path == "/combat/repair")) {
		const std::string move = path.substr(path.rfind('/') + 1);
		outbox.push_back(Json{{"do", move}}.dump());
		return combatResponse();
	}
	if (method == "GET" && path == "/state") {
		return stateResponse();
	}
	if (method == "PUT" && path == "/settings") {
		return applySettings(body);
	}
	if (method == "GET" && path == "/story") {
		return storyResponse();
	}
	if (method == "POST" && path == "/story/advance") {
		tale.advance();
		return storyResponse();
	}
	if (method == "POST" && path == "/story/light") {
		if (!tale.lightNearbyLamp()) {
			return {409, Json{{"error", "no lamp in reach"}}.dump()};
		}
		return storyResponse();
	}
	if (method == "POST" && path == "/story/finale") {
		tale.finish();
		return storyResponse();
	}
	if (method == "GET" && path == "/combat") {
		return combatResponse();
	}
	if (method == "POST" && path == "/combat/fire") {
		return fireWeapon(body);
	}
	if (method == "POST" && path == "/combat/reload") {
		fight.reload();
		return combatResponse();
	}
	if (method == "POST" && path == "/combat/duck") {
		carts[ownSeat].rails.duck(cartDistance(ownSeat), currentSpeed());
		return combatResponse();
	}
	if (method == "POST" && path == "/combat/repair") {
		return pressRepair(ownSeat);
	}
	if (method == "POST" && path == "/combat/left") {
		return throwSwitch(ownSeat, FORK_LEFT);
	}
	if (method == "POST" && path == "/combat/right") {
		return throwSwitch(ownSeat, FORK_RIGHT);
	}
	if (method == "POST" && path == "/combat/jump") {
		return pressJump(ownSeat);
	}
	if (method == "POST" && path == "/combat/weapon") {
		return selectWeapon(body);
	}
	if (method == "POST" && path == "/track/random") {
		return newTrack(body);
	}
	if (method == "GET" && path == "/track") {
		return trackResponse();
	}
	if (path == "/track/point") {
		return editPoint(method, body);
	}
	if (method == "POST" && path == "/track/save") {
		return saveTrack(body);
	}
	if (method == "POST" && path == "/track/load") {
		return loadTrack(body);
	}
	if (method == "POST" && path == "/combat/restart") {
		fight.reset();
		return combatResponse();
	}
	return {404, Json{{"error", "endpoint not found: " + path}}.dump()};
}

Response Game::stateResponse() const {
	const Json state = {
	    {"running", isRunning},
	    {"arcLength", isArcLength},
	    {"speed", speed},
	    {"currentSpeed", currentSpeed()},
	    {"autoSpeed", isAutoSpeed},
	    {"comfort", isComfortOn},
	    {"mode", static_cast<int>(playMode)},
	    {"bspline", coaster.type() == SplineType::BSpline},
	    {"length", coaster.length()},
	    {"quality", governor.level()},
	    {"style", static_cast<int>(style)},
	    {"autoQuality", governor.isAuto()},
	    {"gpuMs", governor.gpuMilliseconds()},
	};
	return {200, state.dump()};
}

Response Game::applySettings(const std::string& body) {
	try {
		const Json settings = Json::parse(body);
		isRunning = settings.value("running", isRunning);
		isArcLength = settings.value("arcLength", isArcLength);
		speed = settings.value("speed", speed);
		isAutoSpeed = settings.value("autoSpeed", isAutoSpeed);
		isComfortOn = settings.value("comfort", isComfortOn);
		if (settings.contains("mode")) {
			const int wanted = std::clamp(settings.at("mode").get<int>(), 0, 1);
			playMode = static_cast<GameMode>(wanted);
			fight.reset();
			resetRails();
			isRunning = true;
		}
		if (settings.contains("autoQuality")) {
			governor.setAuto(settings.at("autoQuality").get<bool>());
		}
		if (settings.contains("style")) {
			const int wanted = std::clamp(settings.at("style").get<int>(), 0, STYLE_COUNT - 1);
			style = static_cast<RenderStyle>(wanted);
		}
		if (settings.contains("quality")) {
			governor.setLevel(settings.at("quality").get<int>());
		}
		if (settings.contains("bspline")) {
			SplineType type = SplineType::CatmullRom;
			if (settings.at("bspline").get<bool>()) {
				type = SplineType::BSpline;
			}
			coaster.setType(type);
			resetRails();
		}
	} catch (const Json::exception& error) {
		LOG_ERROR("bad settings body '" + body + "': " + error.what());
		return {400, Json{{"error", "bad body"}}.dump()};
	}
	return stateResponse();
}

}  // namespace core
