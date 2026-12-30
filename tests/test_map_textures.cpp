#include "core/map_textures.h"

#include "doctest.h"

#include <cstdint>

namespace
{
void Put32(std::string &data, size_t at, uint32_t value)
{
	for (size_t i = 0; i < 4; ++i)
		data[at + i] = static_cast<char>(value >> (8 * i));
}

std::string Header(uint32_t version, uint32_t offset, uint32_t length)
{
	std::string h(kBspHeaderSize, '\0');
	h.replace(0, 4, "IBSP");
	Put32(h, 4, version);
	Put32(h, 48, offset);
	Put32(h, 52, length);
	return h;
}

std::string Lump(const std::vector<std::string> &names)
{
	std::string lump;
	for (const std::string &name : names)
	{
		std::string entry(76, '\0');
		entry.replace(40, name.size(), name);
		lump += entry;
	}
	return lump;
}
} // namespace

TEST_CASE("map textures: the list is found in the header, and only inside the file")
{
	size_t offset = 0, length = 0;
	REQUIRE(Core_MapTextures_Lump(Header(38, 200, 152), 352, offset, length));
	CHECK(offset == 200);
	CHECK(length == 152);
	CHECK_FALSE(Core_MapTextures_Lump(Header(38, 200, 153), 352, offset, length));
	CHECK_FALSE(Core_MapTextures_Lump(Header(38, 0xffffffffu, 8), 352, offset, length));
	CHECK_FALSE(Core_MapTextures_Lump(Header(38, 8, 0xffffffffu), 352, offset, length));
	CHECK(Core_MapTextures_Lump(Header(38, 200, 152).replace(0, 4, "QBSP"), 352, offset, length));
	CHECK_FALSE(Core_MapTextures_Lump(Header(38, 200, 152).replace(0, 4, "XBSP"), 352, offset, length));
	CHECK_FALSE(Core_MapTextures_Lump(Header(29, 200, 152), 352, offset, length));
	CHECK_FALSE(Core_MapTextures_Lump("IBSP", 352, offset, length));
	CHECK_FALSE(Core_MapTextures_Lump("", 0, offset, length));
}

TEST_CASE("map textures: each name once, whatever its case, and none that leaves the folder")
{
	const auto names = Core_MapTextures_Names(
	    Lump({"mymap/wall1", "e1u1/metal", "MYMAP/Wall1", "", "../secret", "/etc/x", "a\\b", "c:x", "mymap/+0lamp"}));
	CHECK(names == std::vector<std::string>{"mymap/wall1", "e1u1/metal", "mymap/+0lamp"});
	CHECK(Core_MapTextures_Names(Lump({std::string(32, 'x')})).size() == 1); // no terminator
	CHECK(Core_MapTextures_Names(Lump({"a"}).substr(0, 75)).empty());        // cut short
}

TEST_CASE("map textures: only loose files are offered, and never more than there is room for")
{
	const std::vector<std::string> names{"a/one", "a/stock", "a/two", "a/three"};
	const auto loose = [](const std::string &path) { return path != "textures/a/stock.wal"; };
	CHECK(Core_MapTextures_Offer(names, 9, loose) ==
	      std::vector<std::string>{"textures/a/one.wal", "textures/a/two.wal", "textures/a/three.wal"});
	CHECK(Core_MapTextures_Offer(names, 2, loose).size() == 2);
	CHECK(Core_MapTextures_Offer(names, 0, loose).empty());
}
