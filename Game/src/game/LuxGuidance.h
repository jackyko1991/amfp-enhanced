/*
 * AMFP-2026: gentle guidance, one Enhanced option with four levels (Modern = Normal):
 *   Off     nothing extra (the original game)
 *   Light   the objective line: the latest hint's title and first sentence (the game's own
 *           words), when a hint is new and on request (D-pad down / O)
 *   Normal  + the stuck nudge: after 3 minutes without progress the objective comes back up;
 *           after 6 minutes again, now with the clue words coloured (LuxKeywords.h), and the
 *           colour stays until the player makes progress
 *   Full    + clue words always coloured, nudge every 3 minutes
 * No map, no markers, no new hint text (see PLAN.md).
 * Pure, unit tested in tests/cpp/test_guidance.cpp.
 */
#ifndef LUX_GUIDANCE_H
#define LUX_GUIDANCE_H

#include <string>

enum eLuxGuidance
{
	eLuxGuidance_Off,
	eLuxGuidance_Light,
	eLuxGuidance_Normal,
	eLuxGuidance_Full,
	eLuxGuidance_LastEnum,
};

static const float kLuxStuckNudgeTime = 180.0f;   // first nudge: seconds of play without progress
static const float kLuxStuckColourTime = 360.0f;  // second nudge, clue words coloured (Normal)
static const float kLuxObjectiveShowTime = 8.0f;  // seconds the objective line stays up

/** The first sentence of a hint text, on one line, at most alMaxChars (cut at a word, "..."). */
inline std::wstring LuxFirstSentence(const std::wstring& asText, size_t alMaxChars)
{
	std::wstring s;
	for(size_t i = 0; i < asText.size(); ++i)
	{
		wchar_t c = asText[i];
		if(c == L'\n' || c == L'\r' || c == L'\t') c = L' ';
		if(c == L' ' && (s.empty() || s[s.size() - 1] == L' ')) continue;
		s += c;
		bool bCjkEnd = c == 0x3002 || c == 0xFF1F || c == 0xFF01;               // 。？！
		bool bLatinEnd = (c == L'.' || c == L'?' || c == L'!') &&
						 (i + 1 >= asText.size() || asText[i + 1] == L' ' || asText[i + 1] == L'\n');
		if(bCjkEnd || bLatinEnd) break;
	}
	while(!s.empty() && s[s.size() - 1] == L' ') s.erase(s.size() - 1);
	if(s.size() <= alMaxChars) return s;
	size_t lCut = s.rfind(L' ', alMaxChars);
	if(lCut == std::wstring::npos || lCut == 0) lCut = alMaxChars;
	return s.substr(0, lCut) + L"...";
}

inline bool LuxGuidanceObjective(int alLevel) { return alLevel >= eLuxGuidance_Light; }
inline bool LuxGuidanceNudges(int alLevel) { return alLevel >= eLuxGuidance_Normal; }
inline bool LuxGuidanceKeywordsAlways(int alLevel) { return alLevel >= eLuxGuidance_Full; }
/** Nudge times for a level: first nudge, then every alRepeat (colour layer from the repeat on). */
inline float LuxGuidanceRepeat(int alLevel) { return alLevel >= eLuxGuidance_Full ? kLuxStuckNudgeTime : kLuxStuckColourTime; }

/** Profiles saved before the level existed had two checkboxes (objective reminder, stuck nudge). */
inline int LuxGuidanceFromChecks(bool abObjectiveReminder, bool abStuckNudge)
{
	if(abStuckNudge) return eLuxGuidance_Normal;
	return abObjectiveReminder ? eLuxGuidance_Light : eLuxGuidance_Off;
}

/** Play time without progress (a new map, checkpoint, hint, note or diary page). */
class cLuxStuckTimer
{
public:
	/** Nudges at afFirst, then at every multiple of afRepeat (afRepeat defaults to afFirst). */
	explicit cLuxStuckTimer(float afFirst = kLuxStuckNudgeTime, float afRepeat = 0) { SetTimes(afFirst, afRepeat); }

	void SetTimes(float afFirst, float afRepeat = 0)
	{
		mfFirst = afFirst;
		mfRepeat = afRepeat > afFirst ? afRepeat : afFirst;
		OnProgress();
	}
	void Update(float afTimeStep, bool abPlaying)
	{
		if(abPlaying == false || afTimeStep <= 0) return;
		mfTime += afTimeStep;
		if(mfTime >= mfNext)
		{
			mbDue = true;
			if(mfNext < mfRepeat) mfNext = mfRepeat;
			while(mfNext <= mfTime) mfNext += mfRepeat;
		}
	}
	void OnProgress() { mfTime = 0; mfNext = mfFirst; mbDue = false; }
	/** True once per nudge time without progress. */
	bool TakeNudge() { bool b = mbDue; mbDue = false; return b; }
	/** The second layer: stuck past the repeat time (only when it is later than the first nudge). */
	bool IsColourLayer() const { return mfRepeat > mfFirst && mfTime >= mfRepeat; }

private:
	float mfFirst;
	float mfRepeat;
	float mfNext;
	float mfTime;
	bool mbDue;
};

#endif
