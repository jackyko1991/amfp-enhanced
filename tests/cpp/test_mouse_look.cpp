// Unit tests for LuxMouseLookDelta. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxMouseLook.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;
static void ExpectNear(const char* name, float actual, float expected)
{
	if(std::fabs(actual - expected) > 1e-6f)
	{
		std::printf("FAIL %s: got %.8f, expected %.8f\n", name, actual, expected);
		++gFailures;
	}
}

int main()
{
	float x, y;
	// Stock: rounds after scaling and divides by 1.7 * screen height.
	LuxMouseLookDelta(3, -1, 0.4f, 2160, false, x, y);
	ExpectNear("stock x", x, 1.0f / (1.7f * 2160));  // 1.2 rounds to 1
	ExpectNear("stock y", y, 0.0f);                  // -0.4 rounds to 0: movement lost

	// Fixed: the same movement turns the same amount at every resolution.
	float x1080, y1080, x2160, y2160;
	LuxMouseLookDelta(5, 2, 1.0f, 1080, true, x1080, y1080);
	LuxMouseLookDelta(5, 2, 1.0f, 2160, true, x2160, y2160);
	ExpectNear("fixed x independent of resolution", x2160, x1080);
	ExpectNear("fixed y independent of resolution", y2160, y1080);

	// Fixed at 1080p with whole-pixel moves equals stock at 1080p (no change in feel).
	float sx, sy;
	LuxMouseLookDelta(5, 2, 1.0f, 1080, false, sx, sy);
	ExpectNear("fixed matches stock at 1080p", x1080, sx);

	// Fixed keeps sub-pixel movement at low sensitivity.
	LuxMouseLookDelta(3, -1, 0.4f, 1080, true, x, y);
	ExpectNear("fixed keeps small x", x, 1.2f / (1.7f * 1080));
	ExpectNear("fixed keeps small y", y, -0.4f / (1.7f * 1080));

	if(gFailures == 0) std::printf("test_mouse_look: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
