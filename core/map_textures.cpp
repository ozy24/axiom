#include "core/map_textures.h"

#include <algorithm>
#include <cstdint>
#include <unordered_set>

namespace
{
constexpr size_t kTexinfoLump = 5;
constexpr size_t kTexinfoSize = 76;
constexpr size_t kNameOffset = 40;
constexpr size_t kNameSize = 32;
constexpr size_t kMaxPath = 64; // the engine's MAX_QPATH, terminator included

uint32_t Little32(std::string_view data, size_t at)
{
	uint32_t value = 0;
	for (size_t i = 0; i < 4; ++i)
		value |= static_cast<uint32_t>(static_cast<unsigned char>(data[at + i])) << (8 * i);
	return value;
}

std::string Path(const std::string &name)
{
	return "textures/" + name + ".wal";
}

bool Safe(const std::string &name)
{
	if (name.empty() || name.front() == '/' || name.find("..") != std::string::npos || Path(name).size() >= kMaxPath)
		return false;
	return std::all_of(
	    name.begin(), name.end(), [](char c)
	    { return c > ' ' && c < 0x7f && c != '\\' && c != ':' && c != '"' && c != '%' && c != '$' && c != ';'; });
}
} // namespace

bool Core_MapTextures_Lump(std::string_view header, size_t file_size, size_t &offset, size_t &length)
{
	if (header.size() < kBspHeaderSize || (header.substr(0, 4) != "IBSP" && header.substr(0, 4) != "QBSP") ||
	    Little32(header, 4) != 38)
		return false;
	offset = Little32(header, 8 + kTexinfoLump * 8);
	length = Little32(header, 8 + kTexinfoLump * 8 + 4);
	return offset <= file_size && length <= file_size - offset;
}

std::vector<std::string> Core_MapTextures_Names(std::string_view lump)
{
	std::vector<std::string> names;
	std::unordered_set<std::string> seen;
	for (size_t at = 0; at + kTexinfoSize <= lump.size(); at += kTexinfoSize)
	{
		const std::string_view field = lump.substr(at + kNameOffset, kNameSize);
		const std::string name(field.substr(0, field.find('\0')));
		std::string key = name;
		for (char &c : key)
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
		if (Safe(name) && seen.insert(key).second)
			names.push_back(name);
	}
	return names;
}

std::vector<std::string> Core_MapTextures_Offer(const std::vector<std::string> &names, size_t room,
                                                const std::function<bool(const std::string &)> &is_loose)
{
	std::vector<std::string> paths;
	for (const std::string &name : names)
	{
		if (paths.size() >= room)
			break;
		if (std::string path = Path(name); is_loose(path))
			paths.push_back(std::move(path));
	}
	return paths;
}
