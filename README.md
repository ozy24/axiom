# Axiom

**Proper Quake II Rerelease matches with no setup, better hosting from your
own game, and a solid base for building your own mod.**

**Run it:** drop in one file and Free For All, Duel, Team Deathmatch and
Capture The Flag are ready to play, with warmup, ready-up, overtime, votes,
team locks and in-game admin. Change only the settings you want to. Players
join with their normal game.

**Build on it:** start your own mod from working match handling, menus, votes
and admin instead of from nothing. Add a mode such as Rocket Arena, Freeze
Tag or Jump in files of its own and keep taking Axiom's updates, or fork it
and turn it into something else entirely. It is already the base for several
projects still in development. [Guide and working example](https://github.com/ozy24/axiom/blob/main/docs/downstream.md).

- **Works without a config.** Each mode comes with its own match settings.
- **Small on purpose.** Four modes, and a short list of settings to learn.
- **Still feels like Quake II.** Weapons and movement stay very close to
  stock.
- **Safe to drop in.** Single player, coop and the mission packs keep working
  as stock.

**Fixes for hosting from your own game:**

- Custom maps download up to 16 times faster.
- A custom map's own wall textures download with it.
- A player who retries a connection no longer takes up two slots.
- Ghost players, who crashed but still fill a place in your lobby, can be
  cleared out (experimental: off until you
  [turn it on](docs/admin.md#hosting-from-your-own-game)).

**Stock server crashes fixed:** a player joining a team while still
connecting, a monster's kill in a team game, and Tag on every map.

## Screenshots

<table>
<tr>
<td width="50%"><img src="docs/images/menu.jpg" alt="The Tab menu while watching: Join the Match, Chase Camera, Match Info"><br>The Tab menu, while watching</td>
<td width="50%"><img src="docs/images/scoreboard-ffa.jpg" alt="Free For All scoreboard with frags, deaths, frags per hour, time and ping"><br>Free For All: the column scoreboard</td>
</tr>
<tr>
<td width="50%"><img src="docs/images/scoreboard-duel.jpg" alt="Duel scoreboard: Alice against Mia, with Carol and Vic in the queue"><br>Duel: the two players and the queue</td>
<td width="50%"><img src="docs/images/scoreboard-tdm.jpg" alt="Team Deathmatch scoreboard: red 2, blue 1, with a star by red's captain"><br>Team Deathmatch: <code>*</code> marks the captain</td>
</tr>
</table>

<details>
<summary>More: votes, warmup, countdown, a live match, admin commands</summary>

<table>
<tr>
<td width="50%"><img src="docs/images/vote-menu.jpg" alt="The Call a Vote menu: map, gametype, restart, time limit, frag limit, powerups, ready everyone"><br>Calling a vote</td>
<td width="50%"><img src="docs/images/warmup.jpg" alt="Warmup, with READY UP 5/6 on the HUD"><br>Warmup: five of six are ready</td>
</tr>
<tr>
<td width="50%"><img src="docs/images/countdown.jpg" alt="The countdown at 5"><br>The countdown</td>
<td width="50%"><img src="docs/images/live-ffa.jpg" alt="A live match with the clock at 9:26 and the two leading scores beside their portraits"><br>Live: the clock and the leaders' scores</td>
</tr>
</table>

<img src="docs/images/admin-commands.jpg" alt="The console after typing admin: each admin command with a short description"><br>
<code>admin</code> lists what an admin can do

</details>

## Install

Only the machine that hosts needs the mod; players join with their normal
client.

1. Download the zip from the
   [latest release](https://github.com/ozy24/axiom/releases/latest).
2. Back up `game_x64.dll` in the game's `rerelease/baseq2` folder.
3. Put the mod's `game_x64.dll` in its place. To go back, restore the backup.

Every mode works with no config. Dedicated servers, Linux and settings:
[docs/admin.md](docs/admin.md).

## Why Axiom?

- **Coming from stock?** You get warmup, ready-up, overtime, votes, team
  locks and admin tools, and your players still need nothing installed.
- **Coming from MuffMode?** Axiom is smaller on purpose: its author
  worked on MuffMode and wanted something simpler. It adds about 50 settings
  to stock's where MuffMode adds about 190, it needs no config files, and
  yours list only what you change. `cmd loc` binds, `.loc` files and `.ent`
  map files carry over. For Clan Arena, Freeze Tag, Horde or a choice of
  rulesets with a different feel, use
  [MuffMode](https://github.com/DarkMatter-Productions/MuffMode).
- **Coming from Q2Eaks?** [Q2Eaks](https://github.com/ceeeKay/Q2Eaks) is a
  set of tweaks to switch on one by one. Axiom is a complete match setup,
  with some of the same extras, such as first-person spectating and frag
  messages.
- **Hosting from your own game?** The fixes above are for the stock Windows
  game. The faster downloads and ghost removal reach into the running game's
  memory, never its files, and only in the version of the game they know:
  [how, and how to turn them off](docs/admin.md#hosting-from-your-own-game).
- **Making a mod?** You start with the match flow, votes, rulesets, menu,
  team locks, timeouts, admin, HUD and scoreboards already working with stock
  clients, and with the tests that keep them so. Your mod's name and version
  live in one file, `mod.json`.
  - **Adding a mode or two?** Use Axiom as a submodule:
    [the guide](https://github.com/ozy24/axiom/blob/main/docs/downstream.md), and `examples/jump/` to copy. The API
    may still change before 1.0.
  - **Making something quite different?** Fork it, under the same GPL
    licence.

## Guides

| | |
|---|---|
| Playing | [docs/players.md](docs/players.md) |
| Running a server | [docs/admin.md](docs/admin.md) |
| Building a mod on it | [docs/downstream.md](https://github.com/ozy24/axiom/blob/main/docs/downstream.md) |
| What changed | [CHANGELOG.md](CHANGELOG.md) |

## Building

```bash
cmake --preset linux-release && cmake --build --preset linux-release
# build/linux-release/game_x64.so
```

Windows: `cmake --preset windows-msvc-release` from a Visual Studio
developer prompt. Releases ship the Windows DLL, built by CI with MSVC; on
Linux, build the `.so` as above.

## Contributing

Start with [AGENTS.md](https://github.com/ozy24/axiom/blob/main/AGENTS.md) (the rules, the checks and the test
harness), then [STATUS.md](https://github.com/ozy24/axiom/blob/main/STATUS.md). Settled questions are in
[docs/decisions/](https://github.com/ozy24/axiom/tree/main/docs/decisions/).

## Credits

Axiom is made by [ozy](https://github.com/ozy24). It stands on:

- id Software, Nightdive Studios and everyone behind Quake II Rerelease and
  its open game source;
- [MuffMode](https://github.com/DarkMatter-Productions/MuffMode) by
  themuffinator, where ozy worked before Axiom: the callout tokens, `.ent`
  map keys and several interface ideas come from there.

Licensed under the GPL, version 2: see `LICENSE` and
`THIRD_PARTY_NOTICES.md`. Built on id Software's
[Quake II Rerelease game source](https://github.com/id-Software/quake2-rerelease-dll);
id's original README is `docs/upstream/id-README.md`.
