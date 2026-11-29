/*
 * AMFP-2026: scaling for camera effects that map scripts trigger (image trail, radial blur,
 * screen shake, FOV/aspect multiplier, roll), to reduce motion sickness. Pure functions,
 * unit tested in tests/cpp/test_scripted_motion.cpp.
 */
#ifndef LUX_SCRIPTED_MOTION_H
#define LUX_SCRIPTED_MOTION_H

#include <cstring>

enum eLuxScriptedMotion
{
	eLuxScriptedMotion_Full,
	eLuxScriptedMotion_Reduced,
	eLuxScriptedMotion_Off,

	eLuxScriptedMotion_LastEnum
};

/** 1 = stock strength, 0 = no effect. Unknown levels fall back to stock. */
inline float LuxScriptedMotionScale(int alLevel)
{
	switch(alLevel)
	{
	case eLuxScriptedMotion_Reduced: return 0.35f;
	case eLuxScriptedMotion_Off: return 0.0f;
	default: return 1.0f;
	}
}

/** Effects whose neutral value is 0 (trail amount, blur size, shake amount, roll angle). */
inline float LuxScaleEffectAmount(float afAmount, float afScale)
{
	return afAmount * afScale;
}

/** Effects whose neutral value is 1 (FOV and aspect multipliers). */
inline float LuxScaleEffectMul(float afMul, float afScale)
{
	return 1.0f + (afMul - 1.0f) * afScale;
}

static const char* const gvLuxScriptedMotionNames[eLuxScriptedMotion_LastEnum] = { "Full", "Reduced", "Off" };

inline const char* LuxScriptedMotionToString(int alLevel)
{
	if(alLevel < 0 || alLevel >= eLuxScriptedMotion_LastEnum) return gvLuxScriptedMotionNames[0];
	return gvLuxScriptedMotionNames[alLevel];
}

inline int LuxScriptedMotionFromString(const char* asX)
{
	for(int i = 0; i < eLuxScriptedMotion_LastEnum; ++i)
		if(asX && std::strcmp(asX, gvLuxScriptedMotionNames[i]) == 0) return i;
	return eLuxScriptedMotion_Full;
}

#endif
