// The code of the program that loaded this module, for the one place that
// changes it (core/host_downloads.h). Windows only: elsewhere there is none.
#pragma once

#include <cstddef>
#include <cstdint>

// The running program's image in memory and its size, or null.
uint8_t *Platform_ProgramImage(size_t &size);

// Overwrites code in that image. False, with nothing changed, if refused.
bool Platform_WriteCode(uint8_t *at, const void *data, size_t size);
