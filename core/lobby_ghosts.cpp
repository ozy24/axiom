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

	const double passed = last_ < 0 ? 0 : std::clamp(now - last_, 0.0, kGhostMostPerLook);
	last_ = now;
	std::vector<std::string> remove;
	std::vector<Absent> still;
	for (const LobbyMember &member : members)
	{
		if (member.connected || member.id.empty() || member.id == owner)
			continue;
		const auto known =
		    std::find_if(absent_.begin(), absent_.end(), [&](const Absent &absent) { return absent.id == member.id; });
		Absent absent{member.id, 0, 0, false, -1};
		if (known != absent_.end())
		{
			absent = *known;
			absent.waited += passed;
		}
		// Not connected yet looks the same as lost, so once is not enough.
		absent.gone_waited = member.service_gone && absent.gone ? absent.gone_waited + passed : 0;
		absent.gone = member.service_gone;
		const bool over = absent.waited >= kGhostGraceSeconds || absent.gone_waited >= kGhostGoneGraceSeconds;
		if (over && (absent.asked < 0 || now - absent.asked >= kGhostRetrySeconds))
		{
			absent.asked = now;
			remove.push_back(member.id);
		}
		still.push_back(absent);
	}
	absent_ = std::move(still);
	return remove;
}
