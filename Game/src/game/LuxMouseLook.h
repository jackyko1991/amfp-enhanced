/*
 * AMFP-2026: mouse-look delta, free of engine types so it can be unit tested
 * (tests/cpp/test_mouse_look.cpp).
 */
#ifndef LUX_MOUSE_LOOK_H
#define LUX_MOUSE_LOOK_H

#include <cmath>

// Stock behaviour divides by the screen height. The fix uses this fixed reference instead, so
// turning speed does not change with resolution (1080p feels the same as stock).
static const float kLuxMouseLookReferenceHeight = 1080.0f;

/**
 * Converts a relative mouse movement (pixels) into a look delta.
 * afMul is the product of all sensitivity factors.
 * abFix=false reproduces the stock exe exactly: it rounds the scaled movement to whole pixels
 * and divides by 1.7 * the screen height.
 */
inline void LuxMouseLookDelta(int alRelX, int alRelY, float afMul, float afScreenHeight, bool abFix,
							  float &afOutX, float &afOutY)
{
	float fX = alRelX * afMul;
	float fY = alRelY * afMul;
	if(!abFix)
	{
		fX = std::floor(fX + 0.5f);
		fY = std::floor(fY + 0.5f);
	}
	float fDiv = 1.7f * (abFix ? kLuxMouseLookReferenceHeight : afScreenHeight);
	afOutX = fX / fDiv;
	afOutY = fY / fDiv;
}

#endif
