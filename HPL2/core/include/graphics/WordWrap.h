/*
 * AMFP-2026: greedy word wrap with pluggable width and break rules, unit tested in
 * tests/cpp/test_word_wrap.cpp. Used by iFontData::GetWordWrapRows when native CJK is on.
 *
 * Break opportunities:
 *  - at a space (the space is dropped at the break),
 *  - before character i when afCanBreak(s[i-1], s[i]) (nothing dropped; CJK, 避頭尾),
 *  - '\n' always ends a row (dropped).
 * A row ends at the last opportunity that still fits; a single unit wider than the row stays
 * whole on its own row (never split mid-word, never an empty row).
 */
#ifndef HPL_WORD_WRAP_H
#define HPL_WORD_WRAP_H

#include <cstddef>
#include <utility>
#include <vector>

namespace hpl {

typedef std::vector<std::pair<size_t, size_t> > tWrapRows; // [start, end) per row

/**
 * afWidth(start, end) gives the drawn width of s[start, end).
 */
template<class TWidth, class TCanBreak>
void WordWrapRows(const wchar_t* apText, size_t alLen, float afMaxWidth,
				  TWidth afWidth, TCanBreak afCanBreak, tWrapRows& aRows)
{
	size_t lFirst = 0;
	bool bHasBreak = false;
	size_t lBreakEnd = 0, lBreakNext = 0; // row end / next row start of the last opportunity

	for(size_t pos = 0; pos < alLen; ++pos)
	{
		wchar_t c = apText[pos];
		if(c == L'\n')
		{
			aRows.push_back(std::make_pair(lFirst, pos));
			lFirst = pos + 1;
			bHasBreak = false;
			continue;
		}

		bool bCandidate = false;
		size_t lEnd = pos, lNext = pos;
		if(c == L' ')
		{
			bCandidate = true;
			lNext = pos + 1;
		}
		// After a space the space itself is the opportunity (so the row drops it).
		else if(pos > lFirst && apText[pos - 1] != L' ' && afCanBreak(apText[pos - 1], c))
		{
			bCandidate = true;
		}
		if(!bCandidate) continue;

		if(bHasBreak && afWidth(lFirst, lEnd) > afMaxWidth)
		{
			aRows.push_back(std::make_pair(lFirst, lBreakEnd));
			lFirst = lBreakNext;
			bHasBreak = false;
		}
		if(lEnd > lFirst)
		{
			bHasBreak = true;
			lBreakEnd = lEnd;
			lBreakNext = lNext;
		}
	}

	if(bHasBreak && afWidth(lFirst, alLen) > afMaxWidth)
	{
		aRows.push_back(std::make_pair(lFirst, lBreakEnd));
		lFirst = lBreakNext;
	}
	aRows.push_back(std::make_pair(lFirst, alLen));
}

}

#endif
