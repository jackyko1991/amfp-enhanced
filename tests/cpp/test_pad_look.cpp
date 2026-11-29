// Unit tests for gamepad look: dead zone, response curve, turn boost. pixi run test-cpp
#include "../../Game/src/game/LuxPadLook.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

int main()
{
	// Inside the dead zone nothing moves; just outside starts from zero (no jump).
	Expect("dead zone", LuxPadLookAxis(0.1f, 0.15f, false) == 0 && LuxPadLookAxis(-0.15f, 0.15f, true) == 0);
	Expect("starts at zero", LuxPadLookAxis(0.1501f, 0.15f, false) < 0.001f);
	Expect("full tilt is 1", Near(LuxPadLookAxis(1.0f, 0.15f, false), 1.0f) && Near(LuxPadLookAxis(-1.0f, 0.3f, true), -1.0f));
	Expect("over 1 is clamped", Near(LuxPadLookAxis(1.2f, 0.15f, true), 1.0f));

	// Stock curve is x^1.5 (what the original did); acceleration uses x^2.2 so small moves are finer.
	float fHalf = 0.15f + 0.5f * 0.85f;
	Expect("stock curve", Near(LuxPadLookAxis(fHalf, 0.15f, false), std::pow(0.5f, 1.5f)));
	Expect("accel finer at small tilt", LuxPadLookAxis(fHalf, 0.15f, true) < LuxPadLookAxis(fHalf, 0.15f, false));
	Expect("sign kept", LuxPadLookAxis(-fHalf, 0.15f, true) < 0);

	// Turn boost: holding full tilt ramps the turn speed up; easing off resets at once.
	cLuxPadLookBoost b;
	Expect("no boost at start", b.Multiplier() == 1.0f);
	b.Update(0.2f, 1.0f);
	Expect("no boost before the delay", b.Multiplier() == 1.0f);
	b.Update(kLuxLookBoostRamp + 0.05f, 1.0f); // past delay + ramp
	Expect("ramps to max", Near(b.Multiplier(), kLuxLookBoostMax));
	b.Update(1.0f, 1.0f);
	Expect("stays at max", Near(b.Multiplier(), kLuxLookBoostMax));
	b.Update(0.016f, 0.6f);
	Expect("ease off resets", b.Multiplier() == 1.0f);

	if(gFailures == 0) std::printf("test_pad_look: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
