// Unit tests for the camera side of the comfort pass (LuxComfortCam.h). pixi run test-cpp
#include "../../Game/src/game/LuxComfortCam.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}
static bool Near(float a, float b, float e = 1e-4f) { return std::fabs(a - b) < e; }
static const float kPi = 3.14159265f;
static float Min(float a, float b) { return a < b ? a : b; }

struct LookAtRun { float fMaxDegPerSec; float fOvershootDeg; float fFinalErrDeg; float fTimeToCallback; };

// A copy of cLuxPlayerLookAt::Update (LuxPlayerHelpers.cpp) on one axis plus the comfort clamp of
// the current speed: dist -> wanted speed (Min with the max speed, as vanilla) -> eased current
// speed (x10 per second) -> step.
static LookAtRun SimLookAt(float afStartDeg, float afSpeedMul, float afMaxSpeed, float afCapDeg, float afDt, float afTime)
{
	LookAtRun r = { 0, 0, 0, -1 };
	float fAngle = afStartDeg * kPi / 180.0f, fGoal = 0, fCur = 0;
	for(float t = 0; t < afTime; t += afDt)
	{
		float fDist = fGoal - fAngle;
		float fWanted = Min(fDist * afSpeedMul, afMaxSpeed);
		fCur += (fWanted - fCur) * afDt * 10;
		fCur *= LuxComfortTurnSpeedScale(fCur, 0, afCapDeg);
		float fPrev = fAngle;
		fAngle += fCur * afDt;
		float fSpeedDeg = std::fabs(fAngle - fPrev) / afDt * 180.0f / kPi;
		if(fSpeedDeg > r.fMaxDegPerSec) r.fMaxDegPerSec = fSpeedDeg;
		// Started above the goal (positive), so a negative angle is an overshoot.
		if(-fAngle * 180.0f / kPi > r.fOvershootDeg) r.fOvershootDeg = -fAngle * 180.0f / kPi;
		if(r.fTimeToCallback < 0 && (fGoal - fAngle) * (fGoal - fAngle) < 0.01f) r.fTimeToCallback = t;
	}
	r.fFinalErrDeg = std::fabs(fAngle) * 180.0f / kPi;
	return r;
}

int main()
{
	cLuxComfortValues o = LuxComfortProfile(eLuxComfort_Original);
	cLuxComfortValues c = LuxComfortProfile(eLuxComfort_Comfort);
	cLuxComfortValues r = LuxComfortProfile(eLuxComfort_Reduced);

	// Original: identity everywhere.
	const float fStock = 1.2217305f; // ToRad(70) as the game computes it
	Expect("fov 70 keeps the stock float", LuxComfortBaseFovRad(fStock, o.mfFov) == fStock);
	Expect("fov 70 keeps a modded cfg value", LuxComfortBaseFovRad(1.0f, 70.0f) == 1.0f);
	Expect("fov 75 under comfort", Near(LuxComfortBaseFovRad(fStock, c.mfFov), 75.0f * kPi / 180.0f));
	Expect("no turn cap under original", LuxComfortTurnSpeedScale(50.0f, 3.0f, LuxComfortTurnCapDeg(o.mfTurnSpeed)) == 1.0f);
	Expect("no head move cap under original", LuxComfortHeadMoveCap(o.mfTurnSpeed) == 0);

	// Turn speed scale keeps the direction and caps the length.
	float fCap = LuxComfortTurnCapDeg(c.mfTurnSpeed);
	float fScale = LuxComfortTurnSpeedScale(3.0f, 4.0f, fCap);
	Expect("capped speed length", Near(5.0f * fScale, fCap * kPi / 180.0f));
	Expect("slow turns untouched", LuxComfortTurnSpeedScale(0.1f, 0.1f, fCap) == 1.0f && LuxComfortTurnSpeedScale(0, 0, fCap) == 1.0f);

	// Head moves proportional to the turn cap (PLAN: Comfort 1 m/s, Reduced 2 m/s).
	Expect("head move cap comfort 1 m/s", Near(LuxComfortHeadMoveCap(c.mfTurnSpeed), 1.0f));
	Expect("head move cap reduced 2 m/s", Near(LuxComfortHeadMoveCap(r.mfTurnSpeed), 2.0f));

	// Angular speed for the trace wraps the yaw.
	Expect("angular speed", Near(LuxComfortAngularSpeedDeg(0, 0, 0, 0.5f * kPi / 180.0f, 0.01f), 50.0f, 0.01f));
	Expect("angular speed wraps yaw", Near(LuxComfortAngularSpeedDeg(0, kPi - 0.01f, 0, -kPi + 0.01f, 0.1f), 0.02f / 0.1f * 180.0f / kPi, 0.01f));
	Expect("angular speed zero dt", LuxComfortAngularSpeedDeg(0, 0, 1, 1, 0) == 0);

	// A capped look-at: never faster than the cap, still reaches its target (the script callback
	// fires within 0.1 rad), little overshoot, settles. Fast script values, 60 fps and 10 fps.
	float vDt[] = { 1.0f / 60.0f, 0.1f };
	for(int i = 0; i < 2; ++i)
	{
		LookAtRun v = SimLookAt(120.0f, 5.0f, 9999.0f, 0, vDt[i], 6.0f);
		LookAtRun k = SimLookAt(120.0f, 5.0f, 9999.0f, fCap, vDt[i], 6.0f);
		Expect("vanilla look-at is fast", v.fMaxDegPerSec > 200.0f);
		Expect("capped look-at under the cap", k.fMaxDegPerSec <= fCap * 1.001f);
		Expect("capped look-at reaches the callback", k.fTimeToCallback > 0 && k.fTimeToCallback < 3.0f);
		Expect("capped look-at settles", k.fFinalErrDeg < 0.5f);
		Expect("capped look-at overshoots no more than vanilla", k.fOvershootDeg <= v.fOvershootDeg + 0.01f && k.fOvershootDeg < 3.0f);
	}
	// A slow scripted look-at (already under the cap) is unchanged.
	LookAtRun s0 = SimLookAt(40.0f, 1.0f, 0.5f, 0, 1.0f / 60.0f, 5.0f);
	LookAtRun s1 = SimLookAt(40.0f, 1.0f, 0.5f, fCap, 1.0f / 60.0f, 5.0f);
	Expect("slow look-at unchanged", s0.fTimeToCallback == s1.fTimeToCallback && s0.fFinalErrDeg == s1.fFinalErrDeg);

	// Pitch fade (LuxPlayer UpdateCamera): proportional, no momentum; the cap only slows it.
	{
		float fPitch = 60.0f * kPi / 180.0f, fGoal = 0, dt = 1.0f / 60.0f, t = 0;
		bool bDone = false, bOver = false;
		for(; t < 5.0f && !bDone; t += dt)
		{
			float fSpeed = (fGoal - fPitch) * 8.0f;
			fSpeed = Min(fSpeed, 10.0f); if(fSpeed < -10.0f) fSpeed = -10.0f;
			fPitch += LuxComfortLimitStep(dt * fSpeed, dt, fCap);
			if(fPitch < fGoal - 1e-6f) bOver = true;
			if(std::fabs(fGoal - fPitch) < 0.004f) bDone = true;
		}
		Expect("capped pitch fade finishes", bDone && t < 2.0f && !bOver);
	}

	if(gFailures == 0) std::printf("test_comfort_cam: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
