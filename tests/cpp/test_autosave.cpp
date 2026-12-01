// Unit tests for autosave timing and the two kinds of save file. pixi run test-cpp
#include "../../Game/src/game/LuxAutoSave.h"
#include <cstdio>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	// File kinds: autosaves rotate among themselves, manual saves are kept.
	Expect("auto", LuxSaveKind(L"AutoSave_Mansion_2026_11_30_21_3_5_0.sav") == eLuxSaveKind_Auto);
	Expect("auto any case", LuxSaveKind(L"autosave_Mansion_2026_11_30_21_3_5_0.sav") == eLuxSaveKind_Auto);
	Expect("manual", LuxSaveKind(L"Save_Mansion_2026_11_30_21_3_5_0.sav") == eLuxSaveKind_Manual);
	Expect("other", LuxSaveKind(L"Snapshot.sav") == eLuxSaveKind_Other && LuxSaveKind(L"Saved_x.sav") == eLuxSaveKind_Other);

	// How many autosaves are kept: Off as shipped, Enhanced levels the newest 5.
	Expect("off keeps shipped count", LuxAutoSavesToKeep(eLuxAutoSave_Off, 20) == 20);
	Expect("enhanced keeps 5", LuxAutoSavesToKeep(eLuxAutoSave_MapChange, 20) == 5 && LuxAutoSavesToKeep(eLuxAutoSave_Every15, 20) == 5);
	Expect("bad level as shipped", LuxAutoSavesToKeep(-1, 20) == 20 && LuxAutoSavesToKeep(eLuxAutoSave_LastEnum, 20) == 20);

	// Levels.
	Expect("off: nothing extra", !LuxAutoSaveOnMapChange(eLuxAutoSave_Off) && LuxAutoSaveInterval(eLuxAutoSave_Off) == 0);
	Expect("map change only", LuxAutoSaveOnMapChange(eLuxAutoSave_MapChange) && LuxAutoSaveInterval(eLuxAutoSave_MapChange) == 0);
	Expect("every 10 also on map change", LuxAutoSaveOnMapChange(eLuxAutoSave_Every10) && LuxAutoSaveInterval(eLuxAutoSave_Every10) == 600);

	// Safe moments.
	Expect("safe", LuxAutoSaveSafe(true, false, false, false, false));
	Expect("not in story, danger, menu, death", !LuxAutoSaveSafe(true, false, true, false, false) && !LuxAutoSaveSafe(true, false, false, true, false)
		&& !LuxAutoSaveSafe(true, false, false, false, true) && !LuxAutoSaveSafe(true, true, false, false, false) && !LuxAutoSaveSafe(false, false, false, false, false));

	// Timed saves count play time only, wait for a safe moment, restart on any save.
	{
		cLuxAutoSaveTimer t; t.SetLevel(eLuxAutoSave_Every5);
		Expect("not yet", !t.Update(299, true, true));
		Expect("paused time does not count", !t.Update(500, false, true));
		Expect("due at 5 min", t.Update(1, true, true));
		Expect("waits while unsafe", !t.Update(1, true, false));
		Expect("then saves when safe", t.Update(0.1f, true, true));
		t.OnSaved();
		Expect("restarted", !t.Update(10, true, true));
	}
	// Map change: pending until a safe moment; the map's own arrival save covers it.
	{
		cLuxAutoSaveTimer t; t.SetLevel(eLuxAutoSave_MapChange);
		t.OnMapChange();
		Expect("pending waits for safety", !t.Update(0.1f, false, false) && t.IsMapChangePending());
		Expect("saves when safe", t.Update(0.1f, true, true));
		t.OnSaved();
		Expect("done", !t.Update(0.1f, true, true));
		t.OnMapChange(); t.OnSaved();   // the script saved on arrival
		Expect("script save covers it", !t.Update(0.1f, true, true));
		Expect("no interval at this level", !t.Update(100000, true, true));
	}
	{
		cLuxAutoSaveTimer t; t.SetLevel(eLuxAutoSave_Off);
		t.OnMapChange();
		Expect("off: no map-change save", !t.Update(0.1f, true, true) && !t.Update(100000, true, true));
	}

	if(gFailures == 0) std::printf("test_autosave: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
