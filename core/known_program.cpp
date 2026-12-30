#include "core/known_program.h"

namespace
{
// quake2ex_steam.exe, SHA-256 23b68ce9...99069c9.
constexpr uint32_t kBuildStamp = 0x68fa87a7;
constexpr size_t kImageSize = 0x25bb000;
} // namespace

uint32_t Core_Little32(const uint8_t *at)
{
	return static_cast<uint32_t>(at[0]) | static_cast<uint32_t>(at[1]) << 8 | static_cast<uint32_t>(at[2]) << 16 |
	       static_cast<uint32_t>(at[3]) << 24;
}

bool Core_KnownProgram(const uint8_t *image, size_t size)
{
	if (!image || size != kImageSize)
		return false;
	const uint32_t pe = Core_Little32(image + 0x3c);
	return pe <= 0x1000 && Core_Little32(image + pe) == 0x4550 && Core_Little32(image + pe + 8) == kBuildStamp;
}
