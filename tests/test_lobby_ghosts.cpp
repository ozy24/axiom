#include "core/lobby_ghosts.h"

#include "doctest.h"

namespace
{
using Ids = std::vector<std::string>;

const LobbyMember kHost{"host", true, false};
const LobbyMember kPlayer{"player", true, false};
const LobbyMember kGhost{"ghost", false, false};
const LobbyMember kGone{"ghost", false, true};
} // namespace

TEST_CASE("lobby ghosts: a member without a connection goes after the wait, a player never")
{
	LobbyGhosts ghosts;
	for (double now = 100; now < 145; now += 5)
		CHECK(ghosts.Sweep(now, "host", {kHost, kPlayer, kGhost}).empty());
	CHECK(ghosts.Sweep(145, "host", {kHost, kPlayer, kGhost}) == Ids{"ghost"});
}

TEST_CASE("lobby ghosts: one the service has lost too goes sooner")
{
	LobbyGhosts ghosts;
	CHECK(ghosts.Sweep(100, "host", {kHost, kGone}).empty());
	CHECK(ghosts.Sweep(105, "host", {kHost, kGone}).empty());
	CHECK(ghosts.Sweep(110, "host", {kHost, kGone}) == Ids{"ghost"});
}

TEST_CASE("lobby ghosts: a removal that doesn't take is asked for again, not every time")
{
	LobbyGhosts ghosts;
	ghosts.Sweep(100, "host", {kHost, kGhost});
	CHECK(ghosts.Sweep(145, "host", {kHost, kGhost}) == Ids{"ghost"});
	CHECK(ghosts.Sweep(150, "host", {kHost, kGhost}).empty());
	CHECK(ghosts.Sweep(175, "host", {kHost, kGhost}) == Ids{"ghost"});
}

TEST_CASE("lobby ghosts: connecting, or leaving and coming back, starts the wait again")
{
	LobbyGhosts ghosts;
	const LobbyMember arrived{"ghost", true, false};
	ghosts.Sweep(100, "host", {kHost, kGhost});
	ghosts.Sweep(140, "host", {kHost, arrived});
	CHECK(ghosts.Sweep(150, "host", {kHost, kGhost}).empty());
	CHECK(ghosts.Sweep(190, "host", {kHost}).empty());
	CHECK(ghosts.Sweep(200, "host", {kHost, kGhost}).empty());
	CHECK(ghosts.Sweep(245, "host", {kHost, kGhost}) == Ids{"ghost"});
}

TEST_CASE("lobby ghosts: nobody goes unless the host sees itself connected")
{
	LobbyGhosts ghosts;
	const LobbyMember unseen{"host", false, false};
	for (double now = 100; now < 400; now += 5)
	{
		CHECK(ghosts.Sweep(now, "host", {unseen, kGhost}).empty());
		CHECK(ghosts.Sweep(now, "", {kHost, kGhost}).empty());
		CHECK(ghosts.Sweep(now, "host", {kPlayer, kGhost}).empty());
	}
	// and the wait counts only from when it does
	CHECK(ghosts.Sweep(400, "host", {kHost, kGhost}).empty());
}
