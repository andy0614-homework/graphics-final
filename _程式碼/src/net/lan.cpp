// c++17 + Winsock 2
// Non-blocking sockets; data from the network is never trusted.
// 非阻塞 socket；網路來的資料一律不信任。
#include "net/lan.h"

#include "core/log.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

namespace net {
namespace {

constexpr size_t MAX_INCOMING = 256 * 1024;
constexpr size_t MAX_OUTGOING = 1024 * 1024;
// A snapshot every other frame is about 30 per second.
// 每兩幀送一次快照，約每秒 30 次。
constexpr int SNAPSHOT_EVERY = 2;

}  // namespace

#ifdef _WIN32

namespace {

SOCKET toSocket(std::uintptr_t handle) {
	return static_cast<SOCKET>(handle);
}

void makeNonBlocking(SOCKET handle) {
	u_long isOn = 1;
	ioctlsocket(handle, FIONBIO, &isOn);
	const char isNoDelay = 1;
	setsockopt(handle, IPPROTO_TCP, TCP_NODELAY, &isNoDelay, sizeof(isNoDelay));
}

sockaddr_in makeAddress(std::uint32_t host) {
	sockaddr_in address{};
	address.sin_family = AF_INET;
	address.sin_port = htons(static_cast<u_short>(DEFAULT_PORT));
	address.sin_addr.s_addr = host;
	return address;
}

}  // namespace

Lan::~Lan() {
	closeAll();
	if (isStarted) {
		WSACleanup();
	}
}

bool Lan::startSockets() {
	if (!isStarted) {
		WSADATA data;
		isStarted = WSAStartup(MAKEWORD(2, 2), &data) == 0;
	}
	return isStarted;
}

void Lan::closeAll() {
	for (const Peer& peer : peers) {
		closesocket(toSocket(peer.handle));
	}
	peers.clear();
	if (hasListener) {
		closesocket(toSocket(listener));
		hasListener = false;
	}
	state = Status::Off;
}

bool Lan::host(core::Game& game, bool isLocalOnly) {
	leave(game);
	state = Status::Failed;
	if (!startSockets()) {
		return false;
	}
	const SOCKET handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (handle == INVALID_SOCKET) {
		return false;
	}
	std::uint32_t from = htonl(INADDR_ANY);
	if (isLocalOnly) {
		from = htonl(INADDR_LOOPBACK);
	}
	const sockaddr_in address = makeAddress(from);
	if (bind(handle, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0 ||
	    listen(handle, MAX_GUESTS) != 0) {
		LOG_ERROR("cannot listen, error " + std::to_string(WSAGetLastError()));
		closesocket(handle);
		return false;
	}
	makeNonBlocking(handle);
	listener = handle;
	hasListener = true;
	state = Status::Hosting;
	game.startHosting();
	return true;
}

bool Lan::join(core::Game& game, const std::string& address) {
	leave(game);
	state = Status::Failed;
	in_addr target{};
	if (!startSockets() || inet_pton(AF_INET, address.c_str(), &target) != 1) {
		return false;
	}
	const SOCKET handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (handle == INVALID_SOCKET) {
		return false;
	}
	makeNonBlocking(handle);
	const sockaddr_in server = makeAddress(target.s_addr);
	if (connect(handle, reinterpret_cast<const sockaddr*>(&server), sizeof(server)) != 0 &&
	    WSAGetLastError() != WSAEWOULDBLOCK) {
		closesocket(handle);
		return false;
	}
	peers.push_back({handle, 0, "", ""});
	state = Status::Connecting;
	return true;
}

void Lan::leave(core::Game& game) {
	const bool wasShared = game.role() != core::NetRole::Alone;
	closeAll();
	if (wasShared) {
		game.leaveNetwork();
	}
}

void Lan::acceptGuests() {
	const SOCKET handle = accept(toSocket(listener), nullptr, nullptr);
	if (handle == INVALID_SOCKET) {
		return;
	}
	// Take the lowest free car.
	// 坐最前面的空車廂。
	bool isTaken[MAX_GUESTS + 1] = {};
	for (const Peer& peer : peers) {
		isTaken[peer.seat] = true;
	}
	int seat = 1;
	while (seat <= MAX_GUESTS && isTaken[seat]) {
		++seat;
	}
	if (seat > MAX_GUESTS) {
		closesocket(handle);
		return;
	}
	makeNonBlocking(handle);
	peers.push_back({handle, seat, "", "{\"seat\":" + std::to_string(seat) + "}\n"});
	LOG_INFO("guest joined, seat " + std::to_string(seat));
}

bool Lan::receive(Peer& peer, std::vector<std::string>& lines) {
	char chunk[8192];
	while (true) {
		const int count = recv(toSocket(peer.handle), chunk, sizeof(chunk), 0);
		if (count > 0) {
			peer.incoming.append(chunk, static_cast<size_t>(count));
			if (peer.incoming.size() > MAX_INCOMING) {
				return false;
			}
			continue;
		}
		if (count == 0 || WSAGetLastError() != WSAEWOULDBLOCK) {
			return false;
		}
		break;
	}
	size_t end = peer.incoming.find('\n');
	while (end != std::string::npos) {
		lines.push_back(peer.incoming.substr(0, end));
		peer.incoming.erase(0, end + 1);
		end = peer.incoming.find('\n');
	}
	return true;
}

bool Lan::flush(Peer& peer) {
	while (!peer.outgoing.empty()) {
		const int sent = send(toSocket(peer.handle), peer.outgoing.data(),
		                      static_cast<int>(peer.outgoing.size()), 0);
		if (sent <= 0) {
			// A slow friend is kept until the backlog grows too large.
			// 網路慢的朋友先保留，積太多才中斷。
			return WSAGetLastError() == WSAEWOULDBLOCK && peer.outgoing.size() < MAX_OUTGOING;
		}
		peer.outgoing.erase(0, static_cast<size_t>(sent));
	}
	return true;
}

void Lan::updateHost(core::Game& game) {
	acceptGuests();
	std::string snapshot;
	++frames;
	if (frames % SNAPSHOT_EVERY == 0) {
		snapshot = game.exportSnapshot() + "\n";
	}
	std::vector<Peer> alive;
	for (Peer& peer : peers) {
		std::vector<std::string> lines;
		bool isAlive = receive(peer, lines);
		for (const std::string& line : lines) {
			game.applyGuestAction(line, peer.seat);
		}
		peer.outgoing += snapshot;
		isAlive = isAlive && flush(peer);
		if (!isAlive) {
			closesocket(toSocket(peer.handle));
			continue;
		}
		alive.push_back(peer);
	}
	peers = alive;
	game.setCrew(1 + static_cast<int>(peers.size()));
}

bool Lan::isConnected(bool& isFailed) const {
	const SOCKET handle = toSocket(peers.front().handle);
	fd_set writable;
	fd_set broken;
	FD_ZERO(&writable);
	FD_ZERO(&broken);
	FD_SET(handle, &writable);
	FD_SET(handle, &broken);
	timeval now{0, 0};
	select(0, nullptr, &writable, &broken, &now);
	isFailed = FD_ISSET(handle, &broken) != 0;
	return FD_ISSET(handle, &writable) != 0;
}

void Lan::updateGuest(core::Game& game) {
	Peer& host = peers.front();
	if (state == Status::Connecting) {
		bool isFailed = false;
		if (isConnected(isFailed)) {
			state = Status::Joined;
			game.startGuest();
		} else if (isFailed) {
			closeAll();
			state = Status::Failed;
		}
		return;
	}
	for (const std::string& action : game.takeGuestActions()) {
		host.outgoing += action + "\n";
	}
	std::vector<std::string> lines;
	const bool isAlive = receive(host, lines);
	for (const std::string& line : lines) {
		game.importSnapshot(line);
	}
	if (!isAlive || !flush(host)) {
		leave(game);
		state = Status::Failed;
	}
}

void Lan::update(core::Game& game) {
	if (state == Status::Hosting) {
		updateHost(game);
	} else if (!peers.empty()) {
		updateGuest(game);
	}
}

std::vector<std::string> Lan::addresses() const {
	std::vector<std::string> found;
	char name[256] = "";
	addrinfo hints{};
	hints.ai_family = AF_INET;
	addrinfo* list = nullptr;
	if (gethostname(name, sizeof(name)) != 0 || getaddrinfo(name, nullptr, &hints, &list) != 0) {
		return found;
	}
	for (const addrinfo* item = list; item != nullptr; item = item->ai_next) {
		char text[INET_ADDRSTRLEN] = "";
		const sockaddr_in* address = reinterpret_cast<const sockaddr_in*>(item->ai_addr);
		inet_ntop(AF_INET, &address->sin_addr, text, sizeof(text));
		found.push_back(text);
	}
	freeaddrinfo(list);
	return found;
}

#else

// Multiplayer is only built for Windows.
// 多人連線目前只支援 Windows。
Lan::~Lan() = default;
bool Lan::host(core::Game&, bool) {
	state = Status::Failed;
	return false;
}
bool Lan::join(core::Game&, const std::string&) {
	state = Status::Failed;
	return false;
}
void Lan::leave(core::Game&) {
}
void Lan::update(core::Game&) {
}
std::vector<std::string> Lan::addresses() const {
	return {};
}

#endif

Status Lan::status() const {
	return state;
}

int Lan::guests() const {
	if (state != Status::Hosting) {
		return 0;
	}
	return static_cast<int>(peers.size());
}

}  // namespace net
