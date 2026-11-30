// Unit tests for the comfort pass screen-effect helpers (LuxComfortFx.h). pixi run test-cpp
#include "../../Game/src/game/LuxComfortFx.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}
static bool Near(float a, float b, float e = 1e-4f) { return std::fabs(a - b) < e; }

int main()
{
	cLuxComfortValues o = LuxComfortProfile(eLuxComfort_Original);
	cLuxComfortValues r = LuxComfortProfile(eLuxComfort_Reduced);
	cLuxComfortValues c = LuxComfortProfile(eLuxComfort_Comfort);

	// Original: raw per-frame jitter, exactly the new sample, at any frame time.
	Expect("original shake blend is 1", LuxComfortShakeBlend(o.mfShake, 1.0f / 60) == 1.0f
		&& LuxComfortShakeBlend(o.mfShake, 0.0f) == 1.0f && LuxComfortShakeBlend(o.mfShake, 1.0f) == 1.0f);
	Expect("blend 1 returns the target exactly", LuxComfortLowPass(0.123f, -0.0371f, 1.0f) == -0.0371f
		&& LuxComfortLowPass(0.5f, 0.1f, LuxComfortShakeBlend(1.0f, 0.016f)) == 0.1f);

	// Reduced shake smooths, Comfort smooths more; all in (0, 1).
	float bR = LuxComfortShakeBlend(r.mfShake, 1.0f / 60), bC = LuxComfortShakeBlend(c.mfShake, 1.0f / 60);
	Expect("smoothing ordered", bC > 0 && bC < bR && bR < 1);
	Expect("comfort jitter blend about 0.2-0.3 at 60 fps", bC > 0.15f && bC < 0.35f);
	Expect("no frame time, no change", LuxComfortShakeBlend(c.mfShake, 0.0f) == 0.0f && LuxComfortLowPass(0.2f, 1.0f, 0.0f) == 0.2f);
	Expect("shake 0 still bounded", LuxComfortShakeBlend(0.0f, 1.0f / 60) > 0 && LuxComfortShakeBlend(0.0f, 1.0f / 60) < 1);

	// Frame rate independent: one 30 fps step equals two 60 fps steps.
	float b60 = LuxComfortShakeBlend(c.mfShake, 1.0f / 60), b30 = LuxComfortShakeBlend(c.mfShake, 1.0f / 30);
	float x60 = LuxComfortLowPass(LuxComfortLowPass(0.0f, 1.0f, b60), 1.0f, b60);
	Expect("frame rate independent", Near(x60, LuxComfortLowPass(0.0f, 1.0f, b30)));

	// The low-pass never overshoots the range of its inputs (shake stays within its amplitude).
	float x = 0; bool bInRange = true;
	for(int i = 0; i < 200; ++i) { x = LuxComfortLowPass(x, (i & 1) ? 0.03f : -0.03f, bC); bInRange = bInRange && std::fabs(x) <= 0.03f; }
	Expect("low-pass within amplitude", bInRange && std::fabs(x) < 0.03f);

	// Full scales: a typical removal gives a partial cue, the strongest a full one.
	Expect("cue scales", Near(LuxComfortRemoved(0.15f, 0.15f * c.mfBlur, kLuxComfortBlurFullScale), 0.48f)
		&& LuxComfortRemoved(1.6f, 1.6f * c.mfBlur, kLuxComfortTrailFullScale) == 1.0f
		&& LuxComfortRemoved(0.05f, 0.05f * o.mfShake, kLuxComfortShakeFullScale) == 0.0f);

	if(gFailures == 0) std::printf("test_comfort_fx: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
