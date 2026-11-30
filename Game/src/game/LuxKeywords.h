/*
 * AMFP-2026: clue words drawn in a warm colour (Guidance option, LuxGuidance.h). The list is a
 * translatable string, AMFP2026/Keywords in the Enhanced lang file: words separated by "|".
 * Latin words match whole words, any case, plural "s"/"es" included; CJK words match anywhere.
 * The longest word wins ("fuse box" before "fuse"). Pure, unit tested in tests/cpp/test_keywords.cpp.
 */
#ifndef LUX_KEYWORDS_H
#define LUX_KEYWORDS_H

#include <algorithm>
#include <string>
#include <vector>

struct cLuxTextSpan
{
	size_t mlStart;
	size_t mlLength;
	bool mbKeyword;
};

inline bool LuxIsWordChar(wchar_t c)
{
	return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') ||
		   c == L'\'' || (c >= 0xC0 && c < 0x2E80);
}

inline wchar_t LuxFoldCase(wchar_t c) { return (c >= L'A' && c <= L'Z') ? (wchar_t)(c - L'A' + L'a') : c; }

inline bool LuxLongerFirst(const std::wstring& a, const std::wstring& b) { return a.size() > b.size(); }

/** "fuse box| winch |" -> {"fuse box", "winch"}, longest first. */
inline std::vector<std::wstring> LuxParseKeywords(const std::wstring& asList)
{
	std::vector<std::wstring> vOut;
	size_t lStart = 0;
	while(lStart <= asList.size())
	{
		size_t lEnd = asList.find(L'|', lStart);
		if(lEnd == std::wstring::npos) lEnd = asList.size();
		std::wstring s = asList.substr(lStart, lEnd - lStart);
		size_t a = s.find_first_not_of(L" \t\r\n"), b = s.find_last_not_of(L" \t\r\n");
		if(a != std::wstring::npos) vOut.push_back(s.substr(a, b - a + 1));
		lStart = lEnd + 1;
	}
	std::stable_sort(vOut.begin(), vOut.end(), LuxLongerFirst);
	return vOut;
}

/** Length of the keyword match at alPos (0: none). */
inline size_t LuxKeywordMatchAt(const std::wstring& asText, size_t alPos, const std::wstring& asWord)
{
	if(asWord.empty() || alPos + asWord.size() > asText.size()) return 0;
	for(size_t i = 0; i < asWord.size(); ++i)
		if(LuxFoldCase(asText[alPos + i]) != LuxFoldCase(asWord[i])) return 0;
	if(LuxIsWordChar(asWord[0]) == false) return asWord.size();          // CJK: anywhere
	if(alPos > 0 && LuxIsWordChar(asText[alPos - 1])) return 0;          // whole words only
	size_t lEnd = alPos + asWord.size();
	if(lEnd < asText.size() && LuxFoldCase(asText[lEnd]) == L's') ++lEnd;   // plural
	else if(lEnd + 1 < asText.size() && LuxFoldCase(asText[lEnd]) == L'e' && LuxFoldCase(asText[lEnd + 1]) == L's') lEnd += 2;
	if(lEnd < asText.size() && LuxIsWordChar(asText[lEnd])) return 0;
	return lEnd - alPos;
}

/** The text split into plain and keyword runs, in order, covering all of it. */
inline std::vector<cLuxTextSpan> LuxKeywordSpans(const std::wstring& asText, const std::vector<std::wstring>& avKeywords)
{
	std::vector<cLuxTextSpan> vSpans;
	size_t lPlain = 0, i = 0;
	while(i < asText.size())
	{
		size_t lLen = 0;
		for(size_t k = 0; k < avKeywords.size() && lLen == 0; ++k) lLen = LuxKeywordMatchAt(asText, i, avKeywords[k]);
		if(lLen == 0) { ++i; continue; }
		if(i > lPlain) { cLuxTextSpan p = { lPlain, i - lPlain, false }; vSpans.push_back(p); }
		cLuxTextSpan kw = { i, lLen, true };
		vSpans.push_back(kw);
		i += lLen;
		lPlain = i;
	}
	if(lPlain < asText.size()) { cLuxTextSpan p = { lPlain, asText.size() - lPlain, false }; vSpans.push_back(p); }
	return vSpans;
}

#endif
