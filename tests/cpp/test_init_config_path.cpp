// Unit tests for LuxChooseInitConfig. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxInitConfigPath.h"
#include <cstdio>
#include <cwchar>

static int gFailures = 0;
static void ExpectPath(const char* name, const wchar_t* actual, const wchar_t* expected)
{
	if(std::wcscmp(actual, expected) != 0)
	{
		std::printf("FAIL %s: got %ls, expected %ls\n", name, actual, expected);
		++gFailures;
	}
}

static bool OnlyStock(const wchar_t* p) { return std::wcscmp(p, L"config/main_init.cfg") == 0; }
static bool Both(const wchar_t*) { return true; }
static bool Neither(const wchar_t*) { return false; }

int main()
{
	ExpectPath("prefers the Enhanced init when present", LuxChooseInitConfig(Both), L"amfp_enhanced/main_init.cfg");
	ExpectPath("falls back to stock init", LuxChooseInitConfig(OnlyStock), L"config/main_init.cfg");
	// Nothing found: return the stock path so the stock error message names the expected file.
	ExpectPath("missing both reports stock path", LuxChooseInitConfig(Neither), L"config/main_init.cfg");

	if(gFailures == 0) std::printf("test_init_config_path: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
