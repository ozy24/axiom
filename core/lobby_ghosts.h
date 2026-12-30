// Ghost players in a lobby hosted from the stock client.
//
// The server browser counts the lobby's member list, which only a player's own
// goodbye shortens: a game that crashes or loses its line stays on it, takes a
// place, and can fill an empty server. The stock host knows who is connected
// but never compares the two. This does, and drops members who have had no
// connection for a while. Q2RED does the same itself. docs/decisions/0031.
#pragma once

#include <string>
#include <vector>

constexpr double kGhostSweepSeconds = 5;
constexpr double kGhostGraceSeconds = 45;     // longer than a slow join takes
constexpr double kGhostGoneGraceSeconds = 10; // the service says it is gone too
constexpr double kGhostRetrySeconds = 30;     // before asking again
// The most one look adds to a wait: after a stall (a map loading, the window
// dragged) the first look can see old lists.
constexpr double kGhostMostPerLook = 6;

struct LobbyMember
{
	std::string id;
	bool connected = false;    // has a connection to this host
	bool service_gone = false; // the lobby service has lost it as well
};

class LobbyGhosts
{
  public:
	// One look at the lobby; returns the ids to remove now. `owner` is this
	// host's id. Unless the owner is itself seen as connected, the picture is
	// not to be trusted, and nobody is removed.
	std::vector<std::string> Sweep(double now, const std::string &owner, const std::vector<LobbyMember> &members);

	void Clear()
	{
		absent_.clear();
		last_ = -1;
	}

  private:
	struct Absent
	{
		std::string id;
		double waited;      // seconds seen without a connection
		double gone_waited; // the latest of them, unbroken, lost to the service too
		bool gone;          // so at the last look
		double asked;       // when removal was last asked for; under 0 is never
	};
	double last_ = -1; // the last look; under 0 is none
	std::vector<Absent> absent_;
};
