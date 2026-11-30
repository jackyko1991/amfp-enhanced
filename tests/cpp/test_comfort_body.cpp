// Unit tests for the comfort pass body helpers (LuxComfortBody.h). pixi run test-cpp
#include "../../Game/src/game/LuxComfortBody.h"
#include "../../Game/src/game/LuxComfort.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}
static bool Near(float a, float b, float e = 1e-5f) { return std::fabs(a - b) < e; }

int main()
{
	const float kMin = -0.2269f, kMax = 1.5708f; // about -13..90 degrees

	// Original: the vanilla angle, bit for bit, even outside the limits (vanilla clamps it itself).
	Expect("sway: original identity", LuxComfortSwayAngle(0.7f, 0.3f, 1.0f, kMin, kMax) == 0.7f
		&& LuxComfortSwayAngle(-5.0f, 0.3f, 1.0f, kMin, kMax) == -5.0f);
	Expect("sway: profile values", LuxComfortSwayAngle(0.123f, 0.5f, LuxComfortProfile(eLuxComfort_Original).mfLanternSway, kMin, kMax) == 0.123f);

	// Damped: the swing around the rest angle scales, the rest angle is kept.
	Expect("sway: half swing", Near(LuxComfortSwayAngle(0.9f, 0.5f, 0.5f, kMin, kMax), 0.7f)
		&& Near(LuxComfortSwayAngle(0.1f, 0.5f, 0.5f, kMin, kMax), 0.3f));
	Expect("sway: none hangs at rest", LuxComfortSwayAngle(1.2f, 0.4f, 0.0f, kMin, kMax) == 0.4f);
	Expect("sway: at rest stays at rest", Near(LuxComfortSwayAngle(0.4f, 0.4f, 0.3f, kMin, kMax), 0.4f));
	Expect("sway: bad values", LuxComfortSwayAngle(1.2f, 0.4f, -1.0f, kMin, kMax) == 0.4f
		&& LuxComfortSwayAngle(1.2f, 0.4f, std::sqrt(-1.0f), kMin, kMax) == 0.4f);
	Expect("sway: shown angle within the limits", LuxComfortSwayAngle(0.0f, 3.0f, 0.3f, kMin, kMax) == kMax
		&& LuxComfortSwayAngle(0.0f, -1.0f, 0.3f, kMin, kMax) == kMin);

	// Damping is linear in the swing, so the shown speed scales too: a step of the physics angle
	// moves the shown angle by mul x that step (rest fixed).
	float fMul = LuxComfortProfile(eLuxComfort_Comfort).mfLanternSway;
	float a0 = LuxComfortSwayAngle(0.50f, 0.3f, fMul, kMin, kMax);
	float a1 = LuxComfortSwayAngle(0.60f, 0.3f, fMul, kMin, kMax);
	Expect("sway: speed scaled", Near(a1 - a0, 0.1f * fMul));
	Expect("sway: comfort < reduced swing", std::fabs(LuxComfortSwayAngle(1.0f, 0.3f, fMul, kMin, kMax) - 0.3f)
		< std::fabs(LuxComfortSwayAngle(1.0f, 0.3f, LuxComfortProfile(eLuxComfort_Reduced).mfLanternSway, kMin, kMax) - 0.3f));

	// Arm lag samples for the profiles (13 in the stock config); never 0 (an empty average).
	Expect("arms: original 13", LuxComfortArmSamples(13, LuxComfortProfile(eLuxComfort_Original).mfArmLag) == 13);
	Expect("arms: fewer under comfort", LuxComfortArmSamples(13, LuxComfortProfile(eLuxComfort_Comfort).mfArmLag) < 13
		&& LuxComfortArmSamples(13, LuxComfortProfile(eLuxComfort_Reduced).mfArmLag) < 13);
	Expect("arms: at least one", LuxComfortArmSamples(0, 0.5f) == 1 && LuxComfortArmSamples(13, 0.0f) == 1);

	if(gFailures == 0) std::printf("test_comfort_body: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
