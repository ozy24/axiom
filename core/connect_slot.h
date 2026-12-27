// Gives back the player slot of someone whose connection has to start again.
//
// The server's answer to `connect` can be lost. The client then asks again,
// and the stock server forgets its first record of them without telling the
// game, so each repeat took one more slot until the next map. Q2RED drops the
// first one itself (its ledger A75). docs/decisions/0031.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

struct ConnectSlot
{
	bool connected = false;
	bool begun = false; // has entered the game
	bool bot = false;
	bool taken = false; // already chosen for another player on this connection
	std::string social_id;
	std::string name;
};

// The slots that the player now connecting left behind: connected, never
// entered the game, and the same ID and name. Somebody already playing is
// never one, since a game may count that as leaving a match.
std::vector<size_t> Core_ConnectSlot_Abandoned(const std::vector<ConnectSlot> &slots, std::string_view social_id,
                                               std::string_view name);
