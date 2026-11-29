/*
 * AMFP-2026: gamepad look response (Input tab: dead zone, look acceleration, separate X / Y
 * speed). Pure math, unit tested in tests/cpp/test_pad_look.cpp.
 */
#ifndef LUX_PAD_LOOK_H
#define LUX_PAD_LOOK_H

#include <cmath>

static const float kLuxLookCurveStock = 1.5f; // the original: v * sqrt(|v|)
static const float kLuxLookCurveAccel = 2.2f; // finer aim near the centre
static const float kLuxLookBoostDelay = 0.25f; // full tilt held this long before turning faster
static const float kLuxLookBoostRamp = 0.4f;
static const float kLuxLookBoostMax = 1.8f;
static const float kLuxLookBoostTilt = 0.92f;

/** One stick axis after the dead zone (rescaled so it starts from 0) and the response curve. */
inline float LuxPadLookAxis(float afValue, float afDeadZone, bool abAccel)
{
	float fAbs = std::fabs(afValue);
	if(fAbs <= afDeadZone || afDeadZone >= 1.0f) return 0;
	float fT = (fAbs - afDeadZone) / (1.0f - afDeadZone);
	if(fT > 1.0f) fT = 1.0f;
	float fOut = std::pow(fT, abAccel ? kLuxLookCurveAccel : kLuxLookCurveStock);
	return afValue < 0 ? -fOut : fOut;
}

/** Turning speed boost while the stick is held at full tilt (acceleration only). */
class cLuxPadLookBoost
{
public:
	cLuxPadLookBoost() : mfHeld(0) {}
	void Update(float afTimeStep, float afTilt)
	{
		if(std::fabs(afTilt) >= kLuxLookBoostTilt) mfHeld += afTimeStep > 0 ? afTimeStep : 0;
		else mfHeld = 0;
	}
	float Multiplier() const
	{
		float fT = (mfHeld - kLuxLookBoostDelay) / kLuxLookBoostRamp;
		if(fT <= 0) return 1.0f;
		if(fT > 1) fT = 1;
		return 1.0f + (kLuxLookBoostMax - 1.0f) * fT;
	}
private:
	float mfHeld;
};

#endif
