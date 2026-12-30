// The program that loaded this module, for the fixes to a game hosted in the
// stock client (docs/decisions/0031). Windows only: elsewhere there is none.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>

// The running program's image in memory and its size, or null.
uint8_t *Platform_ProgramImage(size_t &size);

// Overwrites code in that image. False, with nothing changed, if refused.
bool Platform_WriteCode(uint8_t *at, const void *data, size_t size);

// A function of a library the program has already loaded, or null.
void *Platform_LoadedFunction(const char *library, const char *name);

// The folder in Saved Games where the stock game keeps what it downloaded, and
// looks for files before its own folder. Empty if there is none.
std::filesystem::path Platform_UserFolder();
