// Unit tests for the loading percentage. pixi run test-cpp
#include "../../Game/src/game/LuxLoadProgress.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	// First visit: default phase times.
	{
		cLuxLoadProgress p;
		p.Begin(0, 1000);
		Expect("starts at 0", p.Percent(1000) == 0);
		int a = p.Percent(1150);
		Expect("time moves the uncounted first phase", a > 0 && a < 10);
		p.SetPhase(eLuxLoadPhase_Static, 1300);
		p.SetCount(50, 100);
		int b = p.Percent(1300);
		Expect("static counter half way", b > a && b < 40);
		p.SetPhase(eLuxLoadPhase_Entities, 2000);
		p.SetCount(0, 1000);
		int c = p.Percent(2000);
		Expect("entities start after static", c >= b);
		p.SetCount(1000, 1000);
		int d = p.Percent(3000);
		p.SetPhase(eLuxLoadPhase_Enter, 3200);
		int e = p.Percent(3200);
		Expect("enter phase starts later", e >= d && e < 75);
		int f = p.Percent(3200 + 2200 * 5);
		Expect("long uncounted phase never shows 100", f <= 99 && f > 90);
		Expect("never backwards", p.Percent(3300) == f);
		float vTaken[eLuxLoadPhase_LastEnum];
		p.Finish(3200 + 2200 * 5, vTaken);
		Expect("done shows 100", p.Percent(0) == 100);
		Expect("phase times recorded", vTaken[eLuxLoadPhase_Static] == 700 && vTaken[eLuxLoadPhase_Enter] == 11000
			&& vTaken[eLuxLoadPhase_Prepare] == 300);
	}
	// Second visit: learned times set the shares (a long enter phase gets a big share).
	{
		float vLearned[eLuxLoadPhase_LastEnum] = { 100, 100, 100, 100, 9600 };
		cLuxLoadProgress p;
		p.Begin(vLearned, 0);
		p.SetPhase(eLuxLoadPhase_Enter, 400);
		Expect("learned shares", p.Percent(400) <= 5);
		Expect("half of the learned enter time is about half way", p.Percent(400 + 4800) > 40 && p.Percent(400 + 4800) < 55);
	}
	// Skipped phases and odd input.
	{
		cLuxLoadProgress p;
		p.Begin(0, 0);
		p.SetPhase(eLuxLoadPhase_Entities, 10);
		p.SetPhase(eLuxLoadPhase_Static, 20);   // backwards: ignored
		Expect("no going back a phase", p.GetPhase() == eLuxLoadPhase_Entities);
		p.SetCount(5, 0);
		Expect("zero total does not divide", p.Percent(20) >= 0);
	}

	if(gFailures == 0) std::printf("test_load_progress: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
