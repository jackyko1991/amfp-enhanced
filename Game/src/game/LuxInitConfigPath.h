/*
 * AMFP-2026: choose the main init config. The Enhanced exe prefers amfp_enhanced/main_init.cfg, which
 * points at our own game.cfg, resources.cfg (with /amfp_enhanced/override first) and lang folder, so the Steam
 * install's files are never edited. Unit tested in tests/cpp/test_init_config_path.cpp.
 */
#ifndef LUX_INIT_CONFIG_PATH_H
#define LUX_INIT_CONFIG_PATH_H

static const wchar_t* const kLuxInitConfig2026 = L"amfp_enhanced/main_init.cfg";
static const wchar_t* const kLuxInitConfigStock = L"config/main_init.cfg";

/**
 * afFileExists is injected so tests need no file system.
 */
inline const wchar_t* LuxChooseInitConfig(bool (*afFileExists)(const wchar_t*))
{
	if(afFileExists(kLuxInitConfig2026)) return kLuxInitConfig2026;
	return kLuxInitConfigStock;
}

#include <string>

/** Start map given as "-map <file>"; anything else (e.g. the launcher path Steam passes with
 * "%command%") is not a map. Stock took any command line minus 5 characters as a map. */
inline std::string LuxStartMapFromCommandLine(const std::string& asLine)
{
	size_t a = asLine.find_first_not_of(' ');
	if(a == std::string::npos || asLine.compare(a, 5, "-map ") != 0) return "";
	size_t b = asLine.find_first_not_of(' ', a + 5);
	if(b == std::string::npos) return "";
	size_t e = asLine.find_last_not_of(' ');
	return asLine.substr(b, e - b + 1);
}

/** AMFP-2026: "-options" anywhere on the command line (Steam appends its own arguments): open the
 * title menu with Options showing, no logos. Steam's "Run Settings Launcher" on macOS starts the
 * game this way (tools/macos/steam_starter.c), standing in for the old 32-bit settings launcher. */
inline bool LuxStartInOptionsFromCommandLine(const std::string& asLine)
{
	size_t p = 0;
	while((p = asLine.find("-options", p)) != std::string::npos)
	{
		bool bStart = p == 0 || asLine[p - 1] == ' ';
		bool bEnd = p + 8 == asLine.size() || asLine[p + 8] == ' ';
		if(bStart && bEnd) return true;
		p += 8;
	}
	return false;
}

#endif
