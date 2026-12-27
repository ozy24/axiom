#include "core/host_downloads.h"

#include "doctest.h"

#include <cstring>
#include <vector>

namespace
{
constexpr size_t kSize = 0x25bb000;

void Put(std::vector<uint8_t> &image, size_t at, std::initializer_list<uint8_t> bytes)
{
	std::copy(bytes.begin(), bytes.end(), image.begin() + static_cast<std::ptrdiff_t>(at));
}

// The bytes of the real program that the check reads.
std::vector<uint8_t> Program()
{
	std::vector<uint8_t> image(kSize, 0);
	Put(image, 0x3c, {0x80, 0x00, 0x00, 0x00});
	Put(image, 0x80, {'P', 'E', 0, 0});
	Put(image, 0x88, {0xa7, 0x87, 0xfa, 0x68});
	Put(image, 0x39023e, {0xb8, 0x00, 0x04, 0x00, 0x00, 0x48, 0x89, 0x6c, 0x24, 0x38, 0xbd, 0x01, 0x00, 0x00, 0x00});
	Put(image, 0x390670,
	    {0xb8, 0x00, 0x04, 0x00, 0x00, 0x3b, 0xf0, 0x0f, 0x4f, 0xf0, 0x49, 0x8d, 0x88, 0xe0, 0x02, 0x01, 0x00});
	return image;
}
} // namespace

TEST_CASE("host downloads: the piece size stays between stock's and what a message holds")
{
	CHECK(Core_HostDownloads_Piece(0) == 1024);
	CHECK(Core_HostDownloads_Piece(-5) == 1024);
	CHECK(Core_HostDownloads_Piece(100) == 1024);
	CHECK(Core_HostDownloads_Piece(8192) == 8192);
	CHECK(Core_HostDownloads_Piece(1 << 30) == 16384);
}

TEST_CASE("host downloads: only the exact program is touched")
{
	std::vector<uint8_t> image = Program();
	REQUIRE(Core_HostDownloads_Known(image.data(), image.size(), 1024));
	CHECK(Core_HostDownloads_Current(image.data(), image.size()) == 1024);
	CHECK_FALSE(Core_HostDownloads_Known(image.data(), image.size() - 1, 1024));
	CHECK_FALSE(Core_HostDownloads_Known(nullptr, 0, 1024));
	CHECK_FALSE(Core_HostDownloads_Known(image.data(), image.size(), 8192));
	for (size_t at : {size_t{0x88}, size_t{0x80}, size_t{0x39023e}, size_t{0x390247}, size_t{0x390240},
	                  size_t{0x390675}, size_t{0x390680}, size_t{0x390672}})
	{
		std::vector<uint8_t> other = image;
		other[at] ^= 0x10;
		CHECK_FALSE(Core_HostDownloads_Known(other.data(), other.size(), 1024));
	}
}

TEST_CASE("host downloads: after the change it is known by the new size, so it can be put back")
{
	std::vector<uint8_t> image = Program();
	const uint32_t piece = 8192;
	for (size_t at : kDownloadPieceAt)
		std::memcpy(&image[at], &piece, sizeof(piece));
	CHECK(Core_HostDownloads_Known(image.data(), image.size(), 8192));
	CHECK(Core_HostDownloads_Current(image.data(), image.size()) == 8192);
	image[kDownloadPieceAt[1]] ^= 0x10; // the two differ: somebody else's work
	CHECK(Core_HostDownloads_Current(image.data(), image.size()) == 0);
	CHECK_FALSE(Core_HostDownloads_Known(image.data(), image.size(), 1024));
}
