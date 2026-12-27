#include "core/host_downloads.h"

#include <algorithm>
#include <cstring>

namespace
{
// quake2ex_steam.exe, SHA-256 23b68ce9...99069c9.
constexpr uint32_t kBuildStamp = 0x68fa87a7;
constexpr size_t kImageSize = 0x25bb000;

// The instructions around each limit; the limit's own four bytes, at
// `limit_at`, are compared on their own.
constexpr uint8_t kFirst[] = {0xb8, 0, 0, 0, 0, 0x48, 0x89, 0x6c, 0x24, 0x38, 0xbd, 0x01, 0x00, 0x00, 0x00};
constexpr uint8_t kNext[] = {0xb8, 0, 0, 0, 0, 0x3b, 0xf0, 0x0f, 0x4f, 0xf0, 0x49, 0x8d, 0x88, 0xe0, 0x02, 0x01, 0x00};
constexpr size_t kLimitAt = 1;

uint32_t Little32(const uint8_t *at)
{
	return static_cast<uint32_t>(at[0]) | static_cast<uint32_t>(at[1]) << 8 | static_cast<uint32_t>(at[2]) << 16 |
	       static_cast<uint32_t>(at[3]) << 24;
}

bool Matches(const uint8_t *image, size_t limit, const uint8_t *code, size_t size, int32_t piece)
{
	const uint8_t *at = image + limit - kLimitAt;
	return std::memcmp(at, code, kLimitAt) == 0 && Little32(image + limit) == static_cast<uint32_t>(piece) &&
	       std::memcmp(at + kLimitAt + 4, code + kLimitAt + 4, size - kLimitAt - 4) == 0;
}
} // namespace

int32_t Core_HostDownloads_Piece(int32_t setting)
{
	return setting <= 0 ? kStockDownloadPiece : std::clamp(setting, kStockDownloadPiece, kMaxDownloadPiece);
}

bool Core_HostDownloads_Known(const uint8_t *image, size_t size, int32_t piece)
{
	if (!image || size != kImageSize)
		return false;
	const uint32_t pe = Little32(image + 0x3c);
	if (pe > 0x1000 || Little32(image + pe) != 0x4550 || Little32(image + pe + 8) != kBuildStamp)
		return false;
	return Matches(image, kDownloadPieceAt[0], kFirst, sizeof(kFirst), piece) &&
	       Matches(image, kDownloadPieceAt[1], kNext, sizeof(kNext), piece);
}
