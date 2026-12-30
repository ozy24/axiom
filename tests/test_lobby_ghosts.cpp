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

namespace
{
// Looks every five seconds from `from` up to, not including, `to`; true if
// nobody was to be removed.
bool Quiet(LobbyGhosts &ghosts, double from, double to, const std::vector<LobbyMember> &members)
{
	bool quiet = true;
	for (double now = from; now < to; now += 5)
		quiet &= ghosts.Sweep(now, "host", members).empty();
	return quiet;
}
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
	CHECK(Quiet(ghosts, 100, 145, {kHost, kGhost}));
	CHECK(ghosts.Sweep(145, "host", {kHost, kGhost}) == Ids{"ghost"});
	CHECK(Quiet(ghosts, 150, 175, {kHost, kGhost}));
	CHECK(ghosts.Sweep(175, "host", {kHost, kGhost}) == Ids{"ghost"});
}

TEST_CASE("lobby ghosts: connecting, or leaving and coming back, starts the wait again")
{
	LobbyGhosts ghosts;
	const LobbyMember arrived{"ghost", true, false};
	CHECK(Quiet(ghosts, 100, 140, {kHost, kGhost}));
	ghosts.Sweep(140, "host", {kHost, arrived});
	CHECK(Quiet(ghosts, 145, 190, {kHost, kGhost}));
	CHECK(ghosts.Sweep(190, "host", {kHost}).empty());
	CHECK(Quiet(ghosts, 200, 245, {kHost, kGhost}));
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

TEST_CASE("lobby ghosts: time nobody was looking barely counts")
{
	LobbyGhosts ghosts;
	ghosts.Sweep(100, "host", {kHost, kGhost, kGone});
	CHECK(ghosts.Sweep(200, "host", {kHost, kGhost, kGone}).empty()); // a map took its time loading
}

TEST_CASE("lobby ghosts: a slow join seen once as lost isn't")
{
	LobbyGhosts ghosts;
	CHECK(Quiet(ghosts, 100, 120, {kHost, kGhost}));
	CHECK(ghosts.Sweep(120, "host", {kHost, kGone}).empty());
	CHECK(ghosts.Sweep(125, "host", {kHost, kGhost}).empty()); // the service has them again
	CHECK(ghosts.Sweep(130, "host", {kHost, kGone}).empty());
	CHECK(ghosts.Sweep(135, "host", {kHost, kGone}).empty());
	CHECK(ghosts.Sweep(140, "host", {kHost, kGone}) == Ids{"ghost"});
}
