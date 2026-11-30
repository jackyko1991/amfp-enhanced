/*
 * AMFP-2026: comfort pass helpers for the screen effects (shake, image trail, radial blur) in
 * LuxEffectHandler.cpp. Pure, unit tested in tests/cpp/test_comfort_fx.cpp. Shared profile values
 * and the general helpers live in LuxComfort.h.
 */
#ifndef LUX_COMFORT_FX_H
#define LUX_COMFORT_FX_H

#include "LuxComfort.h"
#include <cmath>

// Full scale per effect for LuxComfortRemoved (the removed amount that gives the full edge cue).
// Shake: amount is the head offset in metres per axis; 0.1 m is a violent shake (scripts mostly use
//   a few cm), so a typical shake removed under Comfort gives a light cue.
// Image trail: amount 1 is a heavy smear at 60 fps (new frame weight exp(-0.9) = 0.4); the infection
//   code goes up to 1.6 (clamped to the full cue).
// Radial blur: the code-started blurs use 0.12-0.15 (enemy in view, emotion flash), so 0.25 makes the
//   strongest of those, removed under Comfort, give about half the cue.
static const float kLuxComfortShakeFullScale = 0.1f;
static const float kLuxComfortTrailFullScale = 1.0f;
static const float kLuxComfortBlurFullScale = 0.25f;

/** Time constant (s) of the shake jitter low-pass at shake 0; it shrinks to 0 (no smoothing) at 1. */
static const float kLuxComfortShakeSmoothTime = 0.08f;

/** Share of the new random shake sample taken this frame: 1 = raw per-frame jitter (vanilla, at
 *  shake >= 1); lower shake smooths the jitter into a slower wobble, frame rate independent. */
inline float LuxComfortShakeBlend(float afShake, float afTimeStep)
{
	if(afShake >= 1.0f) return 1.0f;
	float fTau = kLuxComfortShakeSmoothTime * (1.0f - LuxComfortClamp01(afShake));
	if(fTau <= 0 || afTimeStep <= 0) return afTimeStep <= 0 ? 0.0f : 1.0f;
	return 1.0f - std::exp(-afTimeStep / fTau);
}

/** One low-pass step; a blend of 1 returns the target exactly (vanilla jitter). */
inline float LuxComfortLowPass(float afPrev, float afTarget, float afBlend)
{
	if(afBlend >= 1.0f) return afTarget;
	return afPrev + (afTarget - afPrev) * afBlend;
}

#endif
