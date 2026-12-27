# Status

_Updated at the end of every session. Last update: 2026-12-27 (fixes for games hosted in the stock client)._

## In progress: listen-host fixes (branch `feature/listen-host-fixes`)
- All four written and seen working in the retail game with simulated
  players (decision 0031 has the numbers). On by default.
- Waiting for: one real player joining over the internet (speed through the
  relay, textures on the walls of a custom map, not removed as a ghost).
  Then the PR.
- Next: the Cue II session reviews it for cue2's base/.

## Current phase: preparing the first public release

Phase 4's code is done; its M4 checklist (a human gate) is not. Phase 6
(downstream builds) is done; Phase 5 (full stats) is not part of the first
release: match records stay at schema `q2game-match/0`. Release steps are
in AGENTS.md (Workflow, Releases).

## Phase 2b, part 1 (match flow) done
- `core/match.*` state machine (24 unit-test cases) and adapter: warmup,
  ready/notready, countdown, live (timelimit from LIVE), overtime (sudden
  death or N min), intermission. Off by default: `match_flow 0` is stock,
  so tiers 1-3 keep proving stock behaviour.
- Arena reset at LIVE: projectiles and dropped items removed, map items
  respawned, scores zeroed, players respawned. Doors/plats not reset yet.
- Harness tier 5. Bots keep fighting after the reset (7 kills in the minute
  after LIVE vs 10 in a stock minute, checked by hand).

## Phase 2b, part 2 (rulesets) done
- Superseded by decision 0013 (below): `stock` and `match` are gone.

## Phase 3a, part 1 (Duel) done
- `gametypes/duel/`: a play queue (pure, unit-tested) — the front two play,
  everyone else spectates; newcomers spawn straight in as spectators via
  `DMGame.ClientBegin` (gate relaxed, `[mod]`); `queue` lists it; a duellist
  leaving is a forfeit; the loser rotates to the back, the winner stays on.
- New optional `GametypeDef` hooks, driven by the match flow's tick:
  `frame`, `match_over`, `match_ended`, `client_command`.
- Built-in ruleset `duel`; harness tier 6.
- Known: two ozbot bots on q2dm1 score nothing in a minute even in plain FFA,
  so the Duel test checks flow, queueing and rotation, not frags.
- Known (stock): with only bots, DM intermission never exits (stock waits for
  a player to press a button).

## Phase 3a, part 2 (HoonyMode) done
- Rounds in the match flow (`match_rounds`, `match_round_countdown`): a
  frag ends the round, players are held, the level resets (scores kept),
  everyone respawns together. 14 more unit-test cases; harness tier 7.
- Built-in ruleset `hoony`: Duel with rounds, first to 5 (was 7; 2026-10-27), sudden death.
- Every built-in ruleset now sets every match cvar (a unit test checks), so
  switching rulesets never leaves one behind.

## Phase 3a, part 3 (match records) done
- `g_matchlog_dir`: at intermission, one JSON record per match
  (`<UTC>-<map>.json`, schema `q2game-match/0`): mod, gametype, ruleset,
  map, reason, live seconds, players (best first, spectators last), winner.
  Pure builder unit-tested (escaping, ties, file names can't be steered).
- Fixed: Duel's queued clients were flipping in and out every frame
  (`PutClientInServer` re-reads the `spectator` userinfo key). Tier 6 now
  catches flapping and checks the record.

## Phase 3a, part 4 (lobby metadata) done
- `GametypeDef::retail_mode`; each game load publishes Q2REX's lobby cvars
  (`q2rex_lobby_mode` = id, `_mode_name` = title, "(rounds)" with rounds on,
  `_retail_mode`, `_score_kind`). Retail browsers keep seeing deathmatch.
  Q2RED publishes them too since its A60 (pinned from 13daec66), so Q2REX
  browsers list an Axiom server on Q2RED as "Duel".
- A ruleset's latched g_gametype applies at the next `map`: the engine
  restarts the game module (checked on Q2RED).

## Phase 3a, part 5 (host file access) done
- Three Q2RED changes, merged: lobby discovery (A60, #103), 1024-byte
  paths on POSIX (A61, #104), file access for the game module through
  `GetExtension` (A62, #105). Pin bumped to 13daec66.
- `core/host_files*`: uses Q2RED's file access when offered (decision
  0011). A relative `g_matchlog_dir` lands in the game directory on Q2RED;
  elsewhere it's relative to the working directory, as before.
- The harness rig-path limit is 900 (was 56, Q2RED's old 128-byte paths).

**M3a reached** (Duel with a bot match on both engines, match JSON written).
Playtest is the open human gate for it.

## Phase 3b (TDM and CTF) done
- `tdm` and `ctf` registry gametypes on stock's team code (decision 0012:
  no team-service extraction). `Core_Gametype_PreInit` sets stock's
  `teamplay` / `ctf` from the gametype; `ctf 1` / `teamplay 1` with
  `g_gametype ffa` still selects them (stock configs keep working), so every
  built-in ruleset sets both. Rulesets `tdm` and `ctf`.
- The match flow is team-aware: start needs both teams staffed; the lead,
  ties and sudden death go by team score (TDM frags, CTF captures); TDM's
  fraglimit is on team totals; CTF ends at `capturelimit` (`match_over` now
  returns its reason). Going LIVE zeroes team scores and sends flags home.
  Match records list the teams; the winner is a team.
- Fixed: with the match flow off, `ready` / `notready` were swallowed
  ("There is no match warmup"), so stock CTF competition mode's ready-up
  couldn't work. Not reproducible in the harness (no human client); playtest
  row 18.
- Harness: tier 4 boots tdm and ctf (ctf on q2ctf1); new tier 8 plays a TDM
  and a CTF match on both engines.

## Playtest fixes (2026-10-26)
- Warmup and countdown are free play: scores held at 0 (frags, suicides,
  captures), and the scoreboard clock shows nothing until LIVE, then counts
  the timelimit from LIVE (was: from map load). Found in Chris's playtest.
  New `sv match` status command; harness tier 9 reproduces the scoring bug.
- Duel (rows 1-9, `docs/checklists/results/2026-10-26-playtest.md`):
  countdown now 10 s; `queue` showed lobby names as `##P<n>` (the KEX name
  token is decoded only as a whole argument; records and console now use the
  real name, `core/player_name.h`); the queue lost the rotation at a level
  change (every client re-enters one by one) - now kept for 30 s into a
  level, keyed by social ID so a human reconnecting into another slot keeps
  their place (as MMREX does), harness tier 10 (bots only: the human
  reconnect path is checked in the row 9 retest). HoonyMode, TDM, CTF rows still to test.

**M3b reached** (TDM and CTF with a harness bot match on both engines, once
CI is green). Playtest rows 14-18 are the open human gate.

Next: simulated clients for the game tests (`docs/design/simulated-clients.md`,
phases S1-S4: a scriptable Q2RED sim client, ozbot-driven puppets behind a
real connection, scenario tiers per gametype), then Phase 4 - competitive
essentials (spectating, timeouts, admin, scoreboards, simple voting).

## Simulated players (S1-S3 of `docs/design/simulated-clients.md`)
- Q2RED #106: `q2red_sim_client` (scripted players through the LAN lobby) and
  the game tap (`sv_game_tap`, A63: what the game sends each client). #107:
  puppets (A64): ozbot plays a sim client; the game still sees a human.
- ozbot-re #5 (adopt) merged as 80ddecde; pins moved to Q2RED fa193230
  and ozbot 80ddecde (installed on the jumpbox), so tier 11 runs in CI.
  Claude's merge policy covers Axiom and Q2RED, not ozbot-re.
- Harness tier 11 human-duel: playtest rows 1-9 through the human path.
  Against the pre-playtest build it fails on every bug Chris found.
- Tier 12 human-teams (TDM, CTF: team joins, no start with one team, the
  record's teams) and tier 13 human-rounds (HoonyMode rounds ended by
  scripted suicides). Scenario settings go in an exec'd cfg: too many
  `+set`s pass the engine's 50-argument limit, which also showed Q2RED
  segfaulting after that fatal error (fixed, Q2RED #108, A65).
- Not covered yet: a CTF capture (ozbot capturing on q2ctf1 within a short
  test is unproven) and leaving intermission by a button press (ozbot
  presses none; scenarios issue `gamemap`). Playtest rows 1-17 now have
  automated equivalents; row 18 and feel/HUD stay manual.

## HoonyMode round flow (2026-10-27, from the playtest)
- A frag ends the round: ROUND OVER for `match_round_pause` (2 s, the winner
  plays on, the dead stay dead), then everyone respawns frozen for
  `match_round_countdown` (now 5 s), then FIGHT!. Fixes the vanishing bot
  (the old hold overwrote svflags, dropping SVF_BOT).

## Playtest batch 2026-10-27 (branch `menu`): Phase 4 essentials
- **Tab menu** (`docs/design/menu.md`): join, spectate, chase, ready, match
  info, voting; stock's pmenu draws it, every row runs an existing command.
- **Eyecam** (`docs/design/eyecam.md`): chase through the target's eyes;
  `+use` / `eyecam` flips to third person.
- **Voting** (`docs/design/voting.md`): map, gametype (with variants as
  submenus), restart; majority of the voters there now; every kind reloads
  the map; allowed mid-match. `sv callvote` for admins. The call plays
  `misc/pc_up.wav`. Harness tier 14.
- **Rulesets, decision 0013** (`docs/admin.md`): `server.cfg` for the server
  and its starting mode (`set g_ruleset ffa`), `rulesets/<gametype>.cfg` for
  an admin's changes, `rulesets/<gametype>_<name>.cfg` for their own
  variants (listed in `g_ruleset_variants`). Each switch resets every gameplay cvar
  first, so nothing leaks between modes. Built-ins ffa, duel, hoony, tdm, ctf.
- **HUD** (`docs/design/hud.md`): status top middle in green, clock always
  shown left of centre above the stock HUD, big countdown digits, the
  chased player's name. The weapon icon stays at stock's place.
- Fixed from the playtest: a gametype vote kept the old mode's settings; the
  countdown started on a map change before the humans had loaded, then was
  cancelled.

## Map rotation (2026-10-28, decision 0014)
- Compared MuffMode's and MMREX's map handling and kept it small: one
  `g_map_list` per gametype, both the rotation and what a map vote offers.
  No vote-only pool, no MyMap, no end-of-match pick, and no reset of an
  empty server (Chris turned each down).
- `core/maps.*` behind one marked call in `EndDMLevel`: a map off the list
  (the starting map) is followed by the list's first; shuffled from the
  first pass; each new pass reshuffled so no map returns until half the
  list has played since. The order lives in `g_map_order`; `g_map_list`
  is never rewritten. No list: stock's rotation, unchanged.
- `g_map_list_shuffle` joins the ruleset reset (stock default 0; every
  built-in ruleset sets 1). `maplist` / `sv maplist`, "Next map: ..." at
  intermission and in the Tab menu's Match Info. Map names may have `/`
  (`q64/dm1`), in votes too. Harness tier 15.

## Miniscore and the stock-rules clock (2026-10-28)
- Outside team modes, bottom right: the top two players' faces (their
  skin's 32x32 icon) and scores while the match is in play (`core/miniscore*`,
  two marked calls). Compared with MuffMode/MMREX (leader and you, a "you"
  frame): Chris chose the top two and no frame. Stock can't scale layout
  pictures and no stock frame fits a 32x32 face. Reuses stock's CTF
  team-score stats (18..21), so the 6 free stat slots stay free. At most
  32 distinct faces per level (each takes an image configstring for the
  level; a full table is a fatal error); odd skin names and the overflow
  show `male/grunt`. Untested: how a client draws a face for a custom skin
  it doesn't have.
- With the match flow off, the clock shows stock's timelimit counting down
  (none with `timelimit 0`). `match-flow.md`: off means stock *rules*; the
  HUD additions still show.
- "Server is full" on a map change at 8/8 (Chris, 2026-10-28): the server
  log shows the lobby reconnect working; the refusal is most likely a second
  connect over direct UDP, which doesn't match the lobby slot (the same in
  Q2RED and retail). Unconfirmed: needs `developer 1` on the rig. Retail
  also appears to kick a bot for a joining human on a full server; Q2RED
  doesn't (a Q2RED item).

## Setting votes (2026-10-29, decision 0015)
- `callvote timelimit|scorelimit|powerups|friendlyfire`, from one compiled
  table (`Core_Vote_Setting`, `core/vote.cpp`); `g_vote_allow` picks which
  kinds are allowed. Limits change in place (the clock still counts from
  LIVE); powerups reload the map. A voted value lasts until the gametype
  changes (`g_no_items`, `g_friendly_fire` joined the ruleset reset).
  Harness tier 16.

## Team locks and captains (2026-10-29, decision 0016)
- TDM/CTF: `captain [player]`, `lockteam`, `unlockteam`, `teamkick`,
  `readyteam`; `sv lockteam|unlockteam red|blue`, `sv teams`. One lock per
  team with a roster by social ID (a dropped player gets back in); an
  emptied team unlocks itself; locks clear at warmup and on a new level,
  never on a round. `match_lock` locks both teams at LIVE: compiled 0, 1 in
  the built-in tdm/ctf rulesets (competitive by default, Chris).
- `core/teams.*` (12 unit tests), two marked hooks (`CTFTeam_f`,
  `CTFJoinTeam`); Tab menu: locked join rows, captains in Match Info, a
  captain's Team page. `Core_PlayerKey` is shared with Duel's queue.
- Harness tier 17 (checked against a build with the lock check disabled).
- Not done: a lock under `g_teamplay_force_join` only gates `team` and the
  menu (the server's auto-assignment isn't refused); not playtested yet.

## Playtest batch 2026-10-29 (branch `playtest/teams`)
- Tab menu: a locked team always reads "Join Red [LOCKED]".
- Fixed: the menu's change of team did nothing (it stuffed `team blue`,
  which the KEX client doesn't run); now `CTFChangeTeam` on the server.
  Tier 17 reproduces it.
- **Arriving spectating (decision 0017, docs/design/joining.md):** a human
  new to the server spectates with the menu open; `join` / `spectate` in
  every gametype; `g_auto_join` (default 0). The last level's players come
  back as they were after `gamemap` and `map` (memory in `g_join_memory`),
  which also keeps TDM/CTF teams across map changes. Duel's queue is
  opt-in (Join Queue / Leave Queue). New `GametypeDef::waiting` hook.
  Harness tier 18; tiers 11, 13, 14, 16 set `g_auto_join 1`.
- An emptied team's unlock reads "RED is unlocked: no players left on it."
- The team scoreboard marks each captain with a `*` (tier 17 checks it).
- Ready votes: `callvote readyall` and `callvote readyteam` (voted on by
  the caller's team alone) in a ready-up warmup, in the default
  `g_vote_allow` and the Call a Vote page. Harness tier 19.

Chris finished testing this batch on 2026-10-29.

Done: the FFA column scoreboard (decision 0018), playtested by Chris on
2026-10-29 with a position column. As agreed:
`#  Frg Dth  Player  FPH Time Ping`, where Time is whole minutes in the
match. A dated header; spectators underneath with no chase target. When a
full server doesn't fit, it shows the top N plus your own row. The stock
board stays behind a cvar. A name test on Chris's KEX client showed that
only the `ctf` layout row decodes a `##P` name token: `string`,
`loc_string` and its `{}` arguments all show `##P0`, and `%s` isn't
supported. So the name always comes after two numbers. Right-aligned
`loc_rstring` numbers line up.
Done (branch `scoreboard/duel`; Chris finished testing it on 2026-10-29):
- Duel's scoreboard (decision 0019); the menu's Duel Queue row is gone
  (the board shows the queue).
- Warmup loadout: `match_warmup_weapons 1` (default) gives everyone in
  warmup every weapon the map places, with full ammo, and no drops on
  death. Tiers 9 and 14 check it. In the countdown, no item pickups (as
  no firing); not covered by a harness check yet.
- Tab menu: About (name, version, build, mod.json's `repository`).
- Fixed: "invalid game command \"spectator\"" on the KEX client, which sends a
  stuffed `spectator 0/1` back as a command. We no longer stuff it, the echo
  of stock's own is ignored, and the server's spectator choice survives a
  userinfo change (KEX userinfo has no `spectator` key, so a name change
  used to put an FFA spectator into play). Tier 18 checks the first two;
  the sim client can't change userinfo mid-game, so the third is untested.
  Tier 11 now reads the Duel rotation from `sv match`.

## Map entities (2026-10-30, decision 0023; branch `maps/entities`)

MuffMode's maps now play as in MuffMode, and `.ent` overrides work
(docs/design/entities.md):
- Mode keys (`gametype`/`not_gametype` with MuffMode's names,
  `notteam`/`notfree`, `powerups_on`/`powerups_off`, the ruleset keys):
  mm-fleshref's Power Screen in FFA, Combat Armour elsewhere.
- Quake III jump pads (mm-longyd's 13, wicked, reclam, thunders,
  winpain), small/large ammo as stock ammo with MuffMode's amounts and the
  pak0 models, `target_position`, `target_teleporter`, `target_relay`,
  `target_remove_powerups`, `no_dm_spawnpads`.
- `maps/<map>.ent` replaces the BSP's entities in deathmatch
  (`g_entity_override_load` 1, `g_entity_override_dir`); `sv saveents`
  writes a starting file. Deathmatch only: single player and coop are stock.
- Checked on the rig's real maps (fleshref, longyd, conven, thunders, kmach,
  wicked): counts match MuffMode's, no unknown keys or classnames left.
  Harness tier 22 (Q2RED here; Q2REX runs in CI on the PR: its read path
  is the plain `basedir` one).
- Played and confirmed by Chris (2026-10-31): jump pads, teleporters and
  classic jumps work in play. No harness tier moves a player through them;
  the numbers are unit-tested. Not done: the WIP-only entities
  (`item_regen`, `target_delay`, shooters).
- Playtest on BB (2026-10-30), fixed on the branch: `teamkick` left the
  join menu open and a jump joined the kicked player to a team (tier 17);
  Rogue's `trigger_teleport` drew its trigger brush over mm-fleshref's
  teleporter (tier 22); classic jumps below height 0 for mm-mcoil
  (`g_classic_jumps`, decision 0024, the one exception to hard rule 2;
  tier 16 checks the configstring, unit tests the numbers; confirmed in
  play by Chris). BB runs a61e783 (2026-10-31), with
  `g_teleporter_freeze 0` in its rulesets.
- Teleporters stopped you dead (stock zeroes your speed and holds you
  160 ms): `g_teleporter_freeze` (MuffMode's name; default 1, stock) at 0
  sends you out of the exit at the speed you went in, for both stock
  teleporters (`misc_teleporter`, Rogue's `trigger_teleport`). BB's
  rulesets set 0. Unit-tested; confirmed in play by Chris.
- Merged with `match/overtime` (overtime + the mover reset) as PR #39
  (6170da0, 2026-10-31), with the startup ruleset fix (tier 23: the files'
  `set` lines apply as the game loads, before the first map spawns).
- **BB runs 3cd6faf** (main after #49, location callouts; deployed
  2026-11-06 15:36 UTC when empty, backup `game_x64.so.bak-77e251c`).
  Its four ruleset files gained `set g_loc 2` (backup
  `rulesets.bak-20261106-pre-loc/`). The only `.loc` file is MuffMode's
  `baseq2/locs/q2dm1.loc` (136 places, read through Q2RED's search
  path); other maps use the nearest item. Not yet tried by a player.
  BB ran 77e251c (main after #45, timeouts; deployed 2026-11-02 when
  empty; its ruleset files set no `match_timeout`, so the built-ins
  apply: duel, tdm, ctf 120, ffa off).
  BB ran 6170da0 (main after #39, deployed 2026-10-31 when it emptied):
  after a restart its FFA ruleset applied by itself, with no hand steps.

## Handover (2026-10-30): back to the four core gametypes (decision 0022)

Chris (2026-10-30): Axiom is FFA, Duel, TDM and CTF; extra modes multiply
against every system (MuffMode's and MMREX's trap), so **polish the four
before adding surface**. Removed on branch `remove-rounds`:
- Clan Arena (#36): the `ca` gametype and ruleset, elimination rounds with
  lives, watchers, the arena loadout, `g_dm_no_self_damage`, the damage
  score, the X marks and Round Limit, tier 21.
- HoonyMode's frag rounds (`match_rounds`, `match_round_countdown`,
  `match_round_pause`, `match_suicide_point`): the RoundOver and
  RoundCountdown states, `Core_Match_Frozen` and the suicide-point hooks in
  id's code, tiers 7 and 13.
- All of it is kept at the tag **`clan-arena-v1`** (b007469): a downstream
  mod can start from there.
- Kept from the CA playtest: the frag/capture limit in big digits under the
  scores (`yb -56 xr -56` teams, `yb -46 xr -60` FFA/Duel).

**Console admin commands (2026-10-31, branch `admin/console-commands`):**
`sv readyall`, `sv readyteam red|blue`, `sv spectate <player>` (any mode;
on a team it's a teamkick, roster and all; a duellist in a live Duel sends
the match back to warmup and the next in line steps up, no forfeit: Chris),
and `sv lockteam` / `sv unlockteam` with no team = both. A full kick stays
the engine's `kick` until in-game admin, which will run these same
commands. Harness tier 24; checked against a broken build (the Duel match
played on with Carol in Alice's place).

**MuffMode parity (2026-10-31):** BB's old configs checked against Axiom
(79 settings). Mapped or stock-equivalent, apart from: MuffMode's spawn
selection (avoids enemy sight, players, your last spawn; Axiom's is stock's),
idle players moved to spectate (`g_inactivity`), per-mode player caps
(`maxplayers`), votable off-rotation maps (`g_map_pool`), Power Shields
removed everywhere. Chris (2026-10-31): only the q2dm8 Power Shield
mattered (taken out in BB's `.ent`); spawn selection is the one to watch in
play. Nothing else to build.

**Match timeouts (2026-11-01, decision 0025, PR #45):**
`time-out` / `time-in` (and the Tab menu's Call / End Timeout), one per
side per match (a team, or a player by social ID), only while LIVE or in
overtime; `sv timeout` / `sv timein` for the console. The game frame
stops before level time moves (MMREX's way), so everything pauses with no
code of its own; players get `PM_FREEZE`; no `kill` or `callvote` in one.
`match_timeout` (compiled 0 = off; duel, tdm, ctf 120; ffa 0) and
`match_timeout_resume` (10). No anti-escape rule (Chris). Players can't
type `timeout`: retail's client has a cvar of that name. Harness tier 25,
checked against two broken builds (the world not stopped; players not
frozen). Played on the rig with a retail client (2026-11-02, Chris: "worked
ok"): the freeze, `time-in` and the resume countdown.

**In-game admin (2026-11-02, decision 0026, branch `admin/in-game`):**
`admin <password>` (`admin_password`, empty = off) and `admin <command>`:
the console's `sv` match commands plus `kick` and `map` (only `g_map_list`
maps), never a cvar or `exec`. Three wrong passwords lock a player (by
account) out for 10 minutes; an admin stays one until gone over a minute
(kept in `g_admin_memory` across a `map` reload); a new password logs
everyone out; every command is logged and announced. New console commands
with it: `sv setteam`, `sv endmatch`, `sv resetmatch`, `sv passvote`,
`sv cancelvote`. An admin's `kick`/`map` wait for the next game frame: run
from inside the client's command, `map` stranded the simulated players.
Harness tier 26, checked against two broken builds (no lockout; admins
forgotten across `map`). Not done: an admin page in the Tab menu; logging
in by social ID (needs a check that IDs can't be forged).

**Next:** see "Release preparation" below. After the release:
end-of-match stats (per-weapon accuracy, MVD auto-recording through Q2RED's
extension). (The FFA/Duel
miniscore stays as built: the top two, no highlight. Chris, 2026-10-31.)

**The playtest rig** (`~/q2playtest`, `./run.sh`, `./cmd.sh "<console>"`).
Deploy with a temp file and `mv`, then `map q2dm1` (`gamemap` keeps the old
module loaded). Its version string shows a stale commit (the build id is read
at configure time); `cmp` the .so against the build instead. Bots ready
themselves, so add them (`bot_count N`) after the human has entered. A cvar
the old module registered keeps its old value across a module swap (a new
default doesn't apply until the server restarts).

**MMREX comparison (2026-10-29)**, from an agent's read of
`repos/Q2REX/mmrex/src/sgame` (183k lines):
- **What MMREX has that we lack, roughly by value:**
  1. Timeouts and pauses (`timeout`/`timein`, one per player, a resume
     countdown). Done 2026-11-01, one per side (decision 0025).
  2. In-game admin (`admin <password>`, `startmatch`, `endmatch`,
     `resetmatch`, `setteam`, `boot`, `forcevote`, an admin menu). Done
     2026-11-02 without the menu (decision 0026).
  3. Team balance and shuffle.
  4. A mercy limit.
  5. Duel's `forfeit` command and repeating timed overtime.
  6. Mid-match reconnect "ghost" reservations.
  7. End-of-match stats (per-weapon accuracy, JSON/HTML exports, an
     awards reel, Elo with profiles, a next-map pick).
  8. Follow-cam commands, a MOTD, team-chat `loc` tags (done 2026-11-06,
     decision 0027), an announcer,
     danger-scored spawns.
- **Where we're ahead:**
  - The FFA and Duel scoreboards.
  - Arrival and memory across map changes.
  - Lock rosters (an emptied team unlocks; teamkick works in team modes).
  - Readyteam as a vote.
  - Tests: 19 harness tiers on two engines.
  - About half the code per feature.
- **MMREX features that do nothing:**
  - `g_dm_spawn_farthest`
  - CTF's manual flag drop
  - `resetmatch` in warmup
  - the `balance` vote's silent refusal
  - a rating-alternating shuffle
- **CPU:** we cost about 9% more server CPU than stock: an 8-bot FFA over
  90 s took 2.25 s against stock's 2.07 s, so about 0.2 s a minute and
  invisible. The per-frame string-key rebuilds aren't worth optimising
  (Chris agreed); profile first if it ever shows.

**Learned this session (KEX client):**
- It doesn't run a stuffed `team blue`.
- It sends a stuffed `spectator 0/1` back as a command, and its
  userinfo has no `spectator` key.
- In a scoreboard layout, only the `ctf` row decodes a `##P` name token.
- Chris plays with the classic font (`scr_usekfont 0`).
- An offline renderer for layouts, drawn in that font, lives in a
  session scratchpad, not the repo. If boards are worked on again, it's
  worth adding to `tools/`.

## Location callouts (2026-11-06, decision 0027; branch `loc/callouts`)
- `cmd loc <text>` with MuffMode's tokens (`%l` place, `%h` `%a` `%w` `%m`,
  `%n` / `%N` players in view), so BB players' MuffMode binds work again.
  Places come from `<g_loc_dir>/<map>.loc` (default `locs`, read at
  spawn through the `.ent` reader, now shared as `Core_ReadGameFile`); with
  `g_loc 2` and no file, the nearest weapon, powerup or mega in the PVS.
  `g_loc` is 0 compiled (stock); every built-in ruleset sets 2.
- Sent as team chat (spectators to spectators), with stock's flood check.
  The nearest place in sight wins over one through a wall. Short item
  names, never `$item_*` keys inside the text (the first run showed
  `$item_grenades:15`).
- Tier 27 human-loc (Q2RED): TDM with a one-place `.loc` file and five
  simulated players, then FFA with no file and `g_loc 0`. It fails a build
  with the team filter and the flood check removed.
- Harness gotcha: the sim client runs any `cmd ...` it is printed
  (`sim_client.cpp:1222`, meant for the spawn's stuffed commands), so a
  message that quotes a bind with `cmd` in it gets executed. The `loc`
  usage text leaves the bind example out for that reason.
- **Not yet:** played with a retail client. BB runs it (below).

## Release preparation (2026-11-07/08; Chris: "get this release as solid as possible")
- **Merged:** #48 in-game admin (decision 0026); #42 the water-jump probe
  (known id bug 2); #51 downstream builds (decision 0028); #52 hardening;
  #53 release docs.
- **The intermittent Q2RED segfault was id's bug** (known id bug 3): a
  client still connecting could send `team` and be put in the game before
  `ClientBegin`; the stock module crashed every run. `ClientCommand` now
  ignores clients whose edict isn't in use. Harness tier 28. **BB still
  runs 3cd6faf, without the fix**: deploy when Chris says.
- **Fuzzing:** tier 29 (hostile userinfo and about 2,200 random commands
  from four sim players); `tests/test_fuzz.cpp` (every parser of outside
  text) under ASan/UBSan in the new hosted `sanitize` job. Nothing found
  beyond stock CTF's admin election, which #48 had already closed (the tier
  checks it stays closed). The harness now fails a tier that reports no
  result (a rebase had dropped tier 26's).
- **Downstream:** a mod keeps this repo as a submodule and sets
  `MOD_IDENTITY_FILE`, `GAME_GAMETYPES`, `GAME_GAMETYPE_DIRS`,
  `GAME_INCLUDE_DIRS` before `add_subdirectory()` (docs/downstream.md).
  `examples/jump` is a real one: hosted job `downstream`, an MSVC build in
  `windows`, harness tier 30 with `--downstream`.
- **Docs:** README, docs/players.md, docs/admin.md (installing, callouts,
  match records), CHANGELOG.md (Unreleased), `.github/workflows/release.yml`
  (run by hand on main: a draft release with the DLL, the docs and
  `examples/server/`; publishing it creates the tag).
- **Single player on retail passed** (2026-11-08, part A of the release
  checklist, `docs/checklists/results/2026-11-08-release.md`).
- **Before going public (Chris):** `docs/checklists/release.md` on retail
  (single player and a listen server with the MSVC DLL, then the retail
  client against the rig: fonts, layouts, feel); the
  version bump and tag; making the repo public, with Actions set to require
  approval for fork PRs (the self-hosted jobs already skip fork PRs).
- Learned: `#` starts a comment in a sim-client script, so `##P` tokens
  can't be sent from one; the sim client sends one reliable command at a
  time, so a burst of commands delays its own spawn.

## Bug hunt fixes (2026-12-24)
- Eight bugs found by reading and simulated players, each its own PR with a
  harness test (tiers 32-38, and tier 8 for CTF's runes): CHANGELOG.md,
  Unreleased, lists them. Known id bug 4 (tier 31) went in just before.
- Open, Chris's call: a cancelled countdown unlocks locked teams. The
  design says the match back in warmup unlocks them (decision 0016), so it
  was left alone.

## Known issues
- Q2RED's console decodes `##P` name tokens off by one while a dropped
  connection still holds a slot (a sim client that retried its connect):
  "Bob entered the game" for Alice's slot. Only the server's console text;
  the tap and the clients get the right token. Tier 28 reads the tap.
- Q2REX under Wine on the jumpbox once stalled after loading base1 (tier 1,
  the stock DLL: no answer to `save`); a rerun passed. Wine also sometimes
  prints "error: XDG_RUNTIME_DIR is invalid" inside `unshare -rn`: it's in
  the rig's benign lines (a runtime dir of its own stopped saves).
- Q2REX's built-in bots never enter a bot-only match (retail admits bots
  only after a human spawns), so tier 3 can't check frags on Q2REX.
- `jumpbox.lan` returns a bogus AAAA record (`::`); use `ssh -4`.
- The save-name baseline includes 49 names the compiler drops as unused, so
  saves can never contain them. Harmless; the check just errs on the safe side.

## Open human gates
- Single-player checklist for M2a, whenever convenient (any build from now on).
- **Playtest** (`docs/checklists/playtest.md`): match flow, Duel, TDM and CTF in
  a retail client. Rig: `scripts/playtest/setup-local-rig.sh` -> `~/q2playtest`,
  join with `connect 127.0.0.1:5073`. Doesn't block further work.

## Local setup notes
- Format tools: `python3 -m venv ~/.local/share/q2game-tools &&
  ~/.local/share/q2game-tools/bin/pip install -r scripts/requirements-dev.txt`
  (`scripts/check_format.sh` finds it automatically).
