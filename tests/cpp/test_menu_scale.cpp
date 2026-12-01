// Unit tests for the menu scale on high-resolution screens (LuxMenuScale.h). pixi run test-cpp
#include "../../Game/src/game/LuxMenuScale.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-3f; }

int main()
{
	Expect("768p and below: stock", LuxMenuScale(768, true) == 1 && LuxMenuScale(600, true) == 1);
	Expect("off: stock everywhere", LuxMenuScale(2160, false) == 1);
	Expect("1080p", Near(LuxMenuScale(1080, true), 1.40625f));
	Expect("Retina 1964", Near(LuxMenuScale(1964, true), 2.5573f));
	Expect("NaN safe", LuxMenuScale(std::nanf(""), true) == 1);

	float w, h;
	LuxMenuVirtualSize(3024, 1964, true, w, h);
	Expect("Retina canvas keeps aspect, 768 high", Near(h, 768) && Near(w / h, 3024.0f / 1964.0f));
	LuxMenuVirtualSize(1920, 1080, true, w, h);
	Expect("1080p canvas", Near(h, 768) && Near(w, 1365.333f));
	LuxMenuVirtualSize(1920, 1080, false, w, h);
	Expect("stock canvas is the screen", w == 1920 && h == 1080);
	// A 640 px wide window covers the same share of the screen at any resolution.
	float wRetina, hR, w1080, h1;
	LuxMenuVirtualSize(3024, 1964, true, wRetina, hR);
	LuxMenuVirtualSize(1366, 768, true, w1080, h1);
	Expect("same height share", Near(640 / hR, 640 / h1));

	if(gFailures == 0) std::printf("test_menu_scale: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
