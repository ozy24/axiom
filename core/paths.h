// File paths to and from text. The engine's strings (basedir, a cvar) are
// UTF-8, but std::filesystem reads a plain string on Windows in the system's
// own code page, and throws where the two can't agree: a game installed under
// a Chinese folder name, say. Every path the module makes from text, or
// prints, goes through here (scripts/check_core_seam.py).
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

// The path `text` names. Text that isn't UTF-8 is taken byte for byte; it may
// name no file, but never throws.
std::filesystem::path Core_Path(std::string_view text);

// The path as UTF-8 with forward slashes, for the console.
std::string Core_PathText(const std::filesystem::path &path);
