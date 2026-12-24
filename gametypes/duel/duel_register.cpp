// Engine-facing part of Duel: keeps the two queue-front clients playing and
// everyone else spectating, forfeits a match a duellist leaves, rotates the
// loser to the back of the queue at the end, and draws Duel's scoreboard.
#include "g_local.h"

#include "core/join_hooks.h"
#include "core/match_hooks.h"
#include "core/match_record.h"
#include "core/player_name.h"
#include "gametypes/duel/duel_board.h"
#include "gametypes/duel/duel_queue.h"

#include <algorithm>
#include <string>
#include <unordered_set>
#include <vector>

void Duel_Frame();

namespace
{
DuelQueue queue;
// Who has asked to play (`join`, the menu's Join Queue; bots, and the last
// level's players, on arrival: core/join.h). Only they are queued.
std::unordered_set<std::string> wants;
// This level: when the match went into play, and (at intermission) who won.
gtime_t play_since;
bool was_in_play = false;
std::string winner;
gtime_t last_time;
// The match flow's two duellists, noted as the match goes live and kept
// through the intermission. While it's in play nobody takes a leaver's place:
// leaving is a forfeit.
struct Duellist
{
	std::string key;
	std::string name;
	int score = 0;
	bool bot = false;
	bool left = false; // while the match was in play
};
std::vector<Duellist> duellists;

edict_t *Slot(int i)
{
	return g_edicts + 1 + i;
}

bool IsPresent(const edict_t *ent)
{
	return ent->inuse && ent->client && ent->client->pers.connected && ent->client->pers.spawned;
}

// The queue's key for a client (core/player_name.h).
std::string Key(const edict_t *ent)
{
	return Core_PlayerKey(ent);
}

// The clients present who want to play.
std::vector<std::string> Present()
{
	std::vector<std::string> keys;
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		const edict_t *ent = Slot((int)i);
		if (IsPresent(ent) && wants.count(Key(ent)))
			keys.push_back(Key(ent));
	}
	return keys;
}

// The client a key belongs to: the present one if any (a human may have come
// back in a new slot), else the slot that last held it, for its name.
edict_t *Find(const std::string &key)
{
	edict_t *last = nullptr;
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		edict_t *ent = Slot((int)i);
		if (!ent->client || Key(ent) != key)
			continue;
		if (IsPresent(ent))
			return ent;
		last = ent;
	}
	return last;
}

// At a level change every client is marked gone and re-enters one by one (a
// human as a new connection, which can take seconds); for this long into a
// level, absent clients keep their place in the queue.
constexpr gtime_t kReturnGrace = 30_sec;

void Sync()
{
	const bool grace = level.time < kReturnGrace;
	queue.Sync(Present(), grace);
	// After the grace, someone gone is gone: back later, they ask again.
	if (!grace)
	{
		for (auto it = wants.begin(); it != wants.end();)
			it = std::find(queue.Order().begin(), queue.Order().end(), *it) == queue.Order().end() ? wants.erase(it)
			                                                                                       : std::next(it);
	}
}

bool IsPlaying(const edict_t *ent)
{
	return !ent->client->resp.spectator;
}

// Follows the match's two duellists: before anything that may take one out of
// the queue or out of play, so a leaver is still noted as one of the two.
void TrackMatch()
{
	if (!Core_Match_OwnsRules() || !Core_Match_InPlay())
	{
		if (!level.intermissiontime)
			duellists.clear();
		return;
	}
	if (duellists.empty())
	{
		for (const std::string &key : queue.Players())
			duellists.emplace_back().key = key;
	}
	for (Duellist &d : duellists)
	{
		if (d.left)
			continue;
		const edict_t *ent = Find(d.key);
		if (!ent) // gone, and someone else has the slot (both in a timeout, when no frames run)
		{
			d.left = true;
			continue;
		}
		d.name = Core_PlayerName(ent);
		d.bot = (ent->svflags & SVF_BOT) != 0;
		if (IsPresent(ent) && IsPlaying(ent))
			d.score = ent->client->resp.score;
		else
			d.left = true;
	}
}

// Whether a client should be in play: one of the match's two while it's under
// way, else the front of the queue.
bool ShouldPlay(const edict_t *ent)
{
	const std::string key = Key(ent);
	if (duellists.empty() || !Core_Match_OwnsRules() || !Core_Match_InPlay())
		return queue.IsPlayer(key);
	return wants.count(key) &&
	       std::any_of(duellists.begin(), duellists.end(), [&](const Duellist &d) { return d.key == key && !d.left; });
}

// A duellist who enters the server while their match is under way had left it.
// TrackMatch sees that at the next frame, but none runs in a timeout: without
// this, someone back before it ends would play on from a score of 0.
void NoteReturn(const edict_t *ent)
{
	if (!Core_Match_OwnsRules() || !Core_Match_InPlay())
		return;
	for (Duellist &d : duellists)
		if (d.key == Key(ent))
			d.left = true;
}

// PutClientInServer re-reads the "spectator" userinfo key (via
// ClientUserinfoChanged), so the queue's decision has to be written there or
// the next spawn undoes it (core/join_hooks.h).
void SetSpectatorInfo(edict_t *ent, bool spectator)
{
	Core_Join_SetSpectatorInfo(ent, spectator);
}

// Moves a client in or out of the game, bypassing spectator_respawn's
// password and maxspectators checks: the queue, not the player, decides.
void SetPlaying(edict_t *ent, bool playing)
{
	SetSpectatorInfo(ent, !playing);
	ent->client->pers.spectator = !playing;
	ent->client->resp.spectator = !playing;
	ent->client->resp.score = ent->client->pers.score = 0;
	ent->svflags &= ~SVF_NOCLIENT;
	PutClientInServer(ent);
	if (playing)
		gi.LocBroadcast_Print(PRINT_HIGH, "{} steps up to duel.\n", ent->client->pers.netname);
	else if (wants.count(Key(ent)))
		gi.LocBroadcast_Print(PRINT_HIGH, "{} waits in the duel queue.\n", ent->client->pers.netname);
}
} // namespace

// DMGame.ClientBegin: a bot, the last level's players and (g_auto_join) any
// newcomer join the queue (core/join.h); anyone else arrives spectating, with
// the menu's Join Queue. A newcomer who isn't in the front two spawns straight
// in as a spectator, rather than appearing in the arena for a frame.
static void Duel_ClientBegin(edict_t *ent)
{
	NoteReturn(ent);
	if (Core_Join_Plays(ent))
		wants.insert(Key(ent));
	Sync();
	const bool playing = ShouldPlay(ent);
	SetSpectatorInfo(ent, !playing);
	ent->client->pers.spectator = !playing;
	ent->client->resp.spectator = !playing;
	if (!playing && wants.count(Key(ent)))
		gi.LocBroadcast_Print(PRINT_HIGH, "{} waits in the duel queue.\n", ent->client->pers.netname);
}

bool Duel_Waiting(const edict_t *ent)
{
	return wants.count(Key(ent)) != 0;
}

// `join` / `spectate`: into the queue or out of it (out of a duel is a
// forfeit); Duel_Frame moves them in or out of play.
static bool JoinCommand(edict_t *ent, bool join)
{
	const std::string key = Key(ent);
	if (join == (wants.count(key) != 0))
	{
		gi.LocClient_Print(ent, PRINT_HIGH,
		                   join ? "You're already in the duel queue.\n" : "You're not in the duel queue.\n");
		return true;
	}
	if (join)
	{
		wants.insert(key);
		gi.LocBroadcast_Print(PRINT_HIGH, "{} joins the duel queue.\n", ent->client->pers.netname);
	}
	else
	{
		TrackMatch();
		wants.erase(key);
		queue.Leave(key);
		gi.LocBroadcast_Print(PRINT_HIGH, "{} leaves the duel queue.\n", ent->client->pers.netname);
	}
	Duel_Frame();
	return true;
}

// `queue`: who's duelling and who's next; `join` / `spectate`.
bool Duel_ClientCommand(edict_t *ent, const char *cmd)
{
	if (!Q_strcasecmp(cmd, "join") || !Q_strcasecmp(cmd, "spectate"))
		return JoinCommand(ent, !Q_strcasecmp(cmd, "join"));
	if (Q_strcasecmp(cmd, "queue"))
		return false;
	// One line each, with the name as its own argument: the client decodes a
	// lobby player's name token only then (core/player_name.h).
	int place = 0;
	for (const std::string &key : queue.Order())
	{
		const edict_t *who = Find(key);
		const bool here = who && IsPresent(who);
		const char *role = !here ? "rejoining" : place < 2 ? "duelling" : "waiting";
		gi.LocClient_Print(ent, PRINT_HIGH, "{}. {} ({})\n", G_Fmt("{}", place + 1).data(),
		                   who ? who->client->pers.netname : "?", role);
		++place;
	}
	if (!place)
		gi.LocClient_Print(ent, PRINT_HIGH, "The duel queue is empty.\n");
	return true;
}

void Duel_Install(dm_game_rt &hooks)
{
	hooks.ClientBegin = Duel_ClientBegin;
}

void Duel_Frame()
{
	if (level.time < last_time) // a new level
		winner.clear(), was_in_play = false, duellists.clear();
	last_time = level.time;
	const bool in_play = Core_Match_InPlay();
	if (in_play && !was_in_play)
		play_since = level.time;
	was_in_play = in_play;
	TrackMatch();
	Sync();
	if (level.intermissiontime)
		return;
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		edict_t *ent = Slot((int)i);
		if (!IsPresent(ent))
			continue;
		const bool should = ShouldPlay(ent);
		if (IsPlaying(ent) != should)
			SetPlaying(ent, should);
	}
}

const char *Duel_MatchOver()
{
	// A duellist left mid-match: it's a forfeit.
	int playing = 0;
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		const edict_t *ent = Slot((int)i);
		playing += IsPresent(ent) && IsPlaying(ent);
	}
	return playing < 2 ? "forfeit" : nullptr;
}

void Duel_MatchEnded()
{
	// With the match flow off, the front two as they stand.
	if (duellists.empty())
	{
		for (const std::string &key : queue.Players())
			duellists.emplace_back().key = key;
	}
	if (duellists.size() < 2)
		return;
	for (Duellist &d : duellists)
	{
		const edict_t *ent = Find(d.key);
		if (d.left || !ent)
			continue;
		d.name = Core_PlayerName(ent);
		d.score = ent->client->resp.score;
	}
	const Duellist &a = duellists[0], &b = duellists[1];
	const int lost = Duel_Loser(a.score, a.left, b.score, b.left);
	if (lost < 0)
		return;
	const Duellist &loser = duellists[lost];
	queue.Rotate(loser.key);
	winner = duellists[1 - lost].key;
	if (loser.left)
		gi.Com_PrintFmt("Duel: {} forfeits\n", loser.name);
	// The intermission's board went out before this; at intermission stock
	// resends it only when menutime is set (as a client leaving does).
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		edict_t *ent = Slot((int)i);
		if (IsPresent(ent) && ent->client->showscores)
			ent->client->menutime = level.time;
	}
	gi.Com_PrintFmt("Duel: {} {} - {} {}; next: {}\n", a.name, a.score, b.score, b.name, loser.name);
}

// A duellist who left is in the record with the score they left at: gone from
// the server, or watching (listed so already, their score cleared).
void Duel_Record(MatchRecord &record)
{
	for (const Duellist &d : duellists)
	{
		if (!d.left)
			continue;
		const edict_t *ent = Find(d.key);
		const int slot = ent && IsPresent(ent) ? (int)(ent - g_edicts) - 1 : -1;
		auto it = std::find_if(record.players.begin(), record.players.end(),
		                       [&](const MatchRecordPlayer &p) { return slot >= 0 && p.slot == slot; });
		if (it == record.players.end())
			it = record.players.insert(it, MatchRecordPlayer{});
		*it = {d.name, d.score, false, d.bot, "", slot, true};
	}
}

namespace
{
// The title's map name, safe inside the layout's quotes.
std::string MapTitle()
{
	std::string name = level.level_name[0] ? level.level_name : level.mapname;
	name.erase(std::remove(name.begin(), name.end(), '"'), name.end());
	return name;
}

// A queued player's or spectator's row.
DuelBoardWatcher Watcher(const edict_t *ent)
{
	return {(int)(ent - g_edicts) - 1, ent->client->ping};
}

// "10:00", from when the match went into play to the intermission.
std::string MatchTime()
{
	const int64_t s = std::max<int64_t>(0, (level.intermissiontime - play_since).seconds<int64_t>());
	return fmt::format("{}:{:02}", s / 60, s % 60);
}
} // namespace

bool Duel_Scoreboard(const edict_t *viewer, size_t budget, std::string &layout)
{
	DuelBoardInput in;
	in.title = "Duel on " + MapTitle();
	in.viewer = (int)(viewer - g_edicts) - 1;
	in.budget = budget;
	in.ready_up = Core_Match_ReadyUp();
	if (level.intermissiontime)
	{
		in.match_time = MatchTime();
		if (const edict_t *w = winner.empty() ? nullptr : Find(winner); w && IsPresent(w))
			in.winner = (int)(w - g_edicts) - 1;
	}
	// At intermission the match's own two: the queue has rotated by then.
	std::vector<std::string> two = queue.Players();
	if (level.intermissiontime && !duellists.empty())
	{
		two.clear();
		for (const Duellist &d : duellists)
			two.push_back(d.key);
	}
	std::unordered_set<std::string> listed;
	for (const std::string &key : two)
	{
		const edict_t *ent = Find(key);
		if (!ent || !IsPresent(ent))
			continue;
		listed.insert(key);
		DuelBoardDuellist d;
		d.slot = (int)(ent - g_edicts) - 1;
		d.score = ent->client->resp.score;
		for (const Duellist &left : duellists)
			if (left.left && left.key == key) // spectating now, their score cleared
				d.score = left.score;
		d.ping = ent->client->ping;
		d.minutes = (int)(level.time - ent->client->resp.entertime).minutes();
		d.ready = Core_Match_IsReady(ent);
		in.duellists.push_back(d);
	}
	for (const std::string &key : queue.Order())
	{
		const edict_t *ent = Find(key);
		if (listed.count(key) || !ent || !IsPresent(ent))
			continue;
		listed.insert(key);
		in.queue.push_back(Watcher(ent));
	}
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		const edict_t *ent = Slot((int)i);
		if (IsPresent(ent) && !listed.count(Key(ent)))
			in.spectators.push_back(Watcher(ent));
	}
	layout += Duel_BoardLayout(in);
	return true;
}
