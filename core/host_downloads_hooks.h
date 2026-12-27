// The hooks into id's code for core/host_downloads.h.
#pragma once

// From SpawnEntities: applies g_host_download_piece.
void Core_HostDownloads_LevelStart();

// From ShutdownGame: puts the stock limit back, for whatever is loaded next.
void Core_HostDownloads_Shutdown();
