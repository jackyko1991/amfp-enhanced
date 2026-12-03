// Unit tests for the start-map argument. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxInitConfigPath.h"
#include <cstdio>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, const std::string& got, const char* expected)
{
	if(got != expected) { std::printf("FAIL %s: got '%s' expected '%s'\n", name, got.c_str(), expected); ++gFailures; }
}

static void ExpectB(const char* name, bool got, bool expected)
{
	if(got != expected) { std::printf("FAIL %s: got %d expected %d\n", name, got, expected); ++gFailures; }
}

int main()
{
	// Explicit start map (dev tools, modders).
	Expect("map arg", LuxStartMapFromCommandLine("-map 01_mansion_01.map"), "01_mansion_01.map");
	Expect("map arg trimmed", LuxStartMapFromCommandLine("  -map  test.map  "), "test.map");
	// Steam launch option "<enhanced exe> %command%" passes the launcher's path: not a map.
	Expect("steam launcher path", LuxStartMapFromCommandLine("\"D:\SteamLibrary\steamapps\common\Machine for Pigs\Launcher.exe\""), "");
	Expect("steam plain path", LuxStartMapFromCommandLine("D:\Games\aamfp.exe -something"), "");
	Expect("empty", LuxStartMapFromCommandLine(""), "");
	Expect("other flags", LuxStartMapFromCommandLine("-windowed"), "");

	// "-options": the macOS settings-launcher entry opens the menu at Options (Steam adds its args)
	ExpectB("options alone", LuxStartInOptionsFromCommandLine("-options"), true);
	ExpectB("options + steam args", LuxStartInOptionsFromCommandLine("-options /Users/x/Launcher.app"), true);
	ExpectB("options after map", LuxStartInOptionsFromCommandLine("-map a.map -options"), true);
	ExpectB("no options", LuxStartInOptionsFromCommandLine("-map a.map"), false);
	ExpectB("not a word", LuxStartInOptionsFromCommandLine("-optionsx /my-options-dir/a"), false);
	ExpectB("empty", LuxStartInOptionsFromCommandLine(""), false);

	if(gFailures == 0) std::printf("test_command_line: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
