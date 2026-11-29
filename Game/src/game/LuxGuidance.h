/*
 * AMFP-2026: gentle guidance (Enhanced options, on under Modern): the objective reminder shows
 * the latest hint's title and first sentence (the game's own words); the stuck nudge brings it
 * up after a while without progress. No map, no markers (see PLAN.md).
 * Pure, unit tested in tests/cpp/test_guidance.cpp.
 */
#ifndef LUX_GUIDANCE_H
#define LUX_GUIDANCE_H

#include <string>

static const float kLuxStuckNudgeTime = 360.0f;   // seconds of play without progress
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

/** Play time without progress (a new map, checkpoint, hint, note or diary page). */
class cLuxStuckTimer
{
public:
	explicit cLuxStuckTimer(float afInterval = kLuxStuckNudgeTime) : mfInterval(afInterval), mfTime(0), mbDue(false) {}

	void Update(float afTimeStep, bool abPlaying)
	{
		if(abPlaying == false || afTimeStep <= 0) return;
		mfTime += afTimeStep;
		if(mfTime >= mfInterval) { mbDue = true; mfTime -= mfInterval; }
	}
	void OnProgress() { mfTime = 0; mbDue = false; }
	/** True once per interval without progress. */
	bool TakeNudge() { bool b = mbDue; mbDue = false; return b; }

private:
	float mfInterval;
	float mfTime;
	bool mbDue;
};

#endif
