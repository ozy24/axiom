# Axiom

A Quake II Rerelease multiplayer mod: **Free For All, Duel, Team
Deathmatch and Capture The Flag**, with the match handling competitive and
public servers need. It is a drop-in `game_x64.dll`: single
player, coop and the mission packs keep working exactly as stock, and
players join with their normal client.

- **Matches:** warmup, ready-up, countdown, overtime, timeouts, match
  records.
- **Teams:** captains, locks, shuffles, ready-team.
- **Votes and rotation:** a small fixed set of votes, map lists per
  gametype.
- **Admin:** rulesets as plain `.cfg` files changing only what differs;
  in-game admin by password.
- **Interface:** the Tab menu, column scoreboards, a HUD status line,
  location callouts.
- **A base for other mods:** build your gametype on it without forking.

## Screenshots

<table>
<tr>
<td width="50%"><img src="docs/images/menu.jpg" alt="The Tab menu while watching: Join the Match, Chase Camera, Match Info"><br>The Tab menu, while watching</td>
<td width="50%"><img src="docs/images/scoreboard-ffa.jpg" alt="Free For All scoreboard with frags, deaths, frags per hour, time and ping, under the message You were fragged by Dave"><br>Free For All: the column scoreboard</td>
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

For server admins who want proper matches in the four core modes without
much to set up. The weapons and movement stay very close to stock.

- **Coming from stock?** You get warmup, ready-up, overtime, votes, team
  locks and admin tools, and your players still need nothing installed.
- **Coming from MuffMode?** Axiom is smaller on purpose: its author
  worked on MuffMode and wanted something simpler. Your config files list
  only what you change, and `cmd loc` binds, `.loc` files and `.ent` map
  files carry over. For Clan Arena, Freeze Tag, Horde or a choice of
  rulesets with a different feel, use
  [MuffMode](https://github.com/DarkMatter-Productions/MuffMode).
- **Coming from Q2Eaks?** [Q2Eaks](https://github.com/ceeeKay/Q2Eaks) is a
  set of tweaks to switch on one by one. Axiom is a complete match setup,
  with some of the same extras, such as first-person spectating and frag
  messages.
- **Hosting from your own game?** Axiom fixes faults in the stock Windows
  host: custom maps download up to 16 times faster and bring their wall
  textures, and a retried `connect` no longer takes two slots. Players who
  crashed can be cleared from your lobby too (experimental, off by default). Two of these reach into the running
  game's memory, never its files, and only in the version of the game they
  know: [how, and how to turn them off](docs/admin.md#hosting-from-your-own-game).
- **Making a mod?** Build your own mode on Axiom
  [without forking it](docs/downstream.md).

## Guides

| | |
|---|---|
| Playing | [docs/players.md](docs/players.md) |
| Running a server | [docs/admin.md](docs/admin.md) |
| Building a mod on it | [docs/downstream.md](docs/downstream.md) |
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

Start with [AGENTS.md](AGENTS.md) (the rules, the checks and the test
harness), then [STATUS.md](STATUS.md). Settled questions are in
[docs/decisions/](docs/decisions/).

Licensed under the GPL, version 2: see `LICENSE` and
`THIRD_PARTY_NOTICES.md`. Built on id Software's
[Quake II Rerelease game source](https://github.com/id-Software/quake2-rerelease-dll);
id's original README is `docs/upstream/id-README.md`.
