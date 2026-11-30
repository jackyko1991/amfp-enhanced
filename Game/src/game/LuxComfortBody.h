/*
 * AMFP-2026: comfort pass, body / view model helpers (PLAN.md "Comfort pass", rows 8b, 8c).
 * Pure, unit tested in tests/cpp/test_comfort_body.cpp. Shared values live in LuxComfort.h.
 */
#ifndef LUX_COMFORT_BODY_H
#define LUX_COMFORT_BODY_H

/** Lantern pendulum as shown. The physics keep running at vanilla values (so nothing new can
 *  oscillate or jitter); only the swing away from its rest angle (straight down, from the camera
 *  pitch and roll) is scaled on output, which damps the shown amplitude and swing speed alike.
 *  afMul 1 (or more) returns the vanilla angle untouched; 0 hangs the lantern at rest. */
inline float LuxComfortSwayAngle(float afAngle, float afRest, float afMul, float afMin, float afMax)
{
	if(afMul >= 1.0f) return afAngle;
	if(!(afMul > 0.0f)) afMul = 0.0f; // also NaN
	float fShown = afRest + (afAngle - afRest) * afMul;
	if(fShown < afMin) fShown = afMin;
	if(fShown > afMax) fShown = afMax;
	return fShown;
}

#endif
