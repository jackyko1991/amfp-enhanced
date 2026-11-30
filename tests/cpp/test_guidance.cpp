// Unit tests for the objective reminder and the stuck nudge. pixi run test-cpp
#include "../../Game/src/game/LuxGuidance.h"
#include <cstdio>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	using std::wstring;

	// First sentence of a hint, in the game's own words.
	Expect("first sentence", LuxFirstSentence(wstring(L"I wake alone. The house is silent."), 160) == L"I wake alone.");
	Expect("question", LuxFirstSentence(wstring(L"Perhaps they hid there? I insisted."), 160) == L"Perhaps they hid there?");
	Expect("abbreviation-like dot inside a word kept", LuxFirstSentence(wstring(L"Room 3.5 is cold. Go."), 160) == L"Room 3.5 is cold.");
	Expect("line breaks become spaces", LuxFirstSentence(wstring(L"Under the\nstairs. Then"), 160) == L"Under the stairs.");
	Expect("Chinese full stop", LuxFirstSentence(wstring(L"\x6211\x9192\x4F86\x3002\x5C4B\x88E1"), 160) == wstring(L"\x6211\x9192\x4F86\x3002"));
	Expect("no end mark: whole text", LuxFirstSentence(wstring(L"Look beyond the paintings"), 160) == L"Look beyond the paintings");
	wstring sLong = L"one two three four five six seven eight nine ten. End";
	Expect("long sentence cut at a word", LuxFirstSentence(sLong, 20) == L"one two three four...");
	Expect("empty", LuxFirstSentence(wstring(L""), 160).empty());

	// Stuck timer: counts only while playing, nudges every interval without progress.
	{
		cLuxStuckTimer t(300.0f);
		t.Update(200.0f, true);
		Expect("not yet", !t.TakeNudge());
		t.Update(500.0f, false);   // menus, journal, story scenes do not count
		Expect("paused while not playing", !t.TakeNudge());
		t.Update(100.0f, true);
		Expect("nudge at the interval", t.TakeNudge());
		Expect("only once", !t.TakeNudge());
		t.Update(299.0f, true);
		Expect("not again too soon", !t.TakeNudge());
		t.Update(1.0f, true);
		Expect("again after another interval", t.TakeNudge());
		t.Update(250.0f, true);
		t.OnProgress();
		t.Update(100.0f, true);
		Expect("progress restarts the wait", !t.TakeNudge());
		t.Update(-5.0f, true);
		Expect("robust to odd steps", !t.TakeNudge());
	}

	// Two layers (Normal): plain nudge at 3 min, coloured at 6 min, colour stays until progress.
	{
		cLuxStuckTimer t(180.0f, 360.0f);
		t.Update(179.0f, true);
		Expect("layers: nothing before 3 min", !t.TakeNudge() && !t.IsColourLayer());
		t.Update(1.0f, true);
		Expect("layers: plain nudge at 3 min", t.TakeNudge() && !t.IsColourLayer());
		t.Update(179.0f, true);
		Expect("layers: quiet until 6 min", !t.TakeNudge() && !t.IsColourLayer());
		t.Update(1.0f, true);
		Expect("layers: coloured nudge at 6 min", t.TakeNudge() && t.IsColourLayer());
		t.Update(359.0f, true);
		Expect("layers: colour stays", !t.TakeNudge() && t.IsColourLayer());
		t.Update(1.0f, true);
		Expect("layers: then every 6 min", t.TakeNudge());
		t.OnProgress();
		Expect("layers: progress clears the colour", !t.IsColourLayer());
		t.Update(1000.0f, true);
		Expect("layers: a long frame gives one nudge", t.TakeNudge() && !t.TakeNudge());
	}
	{
		cLuxStuckTimer t(180.0f, LuxGuidanceRepeat(eLuxGuidance_Full));
		t.Update(180.0f, true); Expect("full: nudge at 3 min", t.TakeNudge());
		t.Update(180.0f, true); Expect("full: every 3 min", t.TakeNudge());
		Expect("full: no timed colour layer (always on)", !t.IsColourLayer() && LuxGuidanceKeywordsAlways(eLuxGuidance_Full));
	}

	// Levels.
	Expect("off: nothing", !LuxGuidanceObjective(eLuxGuidance_Off) && !LuxGuidanceNudges(eLuxGuidance_Off));
	Expect("light: objective only", LuxGuidanceObjective(eLuxGuidance_Light) && !LuxGuidanceNudges(eLuxGuidance_Light));
	Expect("normal: nudges, colour only when stuck", LuxGuidanceNudges(eLuxGuidance_Normal) && !LuxGuidanceKeywordsAlways(eLuxGuidance_Normal)
		&& LuxGuidanceRepeat(eLuxGuidance_Normal) == kLuxStuckColourTime);
	Expect("old checkboxes", LuxGuidanceFromChecks(false, false) == eLuxGuidance_Off && LuxGuidanceFromChecks(true, false) == eLuxGuidance_Light
		&& LuxGuidanceFromChecks(true, true) == eLuxGuidance_Normal);

	if(gFailures == 0) std::printf("test_guidance: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
