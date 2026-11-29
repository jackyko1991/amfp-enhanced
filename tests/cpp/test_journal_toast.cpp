// Unit tests for the brief "new hint / note" HUD rows. pixi run test-cpp
#include "../../Game/src/game/LuxJournalToast.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	cLuxJournalToast t;
	Expect("nothing at start", t.HintAlpha() == 0 && t.NoteAlpha() == 0);

	t.OnNewHint();
	Expect("fades in", t.HintAlpha() == 0 && t.NoteAlpha() == 0);
	t.Update(kLuxToastFadeIn);
	Expect("fully shown after fade in", t.HintAlpha() > 0.99f);
	t.Update(kLuxToastTime - kLuxToastFadeIn - kLuxToastFadeOut * 0.5f);
	Expect("fading out at the end", t.HintAlpha() > 0.4f && t.HintAlpha() < 0.6f);
	t.Update(1.0f);
	Expect("gone after the time", t.HintAlpha() == 0);

	// A second hint restarts the timer; hint and note run independently.
	t.OnNewHint(); t.Update(1.0f); t.OnNewNote(); t.Update(1.0f);
	Expect("both shown", t.HintAlpha() > 0.99f && t.NoteAlpha() > 0.99f);
	t.OnOpenedHint();
	Expect("opening the hint hides its row", t.HintAlpha() == 0 && t.NoteAlpha() > 0.99f);
	t.Clear();
	Expect("clear hides all", t.NoteAlpha() == 0);

	// Negative or huge time steps never break it.
	t.OnNewNote(); t.Update(-1.0f); t.Update(1000.0f);
	Expect("robust to odd steps", t.NoteAlpha() == 0);

	if(gFailures == 0) std::printf("test_journal_toast: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
