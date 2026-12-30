# After 0.1.0

Candidates, not promises: feedback on 0.1.0 decides the order, and Chris
decides what goes in. Axiom stays small: four gametypes (decision 0022), and
every feature earns its place.

## Likely for 0.2.0

- **A mod's own gametype in the vote menu,** and under `sv ruleset`, by its
  bare id. Today it needs a listed `<id>_<name>` variant
  (docs/downstream.md); the gap is in `Core_Ruleset_Resolve` and
  `Core_Ruleset_All`.
  First, because being a base for other mods is a headline feature.
- **End-of-match stats:** accuracy per weapon and the like, shown to players
  and in the match record (today `q2game-match/0`).
- **An admin page in the Tab menu:** kick, change map, start a match
  (decision 0026 left it out).
- **Ghost removal on by default** (`g_remove_ghost_players`), once it has
  been seen working with real players online (decision 0031).

## Known faults in 0.1.0, none of which stops a game

Found in the retail game on 2026-12-30 (docs/checklists/results/).

- Offering a map's textures fills the host's console with yellow
  `Can't load textures/...` lines. The walls draw correctly.
  `g_offer_map_textures 0` stops both.
- `sv ruleset duel; map q2dm1` on one line starts the old mode: the map loads
  before the ruleset runs. Type them as two commands.
- Names over 19 characters run into the FPH column of the FFA scoreboard.

## Small, any time

- `.tga` and `.png` map textures offered for download, not only `.wal`
  (decision 0031).
- A message of the day.
- A mercy limit.

## Only if players ask

- Spawn points that avoid an enemy's sight, as MuffMode's do. Axiom's are
  stock's.
- Matches recorded automatically (Q2RED servers only).

## Not planned

More gametypes, Elo, alternative weapon rules. A new mode is a mod built on
Axiom (docs/downstream.md).

## Before 1.0

1.0 promises that settings, the match record and the downstream API stay
stable. It waits for:

- time in public use with no serious bugs;
- the listen-host fixes proven with real players online;
- the match record's format settled (with the stats above);
- a mod's own gametype voted without the workaround.
