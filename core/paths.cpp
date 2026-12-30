#include "core/paths.h"

#include <cstdint>

namespace
{
bool IsUtf8(std::string_view text)
{
	for (size_t i = 0; i < text.size();)
	{
		const auto lead = static_cast<unsigned char>(text[i]);
		const size_t length = lead < 0x80 ? 1 : lead >> 5 == 6 ? 2 : lead >> 4 == 14 ? 3 : lead >> 3 == 30 ? 4 : 0;
		if (!length || length > text.size() - i)
			return false;
		uint32_t code = length == 1 ? lead : lead & (0x7fu >> length);
		for (size_t k = 1; k < length; ++k)
		{
			const auto next = static_cast<unsigned char>(text[i + k]);
			if (next >> 6 != 2)
				return false;
			code = code << 6 | (next & 0x3fu);
		}
		constexpr uint32_t least[] = {0, 0, 0x80, 0x800, 0x10000};
		if (code < least[length] || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff))
			return false;
		i += length;
	}
	return true;
}
} // namespace

std::filesystem::path Core_Path(std::string_view text)
{
	if (IsUtf8(text))
		return std::filesystem::u8path(text.begin(), text.end());
#ifdef _WIN32
	std::wstring wide;
	for (const char c : text)
		wide.push_back(static_cast<wchar_t>(static_cast<unsigned char>(c)));
	return std::filesystem::path(wide);
#else
	return std::filesystem::path(std::string(text));
#endif
}

std::string Core_PathText(const std::filesystem::path &path)
{
	try
	{
		return path.generic_u8string();
	}
	catch (const std::exception &)
	{
		return "(a path that can't be shown)"; // a Windows name that isn't valid UTF-16
	}
}
