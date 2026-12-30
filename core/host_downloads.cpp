#include "core/host_downloads.h"

#include "core/known_program.h"

#include <algorithm>
#include <cstring>

namespace
{
// The instructions around each limit; the limit's own four bytes, at
// `limit_at`, are compared on their own.
constexpr uint8_t kFirst[] = {0xb8, 0, 0, 0, 0, 0x48, 0x89, 0x6c, 0x24, 0x38, 0xbd, 0x01, 0x00, 0x00, 0x00};
constexpr uint8_t kNext[] = {0xb8, 0, 0, 0, 0, 0x3b, 0xf0, 0x0f, 0x4f, 0xf0, 0x49, 0x8d, 0x88, 0xe0, 0x02, 0x01, 0x00};
constexpr size_t kLimitAt = 1;

bool Matches(const uint8_t *image, size_t limit, const uint8_t *code, size_t size, int32_t piece)
{
	const uint8_t *at = image + limit - kLimitAt;
	return std::memcmp(at, code, kLimitAt) == 0 && Core_Little32(image + limit) == static_cast<uint32_t>(piece) &&
	       std::memcmp(at + kLimitAt + 4, code + kLimitAt + 4, size - kLimitAt - 4) == 0;
}
} // namespace

int32_t Core_HostDownloads_Piece(int32_t setting)
{
	return setting <= 0 ? kStockDownloadPiece : std::clamp(setting, kStockDownloadPiece, kMaxDownloadPiece);
}

bool Core_HostDownloads_Known(const uint8_t *image, size_t size, int32_t piece)
{
	if (!Core_KnownProgram(image, size))
		return false;
	return Matches(image, kDownloadPieceAt[0], kFirst, sizeof(kFirst), piece) &&
	       Matches(image, kDownloadPieceAt[1], kNext, sizeof(kNext), piece);
}

int32_t Core_HostDownloads_Current(const uint8_t *image, size_t size)
{
	if (!Core_KnownProgram(image, size))
		return 0;
	const uint32_t piece = Core_Little32(image + kDownloadPieceAt[0]);
	if (piece < static_cast<uint32_t>(kStockDownloadPiece) || piece > static_cast<uint32_t>(kMaxDownloadPiece))
		return 0;
	return Core_HostDownloads_Known(image, size, static_cast<int32_t>(piece)) ? static_cast<int32_t>(piece) : 0;
}
