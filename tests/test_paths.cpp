#include "core/paths.h"

#include "doctest.h"

#include <fstream>

TEST_CASE("paths: UTF-8 text names the same file whatever the system's code page")
{
	// "Игры 游戏 é" in UTF-8
	const std::string name = "\xd0\x98\xd0\xb3\xd1\x80\xd1\x8b \xe6\xb8\xb8\xe6\x88\x8f \xc3\xa9";
	const std::filesystem::path path = Core_Path(name);
	CHECK(path == std::filesystem::path(U"\u0418\u0433\u0440\u044b \u6e38\u620f \u00e9"));
	CHECK(Core_PathText(path / "maps") == name + "/maps");

	const std::filesystem::path folder = std::filesystem::temp_directory_path() / Core_Path("paths-test " + name);
	std::filesystem::create_directories(folder);
	std::ofstream(folder / "a.txt") << "here";
	CHECK(std::filesystem::is_regular_file(Core_Path(Core_PathText(folder)) / "a.txt"));
	std::filesystem::remove_all(folder);
}

TEST_CASE("paths: text that isn't UTF-8 never throws")
{
	for (const char *text :
	     {"", "\xff", "caf\xe9", "\xc0\xaf", "\xe6\xb8", "\xed\xa0\x80", "\xf5\x80\x80\x80", "a\x80"})
		CHECK_NOTHROW(Core_PathText(Core_Path(text)));
	CHECK(Core_Path("").empty());
}
