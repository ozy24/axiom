#include "core/lobby_ghosts.h"

#include <algorithm>

std::vector<std::string> LobbyGhosts::Sweep(double now, const std::string &owner,
                                            const std::vector<LobbyMember> &members)
{
	const bool sound = !owner.empty() && std::any_of(members.begin(), members.end(), [&](const LobbyMember &member)
	                                                 { return member.connected && member.id == owner; });
	if (!sound)
	{
		Clear();
		return {};
	}

	std::vector<std::string> remove;
	std::vector<Absent> still;
	for (const LobbyMember &member : members)
	{
		if (member.connected || member.id.empty() || member.id == owner)
			continue;
		const auto known =
		    std::find_if(absent_.begin(), absent_.end(), [&](const Absent &absent) { return absent.id == member.id; });
		Absent absent = known != absent_.end() ? *known : Absent{member.id, now, -1};
		const double grace = member.service_gone ? kGhostGoneGraceSeconds : kGhostGraceSeconds;
		if (now - absent.since >= grace && (absent.asked < 0 || now - absent.asked >= kGhostRetrySeconds))
		{
			absent.asked = now;
			remove.push_back(member.id);
		}
		still.push_back(absent);
	}
	absent_ = std::move(still);
	return remove;
}
