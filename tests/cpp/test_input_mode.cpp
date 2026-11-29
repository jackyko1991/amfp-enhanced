// Unit tests for the last-used-input rule. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxInputMode.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	// No activity keeps the current mode.
	Expect("idle keeps keyboard", LuxNextInputMode(false, false, false) == false);
	Expect("idle keeps gamepad", LuxNextInputMode(true, false, false) == true);
	// Any pad button / stick switches to gamepad; any key / mouse switches back.
	Expect("pad switches to gamepad", LuxNextInputMode(false, true, false) == true);
	Expect("keyboard switches back", LuxNextInputMode(true, false, true) == false);
	// Both in the same frame (e.g. resting a hand on the mouse): the pad wins, so a player
	// holding a controller is not flipped back by a jittery mouse.
	Expect("both: pad wins", LuxNextInputMode(false, true, true) == true);

	// Stick dead zone: small drift is not activity.
	Expect("drift is not activity", !LuxStickActive(0.2f));
	Expect("tilt is activity", LuxStickActive(0.6f) && LuxStickActive(-0.6f));

	// A controller that is connected (at start or plugged in) means the player uses it:
	// glyphs from the first frame. Unplugging it falls back to keyboard / mouse.
	Expect("pad found at start", LuxInputModeOnPadChange(false, false, true) == true);
	Expect("pad unplugged", LuxInputModeOnPadChange(true, true, false) == false);
	Expect("same pad again keeps the choice", LuxInputModeOnPadChange(false, true, true) == false);
	Expect("still no pad keeps the choice", LuxInputModeOnPadChange(false, false, false) == false);

	if(gFailures == 0) std::printf("test_input_mode: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
