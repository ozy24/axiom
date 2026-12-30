# 0031: The mod mends four things for games hosted in the stock client

**Decided:** 2026-12-27 (Chris), after Q2RED's fixes for the same faults
could not reach players who host from their own game.

| Fault in a stock host | What the mod does | Off with |
|---|---|---|
| Files go out 1 KB per round trip | Raises the limit to 16 KB, in memory | `g_host_download_piece 0` |
| Lobby members who are gone keep their place | Removes those with no connection to the host (**off by default**) | `g_remove_ghost_players 0` |
| A custom map's wall textures are never offered | Offers the map's loose `.wal` files | `g_offer_map_textures 0` |
| A lost reply to `connect` uses up a second slot | Gives the first slot back | - |

**The first two reach into the running program**, which nothing else in the
mod does. The game module has no other way: the engine offers no call for
either. The terms:

- Only the one build known (size and build stamp; for downloads the code
  around each limit too). Any other is left alone, and the console says so.
- Nothing on disk changes. The download limit is put back when the module
  closes, so another mod loaded next finds stock's.
- For ghosts it only reads memory, and removes through PlayFab functions the
  game ships and never calls. Nobody is removed unless the host finds itself
  among the connected players: if that reading is wrong, all of it is.
- 45 seconds seen without a connection, or the last 10 of them unbroken
  with the lobby service having lost the member too. One look adds at most
  6 seconds, so a stall (a map loading) can't use up a slow join's time. A
  removed player may come straight back.
- On Linux there is no stock host, and Q2RED mends all four itself.

**A slot is given back only to the same connection**, by the address the
engine puts in the userinfo, as the engine itself decides it. Someone who
crashed while joining and is back on a new connection gets another slot: the
engine still holds the old one, and drops whoever is in its slot when it
times out. Q2RED is left to its own fix.

**On by default,** because the people who gain are the host's visitors, who
can't change the host's settings. **Except ghost removal, off since
2026-12-30:** a wrong removal throws a real player out, and it has not been
tried with one online. Turn it on by default once release checklist rows 17
and 18 pass.

**Measured** in the retail game on 2026-12-27, with a simulated player over
LAN and 50 ms of added round trip: a 1.2 MB map at 13.4 KB/s (stock),
107 KB/s (8 KB pieces) and 214 KB/s (16 KB), identical each time; four lost
replies, four slots given back; a lobby member that never connected gone
within 20 seconds.

**Not yet seen:** real players online (Party's relay, not UDP), and a retail
client fetching the textures by itself.

**Known limits:** a second split-screen player on the host whose sign-in
fails has no connection, so may be removed from the lobby. Only `.wal`
textures are offered. The fixes run while a map is loaded. Maps are looked for in
the game's folder and in Saved Games; a folder set with `-userpath` is not. In co-op a returning
player's slot is not given back: a loaded game marks it as in use.

**Reopen if:** the game gets an update (the build check then switches the
first two off until the addresses are found again), or 16 KB pieces cause
dropped connections online: 8192 is the next step down.
