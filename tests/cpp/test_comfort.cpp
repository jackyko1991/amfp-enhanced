// Unit tests for the comfort pass (LuxComfort.h). pixi run test-cpp
#include "../../Game/src/game/LuxComfort.h"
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

	// Original is exactly vanilla: every multiplier 1, FOV 70, no extras.
	Expect("original identity", o.mfHeadBob == 1 && o.mfRoll == 1 && o.mfShake == 1 && o.mfBlur == 1 && o.mfZoom == 1
		&& o.mfHeadSpin == 1 && o.mfTurnSpeed == 1 && o.mfLanternSway == 1 && o.mfArmLag == 1 && o.mfFov == kLuxVanillaFov
		&& !o.mbCentreDot && !o.mbEdgeCue && !o.mbSteadyView);
	Expect("original helpers are identity", LuxComfortAmount(0.3f, o.mfShake) == 0.3f && LuxComfortMul(0.7f, o.mfZoom) == 0.7f
		&& LuxComfortBlurStart(0.1f, o.mfBlur) == 0.1f && LuxComfortSpinSpeed(8.0f, o.mfHeadSpin) == 8.0f
		&& LuxComfortTurnCapDeg(o.mfTurnSpeed) == 0 && LuxComfortLimitStep(1.0f, 0.016f, LuxComfortTurnCapDeg(o.mfTurnSpeed)) == 1.0f
		&& LuxComfortArmSamples(13, o.mfArmLag) == 13);

	// Comfort <= Reduced <= Original, for every multiplier.
	float vo[] = { o.mfHeadBob, o.mfRoll, o.mfShake, o.mfBlur, o.mfZoom, o.mfHeadSpin, o.mfTurnSpeed, o.mfLanternSway, o.mfArmLag };
	float vr[] = { r.mfHeadBob, r.mfRoll, r.mfShake, r.mfBlur, r.mfZoom, r.mfHeadSpin, r.mfTurnSpeed, r.mfLanternSway, r.mfArmLag };
	float vc[] = { c.mfHeadBob, c.mfRoll, c.mfShake, c.mfBlur, c.mfZoom, c.mfHeadSpin, c.mfTurnSpeed, c.mfLanternSway, c.mfArmLag };
	bool bOrdered = true;
	for(int i = 0; i < 9; ++i) bOrdered = bOrdered && vc[i] <= vr[i] && vr[i] <= vo[i];
	Expect("comfort <= reduced <= original", bOrdered);
	Expect("comfort: level horizon, no bob", c.mfRoll == 0 && c.mfHeadBob == 0);
	Expect("comfort: dot, edge cue, steady view, FOV 75", c.mbCentreDot && c.mbEdgeCue && c.mbSteadyView && c.mfFov == 75.0f);
	Expect("reduced: bob 0.25 (about 3.5 cm walking), effects 0.35", r.mfHeadBob == 0.25f && r.mfShake == 0.35f && r.mfRoll == 0.35f);

	// Detecting the profile; any change makes it Custom.
	Expect("detect profiles", LuxComfortDetect(o) == eLuxComfort_Original && LuxComfortDetect(r) == eLuxComfort_Reduced
		&& LuxComfortDetect(c) == eLuxComfort_Comfort);
	cLuxComfortValues x = c; x.mfShake = 0.5f;
	Expect("change -> custom", LuxComfortDetect(x) == eLuxComfort_Custom);
	x = c; x.mbCentreDot = false;
	Expect("checkbox change -> custom", LuxComfortDetect(x) == eLuxComfort_Custom);
	x = c; x.mfShake += 0.001f;
	Expect("slider rounding still matches", LuxComfortDetect(x) == eLuxComfort_Comfort);

	// Old settings carry over.
	Expect("old: full + bob -> original", LuxComfortFromOld(0, false) == eLuxComfort_Original);
	Expect("old: off -> comfort", LuxComfortFromOld(2, true) == eLuxComfort_Comfort);
	Expect("old default (reduced) -> comfort, the new default", LuxComfortFromOld(1, true) == eLuxComfort_Comfort && LuxComfortFromOld(0, true) == eLuxComfort_Comfort);

	// Sanitising config values.
	x = c; x.mfShake = 3.0f; x.mfRoll = -1.0f; x.mfFov = 200.0f; x.mfBlur = std::sqrt(-1.0f);
	x = LuxComfortSanitize(x);
	Expect("sanitize", x.mfShake == 1.0f && x.mfRoll == 0.0f && x.mfFov == kLuxFovMax && x.mfBlur == 1.0f);
	x.mfFov = 10.0f; Expect("sanitize fov low", LuxComfortSanitize(x).mfFov == kLuxFovMin);

	// Helpers.
	Expect("zoom pulse scaled toward 1", Near(LuxComfortMul(0.5f, 0.2f), 0.9f));
	Expect("blur start keeps centre 70% sharp under comfort", Near(LuxComfortBlurStart(0.0f, c.mfBlur), 0.7f)
		&& LuxComfortBlurStart(0.9f, c.mfBlur) == 0.9f);
	float fSpin = LuxComfortSpinSpeed(1.0f, c.mfHeadSpin);
	Expect("spin angle (speed^2) scales with the setting", Near(fSpin * fSpin, c.mfHeadSpin));
	Expect("spin angle about 7 deg under comfort", Near(kLuxVanillaHeadSpinDeg * c.mfHeadSpin, 6.9f, 0.2f));
	float fCap = LuxComfortTurnCapDeg(c.mfTurnSpeed);
	Expect("comfort turn cap 45-60 deg/s", fCap >= 45 && fCap <= 60);
	float fStep = LuxComfortLimitStep(1.0f, 0.5f, fCap);
	Expect("step capped, big frames too", Near(fStep, fCap * 3.14159265f / 180.0f * 0.5f) && LuxComfortLimitStep(-1.0f, 0.5f, fCap) == -fStep);
	Expect("small steps untouched", LuxComfortLimitStep(0.001f, 0.016f, fCap) == 0.001f);
	Expect("arm samples", LuxComfortArmSamples(13, 0.0f) == 1 && LuxComfortArmSamples(13, 0.2f) == 3);
	Expect("removed amount", Near(LuxComfortRemoved(0.4f, 0.1f, 0.6f), 0.5f) && LuxComfortRemoved(1, 1, 1) == 0
		&& LuxComfortRemoved(5, 0, 1) == 1 && LuxComfortRemoved(1, 0, 0) == 0);
	float fCue = 0;
	fCue = LuxComfortEaseCue(fCue, 1.0f, 0.15f);
	Expect("cue eases in", Near(fCue, 0.5f));
	fCue = LuxComfortEaseCue(fCue, 1.0f, 1.0f);
	Expect("cue reaches goal", fCue == 1.0f);
	fCue = LuxComfortEaseCue(fCue, 0.0f, 10.0f);
	Expect("cue eases out", fCue == 0.0f);

	if(gFailures == 0) std::printf("test_comfort: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
