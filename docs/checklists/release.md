# Release checklist (manual, on retail)

Only the things the game tests can't see go here. The harness already proves
the logic on every PR: saves, match flow, Duel rotation, votes, team locks,
timeouts, admin, callouts, map rotation, hostile input (AGENTS.md, tiers
1-39), and players on Bloody Blastard have judged how it looks and feels in
retail clients. What neither reaches is **the Windows DLL inside the game
itself**: single player and listen servers never go through a dedicated
server. Run it before each release. About 45 minutes.

**Before the build:** merge the release's date into its CHANGELOG.md heading,
as `## <version> (YYYY-MM-DD)` (the release workflow refuses anything else),
and delete any older draft of the same version. Run every part on the build being released; a pass on an
earlier build doesn't count.

Use the build being released: the `game-module-windows-x64` artifact from
main's CI run (`gh run download <run> -n game-module-windows-x64`), and the
same commit on the playtest rig (`~/q2playtest/update.sh` after building).

## A. Single player: the Windows DLL as a drop-in

In `…/Quake 2/rerelease/baseq2/`, rename the current `game_x64.dll`
(`game_x64.dll.before-check`) and copy the artifact's in. Make one save with
the stock DLL first, for row 8.

| # | Try | Expect |
|---|---|---|
| 1 | Load any map, open the console | The mod's banner after `==== InitGame ====` |
| 2 | New game, Quake II | Intro plays, base1 loads; fight, pick up, weapon wheel, HUD all stock |
| 3 | F1 | The help computer shows the objectives |
| 4 | Quicksave, walk, quickload | Back where you saved, same items |
| 5 | Exit base1 to base2, then load the autosave | Level changes; the autosave loads |
| 6 | The Reckoning and Ground Zero: new game, save, quit to menu, load | Each loads and plays |
| 7 | Quake 64 and Call of the Machine: start each | First map loads and plays |
| 8 | Load the save you made with the stock DLL | It loads |
| 9 | Optional: split-screen coop (needs a controller) | Both players play; level change works |

## B. Multiplayer: the Windows DLL hosting

Still with the mod's DLL installed: Multiplayer → host a game.

| # | Try | Expect |
|---|---|---|
| 10 | Host Deathmatch on q2dm1 with a few bots | Banner; you go straight into play (the host does; others arrive spectating with the menu open); the bots fight; nothing counts in warmup |
| 11 | `ready` | Countdown, FIGHT!, map resets, scores 0; the match ends at the timelimit, intermission, next map |
| 12 | Console: `g_gametype tdm`, `map q2dm1`; then `ctf` on q2ctf1 | Team menu, team skins, team HUD; CTF flags and capture on the HUD |
| 13 | Host Cooperative, play a few minutes | Stock coop, nothing on screen from the mod |
| 14 | Optional, from a second machine: the server browser | Your server shows its mode (Deathmatch, Team, CTF) |

The listen-host fixes (decision 0031). No automated test runs them: CI's
Windows server isn't the retail game.

| # | Try | Expect |
|---|---|---|
| 15 | `set g_remove_ghost_players 1` (off by default; keep it on for rows 16-18), then host online on a custom map with loose textures; read the console | `Downloads: files go out in pieces of 16384 bytes`, `Map textures: N offered`, `Lobby: watching for ghost players`, and no "not a game version this knows" |
| 16 | Load three more maps, then quit to the menu and start single player | No crash; it plays as stock |
| 17 | A friend without the map joins over the internet, and stays 5 minutes | A quick download, the right walls, and they are never dropped from the lobby |
| 18 | They end the game from Task Manager | Gone from the lobby within about a minute, and they can come back |

## C. What Bloody Blastard hasn't covered

Players on BB (Q2RED, the Linux module, retail clients) have played the
menus, scoreboards, HUD, votes, team locks, timeouts, callouts, classic
jumps and teleporters for weeks, so those need no rows here. Check only
what has merged since BB's build, in a retail client against the rig or on
BB once it's deployed.

**First see what BB runs now:** its `g_version` ends in the commit. The rows
below are for everything since `3cd6faf` (2026-11-06), the last deployment
on record; if BB is newer, `git log --oneline <BB's commit>..main` says
which rows players have already covered.

| # | Try | Look for |
|---|---|---|
| 19 | `cmd.sh "set admin_password test"`; in game `admin test`, then `admin` | The list is readable; replies come to you only |
| 20 | `admin readyall`, `admin lockteam`, `admin map q2dm3` | Each works; still an admin on the new map |
| 21 | Three wrong passwords | Locked out, told so |
| 22 | Live match: die and press nothing; die again and press fire | Back by yourself after 3 seconds; fire works after 1 |
| 23 | Live TDM, hurt: `spectate`, then `join` | A death: the message, your weapon drops; you may join again |
| 24 | Live CTF on q2ctf1 | The runes are there after the match goes live |
| 25 | Live Duel with a third player queued: one duellist types `spectate` | A forfeit: the match ends, the winner stays on, the queued player is next |
| 26 | Pick up and use a Quad with another player far away | They hear both |
| 27 | `callvote powerups off`, passed | The Quad is gone after the reload; adrenaline stays |
| 28 | `cmd.sh "set g_inactivity 15"`, then touch nothing | A warning, then moved to spectate (set it back to 120) |

## Report

Results go in `docs/checklists/results/<date>-release.md` (the rows, pass or
fail, with notes), so this file stays a template. Tell Claude the commit
tested and anything that felt wrong; afterwards put the original
`game_x64.dll` back.
