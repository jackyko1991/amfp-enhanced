// Unit tests for the clue-word colouring. pixi run test-cpp
#include "../../Game/src/game/LuxKeywords.h"
#include <cstdio>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

// Keyword runs wrapped in [], for easy comparison.
static std::wstring Mark(const std::wstring& asText, const std::wstring& asList)
{
	std::vector<cLuxTextSpan> v = LuxKeywordSpans(asText, LuxParseKeywords(asList));
	std::wstring s;
	size_t lCovered = 0;
	for(size_t i = 0; i < v.size(); ++i)
	{
		if(v[i].mlStart != lCovered) return L"(gap)";
		std::wstring t = asText.substr(v[i].mlStart, v[i].mlLength);
		s += v[i].mbKeyword ? L"[" + t + L"]" : t;
		lCovered += v[i].mlLength;
	}
	return lCovered == asText.size() ? s : L"(short)";
}

int main()
{
	using std::wstring;
	Expect("parse trims, drops empties, longest first",
		LuxParseKeywords(L" winch | fuse box||fuse ") == std::vector<wstring>{L"fuse box", L"winch", L"fuse"});
	Expect("whole word", Mark(L"Find the winch.", L"winch") == L"Find the [winch].");
	Expect("any case", Mark(L"Winch first", L"winch") == L"[Winch] first");
	Expect("not inside a word", Mark(L"He refused it", L"fuse") == L"He refused it");
	Expect("plural s and es", Mark(L"fuses and winches", L"fuse|winch") == L"[fuses] and [winches]");
	Expect("longest wins", Mark(L"Another fuse box.", L"fuse|fuse box") == L"Another [fuse box].");
	Expect("two in a row", Mark(L"the altar candlestick", L"altar|candlestick") == L"the [altar] [candlestick]");
	Expect("CJK anywhere", Mark(wstring(L"\x627E\x5230\x7D5E\x76E4\x4E86"), wstring(L"\x7D5E\x76E4")) == wstring(L"\x627E\x5230[\x7D5E\x76E4]\x4E86"));
	Expect("empty list", Mark(L"plain text", L"") == L"plain text");
	Expect("empty text", LuxKeywordSpans(L"", LuxParseKeywords(L"fuse")).empty());
	Expect("possessive is one word", Mark(L"the winch's chain", L"winch") == L"the winch's chain");

	if(gFailures == 0) std::printf("test_keywords: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
