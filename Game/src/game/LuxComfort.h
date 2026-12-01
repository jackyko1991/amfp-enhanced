/*
 * AMFP-2026: the comfort pass (PLAN.md "Comfort pass"). Separates what makes the body sick
 * (roll, smearing, shake, zoom pulses, fast forced turns, view lag) from what tells the story
 * (sound, the fever): the effects keep their vanilla values and these multipliers are applied
 * where each one reaches the camera or the screen ("scale on output"), so effects the game code
 * starts itself are covered too, saves keep vanilla values, and changing the option applies at once.
 *
 * Profiles: Original (exactly vanilla, built in), Reduced, Comfort (default under Modern); any
 * change on the Comfort tab makes it Custom. Pure, unit tested in tests/cpp/test_comfort.cpp.
 */
#ifndef LUX_COMFORT_H
#define LUX_COMFORT_H

#include <cmath>

enum eLuxComfortProfile
{
	eLuxComfort_Original,
	eLuxComfort_Reduced,
	eLuxComfort_Comfort,
	eLuxComfort_Custom,
	eLuxComfort_LastEnum,
};

/** Multipliers: 1 = vanilla, 0 = none. */
struct cLuxComfortValues
{
	float mfHeadBob;     // walk / run / crouch bob, landing bounce, hurt panting
	float mfRoll;        // camera tilt: scripted roll, lean tilt, death roll
	float mfShake;       // screen shake amount
	float mfBlur;        // radial blur and image trail (smearing); low values keep the centre sharp
	float mfZoom;        // FOV / aspect pulses
	float mfHeadSpin;    // the view jerk when hit (as an angle)
	float mfTurnSpeed;   // forced camera turns: 1 = vanilla speed, lower caps the turn rate
	float mfLanternSway; // lantern pendulum
	float mfArmLag;      // arms trailing behind turns
	float mfFov;         // vertical field of view, degrees
	bool mbCentreDot;    // a small dot even when scripts hide the crosshair
	bool mbEdgeCue;      // soft edge darkening where a distortion is removed
	bool mbSteadyView;   // no look lag at high infection
};

static const float kLuxVanillaFov = 70.0f;
static const float kLuxFovMin = 60.0f;
static const float kLuxFovMax = 90.0f;
static const float kLuxVanillaHeadSpinDeg = 46.0f;   // about, at stock settings (audit)

inline cLuxComfortValues LuxComfortProfile(int alProfile)
{
	cLuxComfortValues v;
	switch(alProfile)
	{
	case eLuxComfort_Reduced:
		v.mfHeadBob = 0.25f; v.mfRoll = 0.35f; v.mfShake = 0.35f; v.mfBlur = 0.35f; v.mfZoom = 0.35f;
		v.mfHeadSpin = 0.35f; v.mfTurnSpeed = 0.5f; v.mfLanternSway = 0.6f; v.mfArmLag = 0.5f;
		v.mfFov = kLuxVanillaFov; v.mbCentreDot = true; v.mbEdgeCue = true; v.mbSteadyView = true;
		break;
	case eLuxComfort_Comfort:
		v.mfHeadBob = 0.0f; v.mfRoll = 0.0f; v.mfShake = 0.15f; v.mfBlur = 0.2f; v.mfZoom = 0.2f;
		v.mfHeadSpin = 0.15f; v.mfTurnSpeed = 0.15f; v.mfLanternSway = 0.3f; v.mfArmLag = 0.2f;
		v.mfFov = 75.0f; v.mbCentreDot = true; v.mbEdgeCue = true; v.mbSteadyView = true;
		break;
	default: // Original: exactly vanilla
		v.mfHeadBob = 1; v.mfRoll = 1; v.mfShake = 1; v.mfBlur = 1; v.mfZoom = 1;
		v.mfHeadSpin = 1; v.mfTurnSpeed = 1; v.mfLanternSway = 1; v.mfArmLag = 1;
		v.mfFov = kLuxVanillaFov; v.mbCentreDot = false; v.mbEdgeCue = false; v.mbSteadyView = false;
		break;
	}
	return v;
}

inline float LuxComfortClamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

/** Values read from a config: multipliers 0..1, FOV within the slider range. */
inline cLuxComfortValues LuxComfortSanitize(cLuxComfortValues v)
{
	float* vMul[] = { &v.mfHeadBob, &v.mfRoll, &v.mfShake, &v.mfBlur, &v.mfZoom, &v.mfHeadSpin,
					  &v.mfTurnSpeed, &v.mfLanternSway, &v.mfArmLag };
	for(int i = 0; i < 9; ++i) *vMul[i] = (*vMul[i] == *vMul[i]) ? LuxComfortClamp01(*vMul[i]) : 1.0f; // NaN -> vanilla
	if(!(v.mfFov >= kLuxFovMin)) v.mfFov = v.mfFov == v.mfFov && v.mfFov < kLuxFovMin ? kLuxFovMin : kLuxVanillaFov;
	if(v.mfFov > kLuxFovMax) v.mfFov = kLuxFovMax;
	return v;
}

inline bool LuxComfortSame(const cLuxComfortValues& a, const cLuxComfortValues& b)
{
	const float e = 0.005f;
	return std::fabs(a.mfHeadBob - b.mfHeadBob) < e && std::fabs(a.mfRoll - b.mfRoll) < e
		&& std::fabs(a.mfShake - b.mfShake) < e && std::fabs(a.mfBlur - b.mfBlur) < e
		&& std::fabs(a.mfZoom - b.mfZoom) < e && std::fabs(a.mfHeadSpin - b.mfHeadSpin) < e
		&& std::fabs(a.mfTurnSpeed - b.mfTurnSpeed) < e && std::fabs(a.mfLanternSway - b.mfLanternSway) < e
		&& std::fabs(a.mfArmLag - b.mfArmLag) < e && std::fabs(a.mfFov - b.mfFov) < 0.5f
		&& a.mbCentreDot == b.mbCentreDot && a.mbEdgeCue == b.mbEdgeCue && a.mbSteadyView == b.mbSteadyView;
}

/** Which profile the values are, or Custom. */
inline int LuxComfortDetect(const cLuxComfortValues& v)
{
	for(int i = 0; i < eLuxComfort_Custom; ++i)
		if(LuxComfortSame(v, LuxComfortProfile(i))) return i;
	return eLuxComfort_Custom;
}

/** Profiles saved before the comfort tab: "Scripted camera effects" and "Reduce head bob". The old
 *  default (Reduced) moves to the new default, Comfort; only a deliberate stock setup stays Original. */
inline int LuxComfortFromOld(int alScriptedMotion /*0 Full, 1 Reduced, 2 Off*/, bool abReduceHeadBob)
{
	if(alScriptedMotion == 0 && abReduceHeadBob == false) return eLuxComfort_Original;
	return eLuxComfort_Comfort;
}

//////////////////////////////////////////////////////////////////////////
// Helpers used where the effects reach the camera / screen

/** Effects whose neutral value is 0 (shake, blur size, trail amount, roll angle, bob). */
inline float LuxComfortAmount(float afVanilla, float afMul) { return afVanilla * afMul; }

/** Effects whose neutral value is 1 (FOV and aspect multipliers). */
inline float LuxComfortMul(float afVanilla, float afMul) { return 1.0f + (afVanilla - 1.0f) * afMul; }

/** Radial blur start distance (0 = from the centre, 1 = edges only): lower blur keeps more of the
 *  centre sharp (Comfort 0.2 -> at least 0.7). Vanilla blur leaves it untouched. */
inline float LuxComfortBlurStart(float afVanillaStart, float afBlur)
{
	if(afBlur >= 1.0f) return afVanillaStart;
	float fMin = 0.875f * (1.0f - LuxComfortClamp01(afBlur));
	return afVanillaStart > fMin ? afVanillaStart : fMin;
}

/** Head spin start speed: the spin slows at a fixed rate, so its angle grows with speed squared;
 *  the square root makes mfHeadSpin scale the angle (Comfort 0.15 -> about 7 degrees). */
inline float LuxComfortSpinSpeed(float afVanillaSpeed, float afHeadSpin)
{
	return afVanillaSpeed * std::sqrt(LuxComfortClamp01(afHeadSpin));
}

/** Forced turn cap in degrees per second, or 0 for no cap (vanilla). Comfort 0.15 -> 52.5. */
inline float LuxComfortTurnCapDeg(float afTurnSpeed)
{
	if(afTurnSpeed >= 1.0f) return 0;
	return 30.0f + 150.0f * LuxComfortClamp01(afTurnSpeed);
}

/** Limit one frame's angle step (radians) to the cap; 0 cap = untouched. */
inline float LuxComfortLimitStep(float afStepRad, float afTimeStep, float afCapDeg)
{
	if(afCapDeg <= 0 || afTimeStep <= 0) return afStepRad;
	float fMax = afCapDeg * 3.14159265f / 180.0f * afTimeStep;
	if(afStepRad > fMax) return fMax;
	if(afStepRad < -fMax) return -fMax;
	return afStepRad;
}

/** Arm lag: number of camera samples averaged (vanilla 13); at least 1 (no lag). */
inline int LuxComfortArmSamples(int alVanilla, float afArmLag)
{
	int l = (int)std::floor((float)alVanilla * LuxComfortClamp01(afArmLag) + 0.5f);
	return l < 1 ? 1 : l;
}

/** How much of a distortion was removed, 0..1, relative to a full-strength amount. Drives the
 *  edge darkening that stands in for it. */
inline float LuxComfortRemoved(float afVanilla, float afApplied, float afFullScale)
{
	if(afFullScale <= 0) return 0;
	return LuxComfortClamp01(std::fabs(afVanilla - afApplied) / afFullScale);
}

static const float kLuxEdgeCueMaxAlpha = 0.35f;
static const float kLuxEdgeCueFadeTime = 0.3f;

/** Ease the edge darkening toward its goal (0..1) over about kLuxEdgeCueFadeTime. */
inline float LuxComfortEaseCue(float afCurrent, float afGoal, float afTimeStep)
{
	float fStep = afTimeStep / kLuxEdgeCueFadeTime;
	if(afCurrent < afGoal) return afCurrent + fStep > afGoal ? afGoal : afCurrent + fStep;
	return afCurrent - fStep < afGoal ? afGoal : afCurrent - fStep;
}

#endif
