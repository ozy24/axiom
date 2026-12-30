// Offers a custom map's own wall textures for download.
//
// The stock client downloads a map, its models, sounds and sky, but never
// asks for its wall textures, and draws them as checkers. It does ask for
// every image the server lists by exact path, so the ones the map uses are
// listed as images while it loads. Q2RED does this itself (its ledger A31);
// a game hosted from the stock client doesn't. docs/decisions/0031.
#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

// Bytes of a .bsp needed by Core_MapTextures_Lump.
constexpr size_t kBspHeaderSize = 8 + 19 * 8;
// Image slots left for the game: a full table drops the map.
constexpr size_t kMapTexturesReserve = 256;

// Where the texture list lies in a .bsp, from its header: IBSP, or QBSP, the
// rerelease's format for large maps, whose texture list is the same. False if this isn't
// a Quake II map or the list lies outside the file.
bool Core_MapTextures_Lump(std::string_view header, size_t file_size, size_t &offset, size_t &length);

// The texture names in that list, each once whatever its case, in file order.
// Names that could leave the textures folder, or are too long, are left out.
std::vector<std::string> Core_MapTextures_Names(std::string_view lump);

// The "textures/<name>.wal" paths to list: those `is_loose` finds as files of
// their own (stock ones are in the pak everyone has), at most `room`.
std::vector<std::string> Core_MapTextures_Offer(const std::vector<std::string> &names, size_t room,
                                                const std::function<bool(const std::string &)> &is_loose);
