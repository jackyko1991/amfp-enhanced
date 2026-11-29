// Unit tests for the version line on the title menu. pixi run test-cpp
#include "../../Game/src/game/LuxVersionText.h"
#include <cstdio>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	Expect("version and commit", LuxVersionText("0.1.0", "773e566") == "AMFP Enhanced 0.1.0 (773e566)");
	Expect("no commit (source archive)", LuxVersionText("0.1.0", "") == "AMFP Enhanced 0.1.0");
	Expect("local changes marked", LuxVersionText("0.1.0", "773e566-dirty") == "AMFP Enhanced 0.1.0 (773e566, modified)");

	if(gFailures == 0) std::printf("test_version_text: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
