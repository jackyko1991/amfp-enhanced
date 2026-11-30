/*
 * AMFP-2026: comfort pass, camera side (PLAN.md "Comfort pass", rows 1d, 1e, 2, 4, 5, 6, 8d).
 * Pure helpers on top of LuxComfort.h, unit tested in tests/cpp/test_comfort_cam.cpp.
 * Every helper is the identity at Original values (multiplier 1, FOV 70), so the stock game is
 * untouched; callers still guard with "if(mul < 1)" so stock floats never pass through them.
 */
#ifndef LUX_COMFORT_CAM_H
#define LUX_COMFORT_CAM_H

#include "LuxComfort.h"
#include <cmath>

/** Base vertical FOV in radians. 70 (the slider's vanilla value) means "whatever game.cfg says"
 *  (stock: 70), so Original keeps the exact stock float; any other choice is used as given.
 *  The aspect stays width / height, so a wider screen widens the view (Hor+). */
inline float LuxComfortBaseFovRad(float afStockFovRad, float afComfortFovDeg)
{
	if(afComfortFovDeg == kLuxVanillaFov) return afStockFovRad;
	return afComfortFovDeg * 3.14159265f / 180.0f;
}

/** Factor (<= 1) that brings a 2D angular speed (rad/s, pitch and yaw) under the forced turn cap.
 *  The direction is kept, so a capped turn still heads straight at its target. 0 cap = 1. */
inline float LuxComfortTurnSpeedScale(float afSpeedX, float afSpeedY, float afCapDeg)
{
	if(afCapDeg <= 0) return 1.0f;
	float fLen = std::sqrt(afSpeedX * afSpeedX + afSpeedY * afSpeedY);
	if(fLen <= 0) return 1.0f;
	// The step over one second is the speed; LuxComfortLimitStep caps it to the cap.
	float fLimited = LuxComfortLimitStep(fLen, 1.0f, afCapDeg);
	return fLimited / fLen;
}

/** Scripted head moves (MovePlayerHeadPos) in m/s, proportional to the turn cap:
 *  Comfort (52.5 deg/s) -> 1 m/s, Reduced (105 deg/s) -> 2 m/s. 0 = no cap (vanilla). */
inline float LuxComfortHeadMoveCap(float afTurnSpeed)
{
	float fCapDeg = LuxComfortTurnCapDeg(afTurnSpeed);
	if(fCapDeg <= 0) return 0;
	return fCapDeg / 52.5f;
}

/** Wrapped yaw / pitch change between two frames, in deg/s (for the dev bridge trace). */
inline float LuxComfortAngularSpeedDeg(float afPrevPitch, float afPrevYaw, float afPitch, float afYaw, float afTimeStep)
{
	if(afTimeStep <= 0) return 0;
	const float kPi = 3.14159265f;
	float fDYaw = std::fmod(afYaw - afPrevYaw, 2 * kPi);
	if(fDYaw > kPi) fDYaw -= 2 * kPi;
	if(fDYaw < -kPi) fDYaw += 2 * kPi;
	float fDPitch = afPitch - afPrevPitch;
	return std::sqrt(fDYaw * fDYaw + fDPitch * fDPitch) / afTimeStep * 180.0f / kPi;
}

// Full-strength amounts that a removed share is measured against (drives the edge darkening).
static const float kLuxCueFullRollRad = 0.35f;   // about 20 degrees of tilt
static const float kLuxCueFullFovMul = 0.25f;    // a 25 % zoom pulse

#endif
