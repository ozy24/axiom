// Engine-facing part of the match flow (docs/design/match-flow.md): builds the
// state machine's input from the level each frame, carries out its actions,
// and handles the ready / notready commands.
#include "g_local.h"

#include "core/gametype.h"
#include "core/match.h"
#include "core/host_files.h"
#include "core/match_record.h"
#include "core/paths.h"
#include "core/player_name.h"
#include "core/stat_slots.h"
#include "g_statusbar.h"
#include "mod_identity.h"
#include "core/maps_hooks.h"
#include "core/match_hooks.h"
#include "core/movers_hooks.h"
#include "core/scoreboard_hooks.h"
#include "core/teams_hooks.h"
#include "core/join_hooks.h"
#include "core/vote_hooks.h"
#include "core/timeout_hooks.h"
#include "core/admin_hooks.h"

#include <array>
#include <optional>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>

// id's, not declared in g_local.h. A plain declaration: THINK() would register
// it for saves a second time.
void DoRespawn(edict_t *ent);

namespace
{
Match match;
bool begun = false;
bool ended_this_level = false; // the gametype's match_ended has run
std::string end_reason;        // why the match flow ended the match ("" = stock rules)
cvar_t *g_matchlog_dir;
gtime_t last_time;
std::array<bool, MAX_CLIENTS> ready{};

cvar_t *match_flow, *match_ready, *match_minplayers, *match_allow_no_humans, *match_warmup_time, *match_countdown,
    *match_overtime, *match_overtime_max;
cvar_t *g_hud_timer;

void RegisterCvars()
{
	if (match_flow)
		return;
	match_flow = gi.cvar("match_flow", "0", CVAR_NOFLAGS);
	match_ready = gi.cvar("match_ready", "1", CVAR_NOFLAGS);
	match_minplayers = gi.cvar("match_minplayers", "2", CVAR_NOFLAGS);
	match_allow_no_humans = gi.cvar("match_allow_no_humans", "0", CVAR_NOFLAGS);
	match_warmup_time = gi.cvar("match_warmup_time", "0", CVAR_NOFLAGS);
	match_countdown = gi.cvar("match_countdown", "10", CVAR_NOFLAGS);
	match_overtime = gi.cvar("match_overtime", "0", CVAR_NOFLAGS);
	match_overtime_max = gi.cvar("match_overtime_max", "0", CVAR_NOFLAGS);
	// Where finished-match records go (relative to the server's working
	// directory); empty = none.
	g_matchlog_dir = gi.cvar("g_matchlog_dir", "", CVAR_NOFLAGS);
	// The HUD's match clock, bottom left of centre; 0 = none (the match
	// still keeps time).
	g_hud_timer = gi.cvar("g_hud_timer", "1", CVAR_NOFLAGS);
}

MatchConfig ReadConfig()
{
	MatchConfig c;
	// Only deathmatch has matches; single player and coop stay stock.
	c.enabled = deathmatch->integer && match_flow->integer;
	c.ready_required = match_ready->integer != 0;
	c.min_players = match_minplayers->integer;
	c.allow_no_humans = match_allow_no_humans->integer != 0;
	c.warmup_time_ms = (int64_t)(match_warmup_time->value * 1000);
	c.countdown_ms = (int64_t)(match_countdown->value * 1000);
	c.overtime = match_overtime->integer;
	c.overtime_max_ms = (int64_t)(match_overtime_max->value * 60000);
	c.timelimit_ms = (int64_t)(timelimit->value * 60000);
	c.fraglimit = fraglimit->integer;
	// TDM and CTF run on stock's team code (Core_Gametype_PreInit): the lead
	// is the team score, and in TDM the fraglimit is too (CheckEndTDMLevel).
	c.teams = G_TeamplayEnabled();
	c.fraglimit_on_teams = teamplay->integer != 0;
	c.join_grace_ms = 10000;
	c.join_wait_ms = 30000;
	return c;
}

edict_t *ClientEdict(uint32_t i)
{
	return g_edicts + 1 + i;
}

// In the game as a player: begun (pers.spawned, set by ClientBegin), not a
// spectator, and in team modes on a team. A client that connected but never
// began - Q2REX's bots in a bot-only match - is not, so the arena reset never
// puts it in the world.
bool Playing(const edict_t *ent)
{
	return ent->inuse && ent->client && ent->client->pers.connected && ent->client->pers.spawned &&
	       !ent->client->resp.spectator && (!G_TeamplayEnabled() || ent->client->resp.ctf_team != CTF_NOTEAM);
}

MatchInput Snapshot()
{
	MatchInput in;
	in.now_ms = level.time.milliseconds();
	const GametypeDef *gt = Core_Gametype_Active();
	if (const char *reason = gt && gt->match_over ? gt->match_over() : nullptr)
	{
		in.gametype_over = true;
		in.gametype_over_reason = reason;
	}
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		const edict_t *ent = ClientEdict(i);
		if (!ent->client || !ent->client->pers.connected)
			continue;
		MatchPlayer p;
		p.id = (int)i;
		// Connected, not yet begun: loading the map (not inuse until ClientBegin).
		p.joining = !ent->client->pers.spawned && !(ent->svflags & SVF_BOT);
		if (!ent->inuse && !p.joining)
			continue;
		p.playing = Playing(ent);
		p.bot = (ent->svflags & SVF_BOT) != 0;
		// Bots can't type `ready`; they never hold a match up.
		p.ready = ready[i] || (ent->svflags & SVF_BOT);
		p.score = ent->client->resp.score;
		p.team = ent->client->resp.ctf_team == CTF_TEAM1 ? 1 : ent->client->resp.ctf_team == CTF_TEAM2 ? 2 : 0;
		in.players.push_back(p);
	}
	if (G_TeamplayEnabled())
		in.team_scores = ctf->integer ? G_TeamCaptures() : G_TeamFrags();
	return in;
}

void CenterAll(const std::string &text)
{
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		edict_t *ent = ClientEdict(i);
		if (ent->inuse && ent->client)
			gi.LocCenter_Print(ent, "{}", text.c_str());
	}
}

bool Dropped(const edict_t *ent)
{
	return ent->spawnflags.has(SPAWNFLAG_ITEM_DROPPED) || ent->spawnflags.has(SPAWNFLAG_ITEM_DROPPED_PLAYER);
}

bool Transient(const edict_t *ent)
{
	static const char
	    *const kinds[] = {"rocket",         "grenade",     "hand_grenade", "bolt",       "bfg blast",     "disint ball",
	                      "tracker",        "prox_mine",   "prox_field",   "tesla_mine", "tesla trigger", "nuke",
	                      "food_cube_trap", "pain daemon", "DelayedUse"}; // a trigger's delayed firing, still to come
	// Dropped weapons and packs; the dead's weapon, quad and DualFire carry
	// only SPAWNFLAG_ITEM_DROPPED_PLAYER (TossClientWeapon clears the other:
	// playtest 2026-11-16, a warmup railgun still there once live).
	if (ent->item && Dropped(ent))
		return true;
	if (!ent->classname)
		return false;
	for (const char *k : kinds)
	{
		if (!strcmp(ent->classname, k))
			return true;
	}
	return false;
}

// The runes are dropped items to stock, so clearing those takes them too: a
// fresh set, where the mode has them (g_allow_techs, as CTFSetupTechSpawn).
void ResetRunes()
{
	if (strcmp(g_allow_techs->string, "auto") ? !g_allow_techs->integer : !ctf->integer)
		return;
	CTFResetTech();
	int placed = 0;
	for (uint32_t i = game.maxclients + 1; i < globals.num_edicts; ++i)
	{
		const edict_t *ent = g_edicts + i;
		placed += ent->inuse && ent->item && (ent->item->flags & IF_TECH);
	}
	gi.Com_PrintFmt("Runes: {} placed\n", placed);
}

// Puts the level back to its start: no projectiles or dropped items, the
// movers (doors, plats, trains...) where they began, every map item present,
// and every player fresh at a spawn point with a zero score.
void ResetArena()
{
	gi.Com_PrintFmt("Movers: {} reset\n", Core_Movers_Reset());
	if (ctf->integer)
	{
		// Flags home first: a dropped flag is freed, a taken one shown again.
		CTFResetFlag(CTF_TEAM1);
		CTFResetFlag(CTF_TEAM2);
	}
	int dropped = 0;
	for (uint32_t i = game.maxclients + 1; i < globals.num_edicts; ++i)
	{
		edict_t *ent = g_edicts + i;
		if (ent->inuse && Transient(ent))
		{
			dropped += ent->item ? 1 : 0;
			G_FreeEdict(ent);
		}
	}
	gi.Com_PrintFmt("Items: {} dropped cleared\n", dropped);
	for (uint32_t i = game.maxclients + 1; i < globals.num_edicts; ++i)
	{
		edict_t *ent = g_edicts + i;
		if (!ent->inuse || !ent->item || Dropped(ent))
			continue;
		// Team chains (one of several items spawns) respawn once, via the master.
		if (ent->team && ent->teammaster != ent)
			continue;
		bool hidden = (ent->svflags & SVF_NOCLIENT) != 0;
		if (ent->team)
		{
			hidden = true;
			for (edict_t *m = ent; m; m = m->chain)
				hidden = hidden && (m->svflags & SVF_NOCLIENT);
		}
		if (hidden)
		{
			DoRespawn(ent);
			for (edict_t *m = ent; m; m = m->team ? m->chain : nullptr)
				m->nextthink = 0_ms; // cancel any pending respawn timer
		}
	}
	if (G_TeamplayEnabled())
		G_ResetTeamScores();
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		edict_t *ent = ClientEdict(i);
		if (!ent->inuse || !ent->client)
			continue;
		ent->client->resp.score = 0;
		if (Playing(ent))
			PutClientInServer(ent);
	}
	ResetRunes(); // last: nobody spawns holding one, so there is one of each
}

// The HUD's match status and clock (docs/design/hud.md): each text lives in a
// general configstring stock leaves free; a player's stat points at it while
// there is text, so an empty one isn't drawn.
constexpr int kStatusConfigstring = CONFIG_LAST;
constexpr int kClockConfigstring = CONFIG_LAST + 1;
static_assert(kClockConfigstring < CS_GENERAL + MAX_GENERAL, "no free general configstring");
std::string status_text; // what the configstrings hold now
std::string clock_text;

player_stat_t StatusStat()
{
	static const std::optional<int> slot = Core_StatSlots().Allocate("match_status");
	return (player_stat_t)(slot ? *slot : 0);
}

player_stat_t ClockStat()
{
	static const std::optional<int> slot = Core_StatSlots().Allocate("match_clock");
	return (player_stat_t)(slot ? *slot : 0);
}

// The HUD's big countdown digits: seconds left in the match or round countdown.
player_stat_t CountdownStat()
{
	static const std::optional<int> slot = Core_StatSlots().Allocate("match_countdown");
	return (player_stat_t)(slot ? *slot : 0);
}

// The match's limit in big digits under the scores, bottom right, as MuffMode
// (Chris, 2026-10-30): frags, captures, or rounds to win; 0 hides it.
player_stat_t LimitStat()
{
	static const std::optional<int> slot = Core_StatSlots().Allocate("match_limit");
	return (player_stat_t)(slot ? *slot : 0);
}

void Publish(int configstring, std::string &published, const std::string &text)
{
	if (text == published)
		return;
	published = text;
	gi.configstring(configstring, text.c_str());
}

void PublishHud()
{
	// With the flow off, stock's timelimit on the clock: in deathmatch under a
	// registered gametype (Rogue's stock gamerules modes stay stock).
	MatchHudText hud;
	if (match.OwnsRules())
		hud = match.HudText(Snapshot());
	else if (deathmatch->integer && Core_Gametype_Active())
		hud = Core_Match_StockHudText(level.time.milliseconds(), (int64_t)(timelimit->value * 60000));
	// An open vote takes the status's place; the clock stays (core/vote_register.cpp).
	if (std::string vote = Core_Vote_HudText(); !vote.empty())
		hud.status = std::move(vote);
	// A timeout's, over all: no vote is decided while the world stands still.
	if (const char *timeout = Core_Timeout_Status(); *timeout)
		hud.status = timeout;
	Publish(kStatusConfigstring, status_text, hud.status);
	Publish(kClockConfigstring, clock_text, hud.clock);
}

// Warmup and the countdown are free play: every frag, suicide and capture is
// undone in the frame it happens, and before any scoreboard is drawn
// (Core_Match_BeforeScoreboard).
void ZeroScores()
{
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		edict_t *ent = ClientEdict(i);
		if (ent->inuse && ent->client)
			ent->client->resp.score = 0;
	}
	if (G_TeamplayEnabled())
		G_ResetTeamScores();
}

std::string UtcNow()
{
	const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
	std::tm tm{};
#ifdef _WIN32
	gmtime_s(&tm, &t);
#else
	gmtime_r(&t, &tm);
#endif
	char buf[32];
	std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
	return buf;
}

// At intermission, with g_matchlog_dir set: one JSON record per finished match.
void WriteMatchRecord()
{
	if (!g_matchlog_dir || !*g_matchlog_dir->string)
		return;
	MatchRecord r;
	r.mod_name = MOD_NAME;
	r.mod_id = MOD_ID;
	r.mod_version = MOD_VERSION;
	r.mod_build = MOD_BUILD;
	if (const GametypeDef *gt = Core_Gametype_Active())
		r.gametype = gt->id;
	else
		r.gametype = G_Fmt("stock gamerules {}", gamerules->integer).data();
	r.ruleset = gi.cvar("g_ruleset", "", CVAR_SERVERINFO)->string;
	r.map = level.mapname;
	r.ended_at_utc = UtcNow();
	r.reason = end_reason.empty() ? "rules" : end_reason;
	r.live_ms = level.time.milliseconds() - match.LiveSinceMs();
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		const edict_t *ent = ClientEdict(i);
		if (!ent->inuse || !ent->client || !ent->client->pers.connected)
			continue;
		const ctfteam_t team = ent->client->resp.ctf_team;
		r.players.push_back({Core_PlayerName(ent), ent->client->resp.score, Playing(ent), (ent->svflags & SVF_BOT) != 0,
		                     !G_TeamplayEnabled() ? ""
		                     : team == CTF_TEAM1  ? "red"
		                     : team == CTF_TEAM2  ? "blue"
		                                          : "",
		                     (int)i});
	}
	if (const GametypeDef *gt = Core_Gametype_Active(); gt && gt->record)
		gt->record(r);
	if (G_TeamplayEnabled())
	{
		const std::array<int, 2> scores = ctf->integer ? G_TeamCaptures() : G_TeamFrags();
		r.teams = {{"red", scores[0]}, {"blue", scores[1]}};
	}
	const std::string name = Core_MatchRecord_FileName(r.ended_at_utc, r.map);
	const std::string json = Core_MatchRecord_ToJson(r);
	// A relative directory is a game path: with the engine's file access it
	// goes under the game directory, beside the saves (decision 0011).
	const std::filesystem::path dir = Core_Path(g_matchlog_dir->string);
	const std::string game_path = Core_GamePath(g_matchlog_dir->string, name);
	if (!dir.has_root_path() && !game_path.empty() && Core_HostFiles_Available())
	{
		if (Core_HostFiles_Write(game_path, json))
			gi.Com_PrintFmt("Match record: {} (game directory)\n", game_path.c_str());
		else
			gi.Com_PrintFmt("Match record: couldn't write {} (game directory)\n", game_path.c_str());
		return;
	}
	// Otherwise a plain path, relative to the server's working directory.
	std::error_code ec;
	std::filesystem::create_directories(dir, ec);
	const std::filesystem::path file = dir / Core_Path(name);
	std::ofstream out(file, std::ios::binary);
	out << json;
	if (out)
		gi.Com_PrintFmt("Match record: {}\n", Core_PathText(file));
	else
		gi.Com_PrintFmt("Match record: couldn't write {}\n", Core_PathText(file));
}

void Act(const std::vector<MatchAction> &actions)
{
	for (const MatchAction &a : actions)
	{
		switch (a.kind)
		{
		case MatchActionKind::Announce:
			CenterAll(a.text);
			break;
		case MatchActionKind::Klaxon:
			// Heard everywhere, as stock CTF plays its match countdown.
			gi.positioned_sound(world->s.origin, world, CHAN_AUTO | CHAN_RELIABLE, gi.soundindex("world/klaxon2.wav"),
			                    1, ATTN_NONE, 0);
			break;
		case MatchActionKind::Sound:
			gi.positioned_sound(world->s.origin, world, CHAN_AUTO | CHAN_RELIABLE, gi.soundindex(a.text.c_str()), 1,
			                    ATTN_NONE, 0);
			break;
		case MatchActionKind::Countdown:
			break; // shown by the HUD's big digits (Core_Match_SetStats)
		case MatchActionKind::ResetArena:
			Core_Timeout_NewMatch(); // every side has its timeout again
			ready.fill(false);       // a `ready` counts for one match: back in warmup, everyone says it again
			ResetArena();
			break;
		case MatchActionKind::EndMatch:
			end_reason = a.text;
			gi.Com_PrintFmt("Match: ended ({})\n", a.text.c_str());
			EndDMLevel();
			break;
		}
	}
}
} // namespace

void Core_Match_Frame()
{
	RegisterCvars();
	// A new level: level.time starts again from zero.
	if (!begun || level.time < last_time)
	{
		match = Match(ReadConfig());
		match.Begin(level.time.milliseconds());
		ready.fill(false);
		begun = true;
		ended_this_level = false;
		end_reason.clear();
		status_text.clear(); // configstrings start empty on a new level
		clock_text.clear();
		if (match.OwnsRules())
			gi.Com_PrintFmt("Match: {}\n", MatchStateName(match.State()));
	}
	last_time = level.time;
	// A player who stops playing isn't ready any more (one who leaves: Core_Match_Disconnect).
	for (uint32_t i = 0; i < game.maxclients; ++i)
		ready[i] = ready[i] && Playing(ClientEdict(i));
	Core_Teams_Frame();
	Core_Join_Frame();
	Core_Scoreboard_Frame();
	Core_Movers_Frame();
	Core_Vote_Frame();
	Core_Maps_Frame();
	Core_Admin_Frame();
	// Settings that change before the match starts take effect: an admin's
	// rulesets/<gametype>.cfg lands after the level has begun (the engine runs
	// queued commands when it gets to them), and so does a `set` in warmup.
	if (match.OwnsRules() && match.State() == MatchState::Warmup && !level.intermissiontime)
	{
		const MatchConfig config = ReadConfig();
		if (!(config == match.Config()))
		{
			match = Match(config);
			match.Begin(level.time.milliseconds());
			gi.Com_PrintFmt("Match: settings changed; {}\n", MatchStateName(match.State()));
		}
	}

	// The gametype's own per-frame work and end-of-match hook run whether or
	// not the match flow owns the rules (stock rules can end the level too).
	const GametypeDef *gt = deathmatch->integer ? Core_Gametype_Active() : nullptr;
	if (gt && gt->frame)
		gt->frame();
	if (deathmatch->integer && level.intermissiontime && !ended_this_level)
	{
		ended_this_level = true;
		WriteMatchRecord(); // before match_ended, which may rotate players
		if (gt && gt->match_ended)
			gt->match_ended();
	}
	if (!match.OwnsRules() || level.intermissiontime)
	{
		PublishHud();
		return;
	}

	// The limits reach a match under way too, however they were changed (a
	// `set`, a ruleset): the HUD and the scoreboard already show the new ones.
	if (const MatchConfig c = ReadConfig();
	    c.timelimit_ms != match.Config().timelimit_ms || c.fraglimit != match.Config().fraglimit)
		Core_Match_LimitsChanged();

	const MatchState before = match.State();
	const std::vector<MatchAction> actions = match.Update(Snapshot());
	if (match.State() != before)
		gi.Com_PrintFmt("Match: {} -> {}\n", MatchStateName(before), MatchStateName(match.State()));
	Act(actions);
	if (!match.ScoresCount())
		ZeroScores();
	PublishHud();
}

void Core_Match_PausedFrame()
{
	Core_Admin_Frame();
	PublishHud();
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		edict_t *ent = ClientEdict(i);
		if (!ent->inuse || !ent->client)
			continue;
		Core_Match_SetStats(ent);
		// ClientEndServerFrame's menu redraw doesn't run, and level time
		// stands still: a menu changed by a press is sent now.
		if (ent->client->menudirty && ent->client->menu)
		{
			PMenu_Do_Update(ent);
			gi.unicast(ent, true);
		}
		ent->client->menudirty = false;
	}
}

bool Core_Match_OwnsRules()
{
	return begun && match.OwnsRules();
}

// `sv readyall`, `sv readyteam red|blue`: what a passed vote does, from the console.
bool ReadyCommand(const char *cmd)
{
	const bool all = !Q_strcasecmp(cmd, "readyall");
	if (!all && Q_strcasecmp(cmd, "readyteam"))
		return false;
	const char *word = gi.argv(2);
	const int team = !Q_strcasecmp(word, "red") ? CTF_TEAM1 : !Q_strcasecmp(word, "blue") ? CTF_TEAM2 : CTF_NOTEAM;
	if (!all && (!G_TeamplayEnabled() || team == CTF_NOTEAM))
	{
		gi.Com_Print("Usage: sv readyteam red|blue (team games only)\n");
		return true;
	}
	if (!Core_Match_ReadyUp())
	{
		gi.Com_Print("There is no ready-up now.\n");
		return true;
	}
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		edict_t *ent = ClientEdict(i);
		if (Playing(ent) && (all || ent->client->resp.ctf_team == team))
			Core_Match_SetReady(ent, true, false);
	}
	if (all)
		gi.LocBroadcast_Print(PRINT_HIGH, "Everyone is ready.\n");
	else
		gi.LocBroadcast_Print(PRINT_HIGH, "{} is ready.\n", CTFTeamName(team));
	gi.Com_PrintFmt("Match: {} readied by the server\n", all ? "everyone" : CTFTeamName(team));
	return true;
}

// `sv endmatch`, `sv resetmatch`: an admin stops the match under way.
static bool StopCommand(const char *cmd)
{
	const bool end = !Q_strcasecmp(cmd, "endmatch");
	if (!end && Q_strcasecmp(cmd, "resetmatch"))
		return false;
	if (!begun || !Core_Match_OwnsRules() || !Core_Match_InPlay())
	{
		gi.Com_Print("No match is under way.\n");
		return true;
	}
	Core_Timeout_Drop(end ? "the match ended" : "the match was reset");
	if (!end)
	{
		if (Core_Match_BackToWarmup("reset by the server"))
			gi.LocBroadcast_Print(PRINT_HIGH, "The match was reset.\n");
		return true;
	}
	const MatchState before = match.State();
	const std::vector<MatchAction> actions = match.EndNow("stopped by the server");
	gi.Com_PrintFmt("Match: {} -> {}\n", MatchStateName(before), MatchStateName(match.State()));
	gi.LocBroadcast_Print(PRINT_HIGH, "The match was ended.\n");
	Act(actions);
	return true;
}

bool Core_Match_ServerCommand(const char *cmd)
{
	if (ReadyCommand(cmd) || StopCommand(cmd) || Core_Timeout_ServerCommand(cmd))
		return true;
	if (Q_strcasecmp(cmd, "match"))
		return false;
	gi.Com_PrintFmt("Match: {}\n", Core_Match_OwnsRules() ? MatchStateName(match.State()) : "off (stock rules)");
	if (G_TeamplayEnabled())
	{
		const std::array<int, 2> scores = ctf->integer ? G_TeamCaptures() : G_TeamFrags();
		gi.Com_PrintFmt("  teams: red {}, blue {}\n", scores[0], scores[1]);
	}
	Core_Timeout_PrintStatus();
	for (uint32_t i = 0; i < game.maxclients; ++i)
	{
		const edict_t *ent = ClientEdict(i);
		if (!ent->inuse || !ent->client || !ent->client->pers.connected)
			continue;
		gi.Com_PrintFmt("  {:4} {}{}\n", ent->client->resp.score, Core_PlayerName(ent).c_str(),
		                !Playing(ent)   ? " (not playing)"
		                : ent->deadflag ? " (dead)"
		                                : "");
	}
	return true;
}

void Core_Match_Statusbar(statusbar_t &sb)
{
	if (!deathmatch->integer || !StatusStat() || !ClockStat() || !CountdownStat())
		return;
	// Each in a place of its own (Chris, 2026-10-27), so either can show with
	// the other. The status top middle, in green like the clock: the row under the client's
	// 4 notify rows (10 units each from the top, scr_maxlines 4), above where
	// centre prints start (20% down, 48 units at the least); yt 43, not 40,
	// because the client draws this text about 2 units higher than the notify
	// font. The clock bottom left of centre, in green, just above the stock
	// HUD: centred halfway between the screen centre and the box's left edge
	// (xv 80, over the gap between the health icon and the ammo; cstring
	// centres on xv + 160).
	// Stock tokens only, and no `ifbit`.
	const player_stat_t status = StatusStat(), clock = ClockStat(), countdown = CountdownStat();
	sb.ifstat(status).xv(0).yt(43);
	sb.sb << "loc_stat_cstring2 " << status << ' ';
	sb.endifstat();
	sb.ifstat(clock).xv(-80).yb(-61);
	sb.sb << "loc_stat_cstring2 " << clock << ' ';
	sb.endifstat();
	// The countdown in big HUD digits, between the centre prints and the
	// crosshair. num 3 right-aligns in a 50 px field, so xv 118 centres one
	// digit; yv counts from the centred 240-high box, so it lands the same
	// distance above the crosshair at every resolution (yb -256 was off the
	// top of a 240-unit-high screen: 1440p, 4K).
	sb.ifstat(countdown).xv(118).yv(64).num(3, countdown).endifstat();
	// The limit: a third row under the two score rows bottom right, under the
	// pictures (Chris, 2026-10-30: under the digits it read as a third score).
	// num 3 right-aligns in a 50-unit field, so one 16-wide digit centres on
	// the team pictures (xr -26, 24 wide) at xr -56 and on the FFA / Duel
	// faces (xr -34, 32 wide) at xr -60.
	if (const player_stat_t limit = LimitStat())
	{
		if (G_TeamplayEnabled())
			sb.ifstat(limit).yb(-56).xr(-56).num(3, limit).endifstat();
		else if (Core_Gametype_Active())
			sb.ifstat(limit).yb(-46).xr(-60).num(3, limit).endifstat();
	}
}

void Core_Match_SetStats(edict_t *ent)
{
	if (StatusStat())
		// Not while the scoreboard is up (its limit line sits at the same
		// height; playtest 2026-11-15), except at the intermission's MATCH END.
		ent->client->ps.stats[StatusStat()] =
		    status_text.empty() || (ent->client->showscores && !level.intermissiontime) ? 0 : kStatusConfigstring;
	if (ClockStat())
		ent->client->ps.stats[ClockStat()] =
		    clock_text.empty() || (g_hud_timer && !g_hud_timer->integer) ? 0 : kClockConfigstring;
	if (CountdownStat())
		ent->client->ps.stats[CountdownStat()] = Core_Timeout_CountdownSeconds() ? Core_Timeout_CountdownSeconds()
		                                         : Core_Match_OwnsRules()
		                                             ? match.CountdownSeconds(level.time.milliseconds())
		                                             : 0;
	if (LimitStat())
	{
		const int limit = ctf->integer ? capturelimit->integer : fraglimit->integer;
		ent->client->ps.stats[LimitStat()] =
		    deathmatch->integer && Core_Match_InPlay() && !level.intermissiontime ? std::max(0, limit) : 0;
	}
}

bool Core_Match_HoldFire(const edict_t *ent)
{
	// Not the dead: fire is also the respawn button, and someone who died as
	// the countdown began was stuck until LIVE (playtest 2026-10-29).
	return Core_Match_OwnsRules() && match.HoldFire() && Playing(ent) && !ent->deadflag;
}

bool Core_Match_ClockEnd(gtime_t &end)
{
	if (!Core_Match_OwnsRules())
	{
		end = gtime_t::from_min(timelimit->value);
		return timelimit->value != 0;
	}
	const int64_t ms = match.ClockEndMs();
	end = gtime_t::from_ms(ms);
	return ms != 0;
}

bool Core_Match_ClientCommand(edict_t *ent, const char *cmd)
{
	if (Core_Timeout_ClientCommand(ent, cmd)) // time-out, time-in; no kill while paused
		return true;
	// The active gametype's own commands first (Duel's `queue`).
	if (const GametypeDef *gt = deathmatch->integer ? Core_Gametype_Active() : nullptr)
	{
		if (gt->client_command && gt->client_command(ent, cmd))
			return true;
	}

	const bool want_ready = !Q_strcasecmp(cmd, "ready");
	if (!want_ready && Q_strcasecmp(cmd, "notready"))
		return false;
	// Match flow off: stock's commands (CTF competition mode's own ready-up).
	if (!Core_Match_OwnsRules())
		return false;
	Core_Match_SetReady(ent, want_ready);
	return true;
}

bool Core_Match_Playing(const edict_t *ent)
{
	return Playing(ent);
}

bool Core_Match_ReadyUp()
{
	return Core_Match_OwnsRules() && match.Config().ready_required &&
	       (match.State() == MatchState::Warmup || match.State() == MatchState::Countdown);
}

void Core_Match_BeforeScoreboard()
{
	if (Core_Match_OwnsRules() && !match.ScoresCount() && !level.intermissiontime)
		ZeroScores();
}

bool Core_Match_Warmup()
{
	return Core_Match_OwnsRules() && match.State() == MatchState::Warmup;
}

void Core_Match_LimitsChanged()
{
	if (!begun || !match.OwnsRules())
		return;
	const MatchConfig c = ReadConfig();
	match.ChangeLimits(c.timelimit_ms, c.fraglimit, level.time.milliseconds());
}

bool Core_Match_InPlay()
{
	if (level.intermissiontime)
		return false;
	return !Core_Match_OwnsRules() || MatchStateInPlay(match.State());
}

bool Core_Match_BackToWarmup(const char *why)
{
	if (!begun || level.intermissiontime)
		return false;
	const std::vector<MatchAction> actions = match.BackToWarmup(level.time.milliseconds());
	if (actions.empty())
		return false;
	Act(actions);
	gi.Com_PrintFmt("Match: back to warmup ({})\n", why);
	return true;
}

bool Core_Match_IsReady(const edict_t *ent)
{
	// Bots can't type `ready`; the match counts them ready, and so do the boards.
	return ready[(uint32_t)(ent - g_edicts) - 1] || (ent->svflags & SVF_BOT);
}

void Core_Match_Disconnect(const edict_t *ent)
{
	ready[(uint32_t)(ent - g_edicts) - 1] = false;
}

void Core_Match_SetReady(edict_t *ent, bool want_ready, bool announce)
{
	if (match.State() != MatchState::Warmup && match.State() != MatchState::Countdown)
	{
		if (announce)
			gi.LocClient_Print(ent, PRINT_HIGH, "There is no match warmup.\n");
		return;
	}
	if (!Playing(ent))
	{
		if (announce)
			gi.LocClient_Print(ent, PRINT_HIGH, "Join the game first.\n");
		return;
	}
	const uint32_t slot = (uint32_t)(ent - g_edicts) - 1;
	if (ready[slot] != want_ready)
	{
		ready[slot] = want_ready;
		if (announce)
			gi.LocBroadcast_Print(PRINT_HIGH, want_ready ? "{} is ready.\n" : "{} is not ready.\n",
			                      ent->client->pers.netname);
	}
}
