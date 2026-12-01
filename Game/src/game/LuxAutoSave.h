/*
 * AMFP-2026: autosave and manual saves (Enhanced option "Autosave"). Pure, unit tested in
 * tests/cpp/test_autosave.cpp.
 *
 * - Two kinds of save file, side by side in the profile folder: autosaves ("AutoSave_...", the
 *   game's own name) rotate among themselves; manual saves ("Save_...", pause menu "Save game")
 *   are never deleted by the game.
 * - Option levels: Off (as shipped: only the saves the map scripts make), On map change (plus a
 *   save after every map change), Every 5 / 10 / 15 minutes (plus a timed save).
 * - How many autosaves are kept: Off keeps the shipped count (game.cfg MaxAutoSaves, 20); any
 *   other level keeps the newest kLuxAutoSavesKept (5), so frequent saves do not pile up.
 * - Extra saves happen only at a safe moment: playing freely (no story scene, menu or journal),
 *   alive, and no enemy hunting or searching. A pending save waits for one.
 */
#ifndef LUX_AUTO_SAVE_H
#define LUX_AUTO_SAVE_H

#include <string>

enum eLuxAutoSave
{
	eLuxAutoSave_Off,
	eLuxAutoSave_MapChange,
	eLuxAutoSave_Every5,
	eLuxAutoSave_Every10,
	eLuxAutoSave_Every15,
	eLuxAutoSave_LastEnum,
};

enum eLuxSaveKind
{
	eLuxSaveKind_Auto,
	eLuxSaveKind_Manual,
	eLuxSaveKind_Other,
};

static const wchar_t* const kLuxAutoSavePrefix = L"AutoSave";
static const wchar_t* const kLuxManualSavePrefix = L"Save";

inline bool LuxAutoSaveOnMapChange(int alLevel) { return alLevel >= eLuxAutoSave_MapChange && alLevel < eLuxAutoSave_LastEnum; }

static const int kLuxAutoSavesKept = 5;

/** How many autosaves to keep, the new one included. Off = as shipped (alShippedMax). */
inline int LuxAutoSavesToKeep(int alLevel, int alShippedMax)
{
	if(alLevel > eLuxAutoSave_Off && alLevel < eLuxAutoSave_LastEnum) return kLuxAutoSavesKept;
	return alShippedMax;
}

/** Seconds between timed saves, 0 = none. */
inline float LuxAutoSaveInterval(int alLevel)
{
	switch(alLevel)
	{
	case eLuxAutoSave_Every5: return 300.0f;
	case eLuxAutoSave_Every10: return 600.0f;
	case eLuxAutoSave_Every15: return 900.0f;
	default: return 0.0f;
	}
}

inline bool LuxStartsWithI(const std::wstring& s, const std::wstring& p)
{
	if(s.size() < p.size()) return false;
	for(size_t i = 0; i < p.size(); ++i)
	{
		wchar_t a = s[i], b = p[i];
		if(a >= L'A' && a <= L'Z') a = (wchar_t)(a - L'A' + L'a');
		if(b >= L'A' && b <= L'Z') b = (wchar_t)(b - L'A' + L'a');
		if(a != b) return false;
	}
	return true;
}

/** Which kind a save file name is ("AutoSave_<map>_...sav", "Save_<map>_...sav"). */
inline int LuxSaveKind(const std::wstring& asFile)
{
	if(LuxStartsWithI(asFile, std::wstring(kLuxAutoSavePrefix) + L"_")) return eLuxSaveKind_Auto;
	if(LuxStartsWithI(asFile, std::wstring(kLuxManualSavePrefix) + L"_")) return eLuxSaveKind_Manual;
	return eLuxSaveKind_Other;
}

/** A moment the game can be saved without surprising the player on load. */
inline bool LuxAutoSaveSafe(bool abPlayerActive, bool abDead, bool abStoryScene, bool abInDanger, bool abInMenu)
{
	return abPlayerActive && !abDead && !abStoryScene && !abInDanger && !abInMenu;
}

/** When the extra autosaves are due. Counts play time only; any save restarts it.
 *  Call OnMapChange before the new map's OnStart / OnEnter run: when the map's own script saves
 *  on arrival (most do), that save clears the pending one. */
class cLuxAutoSaveTimer
{
public:
	cLuxAutoSaveTimer() : mlLevel(eLuxAutoSave_Off), mfSinceSave(0), mbMapChangePending(false) {}

	void SetLevel(int alLevel) { mlLevel = alLevel; }
	int GetLevel() const { return mlLevel; }

	/** A map change started: save at the next safe moment, unless something saves first. */
	void OnMapChange() { if(LuxAutoSaveOnMapChange(mlLevel)) mbMapChangePending = true; }
	/** Any save (script, quit, manual, ours) restarts the wait and covers a pending one. */
	void OnSaved() { mfSinceSave = 0; mbMapChangePending = false; }

	/** True when a save should happen now. */
	bool Update(float afTimeStep, bool abPlaying, bool abSafe)
	{
		if(abPlaying && afTimeStep > 0) mfSinceSave += afTimeStep;
		if(abSafe == false) return false;
		if(mbMapChangePending) return true;
		float fInterval = LuxAutoSaveInterval(mlLevel);
		return fInterval > 0 && mfSinceSave >= fInterval;
	}

	bool IsMapChangePending() const { return mbMapChangePending; }
	float GetSinceSave() const { return mfSinceSave; }

private:
	int mlLevel;
	float mfSinceSave;
	bool mbMapChangePending;
};

#endif
