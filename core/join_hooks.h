// Arriving players' hooks into id's code (each a marked one-line call) and
// into the mod's own (docs/design/joining.md).
#pragma once

struct edict_t;

// From ClientBeginDeathmatch, before stock's team assignment: where a client
// arriving goes. Spectating (FFA, Duel) or on no team, with the Tab menu
// opening; or into play, on their team from the last level.
void Core_Join_Begin(edict_t *ent);

// The decision Core_Join_Begin took for `ent`: into play (for Duel's queue).
bool Core_Join_Plays(const edict_t *ent);

// Every server frame, from Core_Match_Frame: remembers who is playing (for
// the next level) and opens the menu for new arrivals.
void Core_Join_Frame();

// `join` / `spectate`; true if handled. From ClientCommand, before id's
// chain (after the gametype's own, so Duel's queue answers them there).
bool Core_Join_ClientCommand(edict_t *ent, const char *cmd);

// `sv spectate <player>`: the server moves a player out of play, in any
// gametype (a team game: off the team's roster, as a captain's teamkick;
// Duel: a duellist in a match under way sends it back to warmup). True if
// handled. `sv setteam <player> red|blue`: onto a team, not past a lock.
// From ServerCommand.
bool Core_Join_ServerCommand(const char *cmd);

// The same from the Tab menu.
void Core_Join_Run(edict_t *ent, bool join);

// From CTFObserver: a team game's player is about to stop playing, by their
// own choice or not. Alive in a match under way, they die first, as with
// `kill` and a change of team.
void Core_Join_LeaveTeam(edict_t *ent);

// FFA and Duel: in or out of play, as the `spectator` userinfo key drives
// it. The key is written here, as PutClientInServer re-reads it.
void Core_Join_SetSpectator(edict_t *ent, bool spectator);
void Core_Join_SetSpectatorInfo(edict_t *ent, bool spectator); // the key alone

// From the end of ClientUserinfoChanged: the userinfo a KEX client sends has
// no `spectator` key, so the server's decision (above) is put back.
void Core_Join_UserinfoChanged(edict_t *ent);
