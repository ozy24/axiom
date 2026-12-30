#!/usr/bin/env python3
"""Logic stays off the engine (AGENTS.md: the Host seam).

Files under core/ and gametypes/ may include g_local.h (and so touch gi, level,
globals or g_edicts) only if they are adapters, named *_register.cpp or
*_gi.cpp. Everything else talks to the engine through Host and is unit-tested
with tests/fake_host.h. Adapters are kept out of the game_tests target.

Paths made from text, or turned back into it, go through core/paths.h:
std::filesystem reads plain strings in Windows' own code page and throws on
the engine's UTF-8 where the two can't agree.

    scripts/check_core_seam.py
"""

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]g_local\.h[>"]', re.MULTILINE)
PLAIN_PATH = re.compile(r"filesystem::path(\s+[a-z_]\w*)?\s*[({]|\.(generic_)?string\(\)")
ADAPTER = re.compile(r"(_register|_gi)\.cpp$")


def main():
    problems, paths = [], []
    for top in ("core", "gametypes"):
        for path in sorted((ROOT / top).rglob("*")) if (ROOT / top).exists() else []:
            if path.suffix not in (".cpp", ".h") or not path.is_file():
                continue
            text = path.read_text(encoding="utf-8")
            if path.name != "paths.cpp":
                paths += [f"{path.relative_to(ROOT)}:{n}" for n, line in enumerate(text.splitlines(), 1)
                          if PLAIN_PATH.search(line)]
            if INCLUDE.search(text) and not ADAPTER.search(path.name):
                problems.append(str(path.relative_to(ROOT)))
    if problems:
        print("check_core_seam: FAIL - logic files include g_local.h:")
        for p in problems:
            print(f"  {p}")
        print("Use Host (core/host.h) instead, or move the engine calls into a *_register.cpp / *_gi.cpp adapter.")
        sys.exit(1)
    if paths:
        print("check_core_seam: FAIL - use Core_Path / Core_PathText (core/paths.h):")
        for p in paths:
            print(f"  {p}")
        sys.exit(1)
    print("check_core_seam: ok")


if __name__ == "__main__":
    main()
