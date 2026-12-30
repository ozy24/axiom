# Changelog

Every release, newest first. Version numbers follow `mod.json`; until 1.0
the server settings and the downstream API (docs/downstream.md) may still
change, and every such change is listed here.

## Unreleased

- **New, for games hosted from the stock Windows client** (docs/admin.md,
  "Hosting from your own game"; decision 0031): custom maps download up to
  16 times faster (`g_host_download_piece`), players who are gone stop
  taking a place in the lobby (`g_remove_ghost_players`), and a custom map's
  wall textures are offered for download (`g_offer_map_textures`).
- **Fixed (stock bug):** a player whose `connect` got no answer and tried
  again took up a second slot, and could fill the server alone.
- **Fixed (stock bug):** with `ai_allow_dm_spawn 1`, a monster killing a
  player in a team game crashed the server. The victim's team now loses the point, as for a suicide.
- **Fixed:** once a match went live, a map trap run by an always-on timer
  (rdm5's underwater sparks) crashed the server when it hurt a player.
- **Fixed:** CTF's runes vanished as the match went live. A fresh set is
  now placed then (in any mode with `g_allow_techs 1`).
- **Fixed:** leaving a live Duel is a forfeit with players waiting too; the
  next in the queue used to take the leaver's place and the match went on.
  The match record lists who forfeited (`"forfeited": true`), gone or not.
- **Fixed:** `ready` stuck to a player's slot: a newcomer taking a ready
  player's place was ready too, and after `sv resetmatch` the match started
  again at once. It now goes with the player, and counts for one match.
- **Fixed:** in Duel, people who only watched could call votes, and counted
  as voters. Now the duellists and the queue do.
- **Fixed:** `set timelimit` and `set fraglimit` typed during a live match
  now change it at once, as a vote does; they showed on the HUD but the
  match kept the old limits. `sv ruleset` does the same with its limits.
- **Fixed:** `spectate` was refused ("Server spectator limit is full") once
  a few others were watching. `maxspectators` no longer refuses it in the
  mod's gametypes, where everyone arrives watching.
- **Fixed:** reconnecting no longer clears a player's vote limits
  (`g_vote_limit`, `g_vote_cooldown`), and a failed vote's wait no longer
  lands on whoever took its caller's place.
- **Fixed:** leaving a team in a live match (`spectate`) is now a death, as
  `kill` and changing team already were. A hurt player could leave and be
  back at full health at once, and a carried Quad vanished with them; now
  what they carried drops. As with `kill` in TDM, the team loses no point.

## 0.1.0 (2026-11-13): the first public release

A Quake II Rerelease game module for competitive and public servers, built
on id's GPL game source and a drop-in replacement for `baseq2/game_x64.dll`.
Single player, coop and the mission packs play exactly as stock; stock
clients need nothing installed.

### Gametypes
- **Free For All, Duel, Team Deathmatch and Capture The Flag**, chosen
  with `g_gametype` or a vote. TDM and CTF run on stock's team code; Duel
  adds a play queue (the loser goes to the back; leaving a live duel is a
  forfeit) and its own scoreboard. Rogue's Tag and DeathBall still run
  through stock's `gamerules`.
- **Rulesets:** each gametype comes with competitive settings; an admin
  changes only what differs in `rulesets/<gametype>.cfg`, and can offer
  variants of their own (`g_ruleset_variants`).

### Matches
- Warmup with every weapon the map places, ready-up, a countdown, a live
  match with the map reset, overtime, and intermission. A JSON record of
  each match (`g_matchlog_dir`; schema `q2game-match/0`).
- **Timeouts:** one per side per match (`time-out` / `time-in`).
- **Away players** are moved to spectate after 2 minutes without input,
  with a warning first (`g_inactivity`).
- **Forced respawn:** fire respawns after a second, and nobody stays dead
  past 3 seconds (`g_dm_force_respawn`, `g_dm_force_respawn_time`), so a
  lead can't be kept by hiding in death, as on MuffMode.
- **Teams:** first-on captains, team locks with a roster (a dropped player
  can rejoin), `teamkick`, `readyteam`, and a random shuffle by vote.
- **Votes:** map, gametype, restart, time and score limits, powerups,
  friendly fire, ready-all, ready-team, shuffle; which are allowed, when,
  and how often are the server's choice.
- **Map rotation:** a list per gametype, optionally shuffled in passes.
- **Joining:** newcomers arrive watching with the menu open; players keep
  their place (and team) across map changes.
- **In-game admin:** `admin <password>` runs the match from a fixed list of
  commands (never `set` or `exec`), logged and announced, with a lockout
  after three wrong passwords.
- **Location callouts:** `loc` with MuffMode's tokens (`%l %h %a %w %m %n
  %N`) and community `.loc` files, or the nearest item with none.

### Interface
- The Tab menu: join, teams, votes, timeouts, match info. A vote called in
  warmup opens it for every voter; in a live match, a centre message shows
  each player's key for it, and help (F1, a controller's X) opens it.
- Scoreboards: FFA in columns (frags, deaths, frags per hour, time, ping),
  Duel's duellists and queue, ready marks and captains on team boards.
- A HUD status line (warmup, ready-up, votes, the countdown), a match
  clock and a miniscore (each can be turned off: `g_hud_timer`,
  `g_hud_miniscore`),
  frag messages, and a first-person view when watching someone (`eyecam`).

### Sound
- Picking up or using Quad Damage, Invulnerability, Invisibility, DualFire
  or Double Damage is heard by everyone on the map, as on MuffMode (stock:
  only nearby).

### Maps
- `.ent` override files (MuffMode's keys: per-gametype items, jump pads,
  small ammo); `sv saveents` writes a map's list to start from.
- Original Quake II's jump heights below height 0 (`g_classic_jumps`).
- `g_no_powerups`: MuffMode's powerups switch (Quad, Invulnerability and the
  like; adrenaline stays), and the `powerups` vote's. Stock's `g_no_items`
  takes adrenaline and the utility items too.
- `g_disable_items`: items, weapons or ammo that don't spawn on any map
  (MuffMode's `disable_<item>`), e.g. `"item_power_shield"`. Empty by
  default.

### Fixed from stock
- Tag crashed on the first frame of every map.
- A client still connecting could crash a TDM or CTF server with `team`.
- The water-jump probe could hang the server at zero or negative gravity.
- Stock CTF's admin election (any player voted in to stock's admin menu
  and `boot`) is replaced by the password.

### For mod authors
- Build your mod on this one without forking: your own gametypes and
  identity, with Axiom as a submodule. Guide: docs/downstream.md; a
  working example: `examples/jump`.

### Known issues
- Q2REX's built-in bots don't play a match until a human has joined
  (retail's rule).
