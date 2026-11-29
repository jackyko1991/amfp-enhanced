// Unit tests for LuxCalcGuiAspect. Build and run: tools\run_cpp_tests.cmd
#include "../../Game/src/game/LuxGuiAspect.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;

static void ExpectNear(const char* name, float actual, float expected)
{
	if(std::fabs(actual - expected) > 0.01f)
	{
		std::printf("FAIL %s: got %.4f, expected %.4f\n", name, actual, expected);
		++gFailures;
	}
}

int main()
{
	// Stock behaviour must stay reproducible for A/B (FixGuiAspect=false).
	{
		cLuxGuiAspectResult r = LuxCalcGuiAspect(800, 600, 1920, 1080, false);
		ExpectNear("legacy 16:9 width", r.mfSizeX, 800 + 800 * (16.0f/9 - 4.0f/3)); // 1155.56
		ExpectNear("legacy 16:9 offset", r.mfOffsetX, 800 * (16.0f/9 - 4.0f/3) * 0.5f);
	}
	// Fixed: the screen spans 600 * 16/9 virtual units, so a virtual unit is square.
	{
		cLuxGuiAspectResult r = LuxCalcGuiAspect(800, 600, 1920, 1080, true);
		ExpectNear("fixed 16:9 width", r.mfSizeX, 1066.667f);
		ExpectNear("fixed 16:9 height", r.mfSizeY, 600);
		ExpectNear("fixed 16:9 offset", r.mfOffsetX, 133.333f);
		ExpectNear("fixed 16:9 pixel aspect", (1920 / r.mfSizeX) / (1080 / r.mfSizeY), 1.0f);
	}
	{
		cLuxGuiAspectResult r = LuxCalcGuiAspect(800, 600, 1920, 1200, true);
		ExpectNear("fixed 16:10 width", r.mfSizeX, 960);
		ExpectNear("fixed 16:10 offset", r.mfOffsetX, 80);
	}
	{
		cLuxGuiAspectResult r = LuxCalcGuiAspect(800, 600, 3440, 1440, true);
		ExpectNear("fixed 21:9 pixel aspect", (3440 / r.mfSizeX) / (1440 / r.mfSizeY), 1.0f);
	}
	// 4:3 is identical in both modes.
	for(int fix = 0; fix < 2; ++fix)
	{
		cLuxGuiAspectResult r = LuxCalcGuiAspect(800, 600, 1024, 768, fix != 0);
		ExpectNear("4:3 width", r.mfSizeX, 800);
		ExpectNear("4:3 offset", r.mfOffsetX, 0);
	}
	// Narrower than 4:3 (5:4) is left untouched in both modes, as in stock.
	for(int fix = 0; fix < 2; ++fix)
	{
		cLuxGuiAspectResult r = LuxCalcGuiAspect(800, 600, 1280, 1024, fix != 0);
		ExpectNear("5:4 width", r.mfSizeX, 800);
		ExpectNear("5:4 height", r.mfSizeY, 600);
	}

	if(gFailures == 0) std::printf("test_gui_aspect: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
