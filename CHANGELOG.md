# Changelog

Every release, newest first. Version numbers follow `mod.json`; until 1.0
the server settings and the downstream API (docs/downstream.md) may still
change, and every such change is listed here.

## 0.1.0 (2026-12-30): the first public release

A lightweight multiplayer mod for Quake II Rerelease, and a base for building
your own. It adds what stock multiplayer leaves out, such as warmup, votes and
admin tools, while staying close to the original game. Only the host installs
it, by replacing `baseq2/game_x64.dll`. Single player, coop and the mission
packs keep working as stock. Making a mod? Add your own mode, or fork it:
[the guide](https://github.com/ozy24/axiom/blob/main/docs/downstream.md).

### Gametypes
- **Free For All, Duel, Team Deathmatch and Capture The Flag**, chosen
  with `g_gametype` or a vote. TDM and CTF run on stock's team code; Duel
  adds a play queue (the loser goes to the back; leaving a live duel is a
  forfeit, and the match record says so) and its own scoreboard. Rogue's
  Tag and DeathBall still run through stock's `gamerules`.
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
- **Leaving a team** in a live match is a death, as changing team is, so
  nobody gets back to full health by leaving and rejoining.
- **Votes:** map, gametype, restart, time and score limits, powerups,
  friendly fire, ready-all, ready-team, shuffle; which are allowed, when,
  and how often are the server's choice.
- **Map rotation:** a list per gametype, optionally shuffled in passes.
- **Joining:** newcomers arrive watching with the menu open; players keep
  their place (and team) across map changes. Any number may watch: stock's
  `maxspectators` doesn't refuse `spectate`.
- **In-game admin:** `admin <password>` runs the match from a fixed list of
  commands (never `set` or `exec`), logged and announced, with a lockout
  after three wrong passwords.
- **Location callouts:** `loc` with MuffMode's tokens (`%l %h %a %w %m %n
  %N`) and community `.loc` files, or the nearest item with none.

### Hosting from your own game (the stock Windows client)
- Custom maps download up to 16 times faster (`g_host_download_piece`), and
  a custom map's wall textures are offered for download
  (`g_offer_map_textures`).
- A player whose first `connect` got no answer no longer takes up two slots.
- Experimental, off by default: players who are gone stop taking a place in
  the lobby (`g_remove_ghost_players 1`).
- docs/admin.md, "Hosting from your own game", says how each works and how
  to turn it on or off.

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
- A player whose `connect` got no answer and tried again took up a second
  slot, and could fill the server alone.
- Tag crashed on the first frame of every map.
- A client still connecting could crash a TDM or CTF server with `team`.
- With `ai_allow_dm_spawn 1`, a monster killing a player in a team game
  crashed the server. The victim's team now loses the point, as for a
  suicide.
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
