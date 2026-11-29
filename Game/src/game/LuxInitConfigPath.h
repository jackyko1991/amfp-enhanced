/*
 * AMFP-2026: choose the main init config. Our exe prefers amfp2026/main_init.cfg, which points at
 * our own game.cfg, resources.cfg (with /amfp2026/override first) and lang folder, so the Steam
 * install's files are never edited. Unit tested in tests/cpp/test_init_config_path.cpp.
 */
#ifndef LUX_INIT_CONFIG_PATH_H
#define LUX_INIT_CONFIG_PATH_H

static const wchar_t* const kLuxInitConfig2026 = L"amfp2026/main_init.cfg";
static const wchar_t* const kLuxInitConfigStock = L"config/main_init.cfg";

/**
 * afFileExists is injected so tests need no file system.
 */
inline const wchar_t* LuxChooseInitConfig(bool (*afFileExists)(const wchar_t*))
{
	if(afFileExists(kLuxInitConfig2026)) return kLuxInitConfig2026;
	return kLuxInitConfigStock;
}

#endif
