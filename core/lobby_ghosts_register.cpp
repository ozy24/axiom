// Engine-facing part of the ghost player removal (core/lobby_ghosts.h): reads
// the stock game's own lobby object, and calls the PlayFab functions the game
// ships but never uses.
#include "g_local.h"

#include "core/known_program.h"
#include "core/lobby_ghosts.h"
#include "core/lobby_ghosts_hooks.h"
#include "platform/program_code.h"

#include <chrono>
#include <cstring>

namespace
{
// In the known build, from the start of the image.
constexpr size_t kManagerPointer = 0x17ddae8;
constexpr size_t kPlayFabLobbyClass = 0x5a78e0;
constexpr size_t kPlayFabPlayerType = 0x1758b08;

// In the multiplayer manager.
constexpr size_t kManagerLobby = 0xf8;

// In the PlayFab lobby.
constexpr size_t kLobbyPlayers = 0x008;
constexpr size_t kLobbyHandle = 0x068;
constexpr size_t kLobbyJoining = 0x0a0;
constexpr size_t kLobbyNetwork = 0x460;
constexpr size_t kLobbyState = 0x4d0;
constexpr size_t kLobbyFlags = 0x506;
constexpr uint32_t kLobbyRunning = 2;
constexpr uint8_t kLobbyIsHost = 1;

// In a list, and in a player on one.
constexpr size_t kListLength = 0x0c;
constexpr size_t kPlayerType = 0x08;
constexpr size_t kPlayerId = 0x90;
constexpr uint32_t kMostPlayers = 256;

struct EntityKey
{
	const char *id;
	const char *type;
};

using GetMembers = int32_t (*)(void *lobby, uint32_t *count, const EntityKey **members);
using GetOwner = int32_t (*)(void *lobby, const EntityKey **owner);
using GetStatus = int32_t (*)(void *lobby, const EntityKey *member, uint32_t *connected);
using Remove = int32_t (*)(void *lobby, const EntityKey *member, bool prevent_rejoin, void *context);

template <typename T> T Read(const uint8_t *at, size_t offset)
{
	T value;
	std::memcpy(&value, at + offset, sizeof(value));
	return value;
}

template <typename T> T Function(const char *name)
{
	return reinterpret_cast<T>(Platform_LoadedFunction("PlayFabMultiplayerWin.dll", name));
}

// The PlayFab ids of the players on one of the lobby's lists.
void AddIds(const uint8_t *image, const uint8_t *list, std::vector<std::string> &ids)
{
	const auto *cells = Read<const uint8_t *>(list, 0);
	const auto length = Read<uint32_t>(list, kListLength);
	if (!cells || length > kMostPlayers)
		return;
	for (uint32_t i = 0; i < length; i++)
	{
		const auto *cell = Read<const uint8_t *>(cells, i * sizeof(void *));
		const auto *player = cell ? Read<const uint8_t *>(cell, 0) : nullptr;
		if (!player || Read<uint32_t>(player, kPlayerType) != Read<uint32_t>(image, kPlayFabPlayerType))
			continue;
		const char *id = Read<const char *>(player, kPlayerId);
		if (id && id[0] == 'P' && id[1] == 'F' && id[2])
			ids.emplace_back(id + 2);
	}
}

// The online lobby this game is hosting, or null.
const uint8_t *HostedLobby(const uint8_t *image)
{
	const auto *manager = Read<const uint8_t *>(image, kManagerPointer);
	const auto *lobby = manager ? Read<const uint8_t *>(manager, kManagerLobby) : nullptr;
	if (!lobby || Read<const uint8_t *>(lobby, 0) != image + kPlayFabLobbyClass)
		return nullptr;
	if (!Read<void *>(lobby, kLobbyHandle) || !Read<void *>(lobby, kLobbyNetwork) ||
	    Read<uint32_t>(lobby, kLobbyState) != kLobbyRunning || !(Read<uint8_t>(lobby, kLobbyFlags) & kLobbyIsHost))
		return nullptr;
	return lobby;
}

LobbyGhosts ghosts;
void *last_handle = nullptr;
bool reported = false;

void Look(const uint8_t *image, double now)
{
	const uint8_t *lobby = HostedLobby(image);
	void *handle = lobby ? Read<void *>(lobby, kLobbyHandle) : nullptr;
	if (handle != last_handle)
	{
		ghosts.Clear();
		last_handle = handle;
		reported = false;
	}
	if (!handle)
		return;

	static const auto get_members = Function<GetMembers>("PFLobbyGetMembers");
	static const auto get_owner = Function<GetOwner>("PFLobbyGetOwner");
	static const auto get_status = Function<GetStatus>("PFLobbyGetMemberConnectionStatus");
	static const auto remove = Function<Remove>("PFLobbyForceRemoveMember");
	if (!get_members || !get_owner || !get_status || !remove)
		return;

	uint32_t count = 0;
	const EntityKey *keys = nullptr;
	const EntityKey *owner = nullptr;
	if (get_members(handle, &count, &keys) < 0 || (count && !keys) || get_owner(handle, &owner) < 0 || !owner ||
	    !owner->id)
		return;

	std::vector<std::string> connected;
	AddIds(image, lobby + kLobbyPlayers, connected);
	AddIds(image, lobby + kLobbyJoining, connected);

	std::vector<LobbyMember> members;
	bool found_self = false;
	for (uint32_t i = 0; i < count; i++)
	{
		LobbyMember member;
		member.id = keys[i].id ? keys[i].id : "";
		member.connected = std::find(connected.begin(), connected.end(), member.id) != connected.end();
		found_self |= member.connected && member.id == owner->id;
		uint32_t status = 1;
		member.service_gone = !member.connected && get_status(handle, &keys[i], &status) >= 0 && status == 0;
		members.push_back(member);
	}
	if (!reported)
	{
		reported = true;
		gi.Com_PrintFmt("Lobby: watching for ghost players ({} in the lobby, {} connected{})\n", count,
		                connected.size(), found_self ? "" : "; this host not among them, so nobody is removed");
	}

	for (const std::string &id : ghosts.Sweep(now, owner->id, members))
		for (uint32_t i = 0; i < count; i++)
			if (keys[i].id && id == keys[i].id)
			{
				// Free to come straight back, if there was somebody after all.
				const int32_t result = remove(handle, &keys[i], false, nullptr);
				if (result < 0)
					gi.Com_PrintFmt("Lobby: couldn't remove a ghost player ({:#x})\n", static_cast<uint32_t>(result));
				else
					gi.Com_Print("Lobby: removed a ghost player, who had no connection to this game\n");
				break;
			}
}
} // namespace

void Core_LobbyGhosts_Frame()
{
	static size_t size = 0;
	static const uint8_t *image = Platform_ProgramImage(size);
	static const bool known = Core_KnownProgram(image, size);
	static double next = 0;
	static bool told = false;
	if (game.maxclients <= 1)
		return;
	if (!known)
	{
		if (image && !told)
			gi.Com_Print("Lobby: not a game version this knows, ghost players are left alone\n");
		told = true;
		return;
	}
	const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	if (now < next)
		return;
	next = now + kGhostSweepSeconds;
	if (gi.cvar("g_remove_ghost_players", "1", CVAR_NOFLAGS)->integer)
		Look(image, now);
	else
		ghosts.Clear(); // the waits start over if it's turned on again
}
