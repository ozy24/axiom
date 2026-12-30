// Engine-facing part of the map texture offer (core/map_textures.h).
#include "g_local.h"

#include "core/host_files.h"
#include "core/map_textures.h"
#include "core/map_textures_hooks.h"
#include "core/paths.h"
#include "platform/program_code.h"

#include <filesystem>
#include <fstream>

namespace
{
bool On(const char *name)
{
	return gi.cvar(name, "1", CVAR_NOFLAGS)->integer != 0;
}

// The folders whose loose files a client can download from this host, in the
// order the engine looks: the mod's before baseq2, Saved Games before its own.
std::vector<std::filesystem::path> GameFolders()
{
	const std::filesystem::path base = Core_Path(gi.cvar("basedir", "", CVAR_NOFLAGS)->string);
	const char *game = gi.cvar("game", "", CVAR_NOFLAGS)->string;
	const std::filesystem::path user = Platform_UserFolder();
	std::vector<std::filesystem::path> folders;
	for (const char *name : {game, "baseq2"})
		if (*name)
		{
			if (!user.empty())
				folders.push_back(user / Core_Path(name));
			folders.push_back(base / Core_Path(name));
		}
	return folders;
}

bool Find(const std::vector<std::filesystem::path> &folders, const std::string &file, std::filesystem::path &found)
{
	std::error_code error;
	const std::filesystem::path relative = Core_Path(file);
	for (const auto &folder : folders)
		if (std::filesystem::is_regular_file(folder / relative, error))
		{
			found = folder / relative;
			return true;
		}
	return false;
}

std::string ReadPart(std::ifstream &in, size_t offset, size_t length)
{
	std::string data(length, '\0');
	in.seekg(static_cast<std::streamoff>(offset));
	in.read(data.data(), static_cast<std::streamsize>(length));
	return in ? data : std::string();
}
} // namespace

void Core_MapTextures_LevelStart()
{
	// Q2RED offers them itself, and nobody downloads in single player.
	if (game.maxclients <= 1 || Core_HostFiles_Available() || !On("g_offer_map_textures") || !On("allow_download") ||
	    !On("allow_download_maps"))
		return;

	const auto folders = GameFolders();
	std::filesystem::path map;
	if (!Find(folders, std::string("maps/") + level.mapname + ".bsp", map))
		return; // a stock map, in the pak every client has

	std::error_code error;
	const auto size = std::filesystem::file_size(map, error);
	std::ifstream in(map, std::ios::binary);
	size_t offset = 0, length = 0;
	if (error || !in ||
	    !Core_MapTextures_Lump(ReadPart(in, 0, kBspHeaderSize), static_cast<size_t>(size), offset, length))
	{
		gi.Com_PrintFmt("Map textures: can't read {}\n", Core_PathText(map));
		return;
	}

	size_t used = 1;
	while (used < MAX_IMAGES && *gi.get_configstring(CS_IMAGES + static_cast<int>(used)))
		++used;
	const size_t limit = MAX_IMAGES - kMapTexturesReserve;
	std::filesystem::path ignored;
	const auto paths =
	    Core_MapTextures_Offer(Core_MapTextures_Names(ReadPart(in, offset, length)), used < limit ? limit - used : 0,
	                           [&](const std::string &path) { return Find(folders, path, ignored); });
	for (const std::string &path : paths)
		gi.imageindex(path.c_str());
	if (!paths.empty())
		gi.Com_PrintFmt("Map textures: {} offered for download\n", paths.size());
}
