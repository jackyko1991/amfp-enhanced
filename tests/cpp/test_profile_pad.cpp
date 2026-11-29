// Unit tests for gamepad control of the profile window. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxProfilePad.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	// A select, Y create, X delete, B back (Xbox conventions; X/Y arrive as UI Delete / Clear).
	Expect("A selects", LuxProfilePadAction(kLuxUIPrimary) == eLuxProfilePad_Select);
	Expect("Y creates", LuxProfilePadAction(kLuxUIClear) == eLuxProfilePad_Create);
	Expect("X deletes", LuxProfilePadAction(kLuxUIDelete) == eLuxProfilePad_Delete);
	Expect("B goes back", LuxProfilePadAction(kLuxUISecondary) == eLuxProfilePad_Back);
	Expect("bumpers do nothing", LuxProfilePadAction(kLuxUIPrevPage) == eLuxProfilePad_None);

	// Up / down walk the list and stop at the ends.
	Expect("down moves", LuxListStep(0, 3, +1) == 1);
	Expect("up moves", LuxListStep(2, 3, -1) == 1);
	Expect("stops at bottom", LuxListStep(2, 3, +1) == 2);
	Expect("stops at top", LuxListStep(0, 3, -1) == 0);
	Expect("nothing selected starts at top", LuxListStep(-1, 3, +1) == 0);
	Expect("empty list", LuxListStep(-1, 0, +1) == -1);

	if(gFailures == 0) std::printf("test_profile_pad: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
