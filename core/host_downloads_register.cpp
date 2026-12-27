// Engine-facing part of the faster downloads (core/host_downloads.h).
#include "g_local.h"

#include "core/host_downloads.h"
#include "core/host_downloads_hooks.h"
#include "platform/program_code.h"

namespace
{
int32_t current = kStockDownloadPiece;

void Set(int32_t piece)
{
	if (piece == current)
		return;
	size_t size = 0;
	uint8_t *image = Platform_ProgramImage(size);
	if (!image)
		return;
	if (!Core_HostDownloads_Known(image, size, current))
	{
		gi.Com_Print("Downloads: not a game version this knows, left as it is\n");
		return;
	}
	const auto value = static_cast<uint32_t>(piece);
	const auto stock = static_cast<uint32_t>(current);
	if (!Platform_WriteCode(image + kDownloadPieceAt[0], &value, sizeof(value)))
		gi.Com_Print("Downloads: the system refused the change\n");
	else if (!Platform_WriteCode(image + kDownloadPieceAt[1], &value, sizeof(value)))
	{
		Platform_WriteCode(image + kDownloadPieceAt[0], &stock, sizeof(stock));
		gi.Com_Print("Downloads: the system refused the change\n");
	}
	else
	{
		current = piece;
		gi.Com_PrintFmt("Downloads: files go out in pieces of {} bytes\n", piece);
	}
}
} // namespace

void Core_HostDownloads_LevelStart()
{
	const int32_t setting = gi.cvar("g_host_download_piece", "16384", CVAR_NOFLAGS)->integer;
	Set(game.maxclients > 1 ? Core_HostDownloads_Piece(setting) : kStockDownloadPiece);
}

void Core_HostDownloads_Shutdown()
{
	Set(kStockDownloadPiece);
}
