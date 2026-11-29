// Unit tests for finding the game folder from the 64-bit exe's location. pixi run test-cpp
#include "../../Game/src/game/LuxGameRoot.h"
#include <cstdio>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	using std::string;
	using std::wstring;

	Expect("bin layout", LuxGameRootFromExe(string("D:/Steam/Machine for Pigs/amfp_enhanced/bin/AmnesiaAMFP.exe"))
		   == "D:/Steam/Machine for Pigs");
	Expect("backslashes, any case", LuxGameRootFromExe(wstring(L"D:\\Games\\AMFP\\AMFP_Enhanced\\Bin\\AmnesiaAMFP.exe"))
		   == L"D:\\Games\\AMFP");
	Expect("exe at the game root: no change", LuxGameRootFromExe(string("D:/Games/AMFP/aamfp_enhanced.exe")).empty());
	Expect("other bin folder: no change", LuxGameRootFromExe(string("D:/tools/bin/AmnesiaAMFP.exe")).empty());
	Expect("bare file name: no change", LuxGameRootFromExe(string("AmnesiaAMFP.exe")).empty());
	Expect("parent dir", LuxParentDir(string("a/b\\c.exe")) == "a/b");

	if(gFailures == 0) std::printf("test_game_root: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
