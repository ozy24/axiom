#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <knownfolders.h>
#include <objbase.h>
#include <shlobj.h>

#include "platform/program_code.h"

#include <cstring>

uint8_t *Platform_ProgramImage(size_t &size)
{
	size = 0;
	auto *image = reinterpret_cast<uint8_t *>(GetModuleHandleW(nullptr));
	if (!image)
		return nullptr;
	const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
	const auto *pe = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(image + dos->e_lfanew);
	size = pe->OptionalHeader.SizeOfImage;
	return image;
}

bool Platform_WriteCode(uint8_t *at, const void *data, size_t size)
{
	DWORD old = 0;
	if (!VirtualProtect(at, size, PAGE_EXECUTE_READWRITE, &old))
		return false;
	std::memcpy(at, data, size);
	VirtualProtect(at, size, old, &old);
	FlushInstructionCache(GetCurrentProcess(), at, size);
	return true;
}

void *Platform_LoadedFunction(const char *library, const char *name)
{
	const HMODULE module = GetModuleHandleA(library);
	return module ? reinterpret_cast<void *>(GetProcAddress(module, name)) : nullptr;
}

std::filesystem::path Platform_UserFolder()
{
	std::filesystem::path folder;
	PWSTR saved_games = nullptr;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_SavedGames, 0, nullptr, &saved_games)))
		folder = std::filesystem::path(saved_games) / "Nightdive Studios" / "Quake II";
	CoTaskMemFree(saved_games);
	return folder;
}
