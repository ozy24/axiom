// The one build of the stock game that the listen-host fixes know, by what
// lies where in its memory. Anything else is left alone. docs/decisions/0031.
#pragma once

#include <cstddef>
#include <cstdint>

// A little-endian 32-bit number in the image.
uint32_t Core_Little32(const uint8_t *at);

// True if `image` is that build: its size and its build stamp.
bool Core_KnownProgram(const uint8_t *image, size_t size);
