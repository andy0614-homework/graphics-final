// c++17 + Winsock 2
// Same-network multiplayer: one line of JSON per message over TCP.
// 同區網多人連線：TCP 上一行一則 JSON 訊息。
#pragma once

#include "core/game.h"

#include <cstdint>
#include <string>
#include <vector>

namespace net {

constexpr int DEFAULT_PORT = 27015;
// The train has four cars: the host and three friends.
// 列車四節：房主加三位朋友。
constexpr int MAX_GUESTS = 3;

enum class Status { Off, Hosting, Connecting, Joined, Failed };

class Lan {
public:
	~Lan();

	// Wait for friends; isLocalOnly accepts this computer only (tests).
	// 等朋友加入；isLocalOnly 只接受本機（測試用）。
	bool host(core::Game& game, bool isLocalOnly = false);
	// Connect to the host at an IPv4 address.
	// 以 IPv4 位址連到房主。
	bool join(core::Game& game, const std::string& address);
	void leave(core::Game& game);

	// Accept, send and receive without ever waiting; call once per frame.
	// 收發皆不等待；每幀呼叫一次。
	void update(core::Game& game);

	Status status() const;
	int guests() const;
	// IPv4 addresses of this computer, to tell friends.
	// 本機的 IPv4 位址，告訴朋友用。
	std::vector<std::string> addresses() const;

private:
	struct Peer {
		std::uintptr_t handle;
		int seat;
		std::string incoming;
		std::string outgoing;
	};

	bool startSockets();
	void acceptGuests();
	bool receive(Peer& peer, std::vector<std::string>& lines);
	bool flush(Peer& peer);
	void updateHost(core::Game& game);
	void updateGuest(core::Game& game);
	bool isConnected(bool& isFailed) const;
	void closeAll();

	std::vector<Peer> peers;
	std::uintptr_t listener = 0;
	bool hasListener = false;
	bool isStarted = false;
	int frames = 0;
	Status state = Status::Off;
};

}  // namespace net
