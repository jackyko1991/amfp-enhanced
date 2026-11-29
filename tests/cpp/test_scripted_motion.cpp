// Unit tests for the scripted camera-effect scaling. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxScriptedMotion.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;
static void ExpectNear(const char* name, float got, float expected)
{
	if(std::fabs(got - expected) > 1e-5f)
	{
		std::printf("FAIL %s: got %.5f expected %.5f\n", name, got, expected);
		++gFailures;
	}
}

int main()
{
	// Levels: Full = stock, Reduced = 35 %, Off = none. Unknown values fall back to stock.
	ExpectNear("full", LuxScriptedMotionScale(eLuxScriptedMotion_Full), 1.0f);
	ExpectNear("reduced", LuxScriptedMotionScale(eLuxScriptedMotion_Reduced), 0.35f);
	ExpectNear("off", LuxScriptedMotionScale(eLuxScriptedMotion_Off), 0.0f);
	ExpectNear("unknown", LuxScriptedMotionScale(7), 1.0f);
	ExpectNear("negative", LuxScriptedMotionScale(-1), 1.0f);

	// Amount-style effects (image trail, radial blur, screen shake, roll angle) scale to 0.
	ExpectNear("amount full", LuxScaleEffectAmount(0.8f, 1.0f), 0.8f);
	ExpectNear("amount reduced", LuxScaleEffectAmount(0.8f, 0.35f), 0.28f);
	ExpectNear("amount off", LuxScaleEffectAmount(0.8f, 0.0f), 0.0f);
	ExpectNear("negative roll", LuxScaleEffectAmount(-20.0f, 0.5f), -10.0f);

	// Multiplier-style effects (FOV mul, aspect mul) scale towards 1, never to 0.
	ExpectNear("mul full", LuxScaleEffectMul(1.4f, 1.0f), 1.4f);
	ExpectNear("mul reduced", LuxScaleEffectMul(1.4f, 0.5f), 1.2f);
	ExpectNear("mul off", LuxScaleEffectMul(0.6f, 0.0f), 1.0f);
	ExpectNear("mul back to normal stays normal", LuxScaleEffectMul(1.0f, 0.35f), 1.0f);

	// Level <-> config string round trip; unknown strings mean Full.
	for(int i = 0; i < eLuxScriptedMotion_LastEnum; ++i)
	{
		if(LuxScriptedMotionFromString(LuxScriptedMotionToString(i)) != i)
		{
			std::printf("FAIL round trip %d\n", i);
			++gFailures;
		}
	}
	if(LuxScriptedMotionFromString("nonsense") != eLuxScriptedMotion_Full) { std::printf("FAIL unknown string\n"); ++gFailures; }

	if(gFailures == 0) std::printf("test_scripted_motion: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
