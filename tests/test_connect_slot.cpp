#include "core/connect_slot.h"

#include "doctest.h"

TEST_CASE("connect slot: only the same player's unfinished connection is given back")
{
	const ConnectSlot left{true, false, false, false, "id-1", "Ann", "77-0x10"};
	std::vector<ConnectSlot> slots(8, left);
	slots[1].connected = false;
	slots[2].begun = true; // playing: dropping them could forfeit a match
	slots[3].bot = true;
	slots[4].taken = true; // the other half of a split screen
	slots[5].social_id = "id-2";
	slots[6].name = "Ann_2";
	CHECK(Core_ConnectSlot_Abandoned(slots, "id-1", "Ann", "77-0x10") == std::vector<size_t>{0, 7});
}

TEST_CASE("connect slot: without an ID nobody can be told apart, so nothing is given back")
{
	const std::vector<ConnectSlot> slots{{true, false, false, false, "", "Ann", "77-0x10"}};
	CHECK(Core_ConnectSlot_Abandoned(slots, "", "Ann", "77-0x10").empty());
}

TEST_CASE("connect slot: back on a new connection after a crash, the old slot is left to time out")
{
	const std::vector<ConnectSlot> slots{{true, false, false, false, "id-1", "Ann", "77-0x10"}};
	CHECK(Core_ConnectSlot_Abandoned(slots, "id-1", "Ann", "77-0x20").empty());
	CHECK(Core_ConnectSlot_Abandoned(slots, "id-1", "Ann", "77-0x10") == std::vector<size_t>{0});
}

TEST_CASE("connect slot: an address that names no connection matches nobody")
{
	for (const char *address : {"", "null address"})
	{
		const std::vector<ConnectSlot> slots{{true, false, false, false, "id-1", "Ann", address}};
		CHECK(Core_ConnectSlot_Abandoned(slots, "id-1", "Ann", address).empty());
	}
}
