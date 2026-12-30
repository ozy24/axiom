// Faster downloads from a game hosted in the stock client.
//
// The stock server sends one piece of a file per round trip, at most 1 KB, so
// a player 50 ms away gets 20 KB a second whatever their line. The limit is a
// number in the program's code, in two places. This raises it in memory, only
// in the exact build known here, and puts it back when the module closes. No
// file is changed and joining players need nothing. docs/decisions/0031.
#pragma once

#include <cstddef>
#include <cstdint>

constexpr int32_t kStockDownloadPiece = 1024;
constexpr int32_t kMaxDownloadPiece = 16384;

// The piece size for g_host_download_piece: 0 and less is stock's.
int32_t Core_HostDownloads_Piece(int32_t setting);

// True if `image` is the known build with both limits reading `piece`: its
// build stamp, its size, and the code around each limit.
bool Core_HostDownloads_Known(const uint8_t *image, size_t size, int32_t piece);

// What both limits read now, or 0 if this is not the known build.
int32_t Core_HostDownloads_Current(const uint8_t *image, size_t size);

// Where the two limits lie in that build, from the start of the image.
constexpr size_t kDownloadPieceAt[] = {0x39023f, 0x390671};
