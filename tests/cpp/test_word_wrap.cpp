// Unit tests for hpl::WordWrapRows with the hpl-cjk-text break rule. pixi run test-cpp
#include "../../HPL2/core/include/graphics/WordWrap.h"
#include "../../crates/hpl-cjk-text/include/hpl_cjk_text.h"
#include <cstdio>
#include <string>

static int gFailures = 0;

// Every character is 1 unit wide, except CJK which is 2 (like a real font, roughly).
struct Width
{
	const std::wstring* s;
	float operator()(size_t a, size_t b) const
	{
		float w = 0;
		for(size_t i = a; i < b; ++i) w += hpl_cjk_is_cjk((*s)[i]) ? 2.0f : 1.0f;
		return w;
	}
};
static bool CjkBreak(wchar_t a, wchar_t b) { return hpl_cjk_break_allowed(a, b) != 0; }
static bool NoBreak(wchar_t, wchar_t) { return false; }

template<class TBreak>
static std::wstring Wrap(const std::wstring& s, float max, TBreak br)
{
	hpl::tWrapRows rows;
	Width w = { &s };
	hpl::WordWrapRows(s.c_str(), s.size(), max, w, br, rows);
	std::wstring out;
	for(size_t i = 0; i < rows.size(); ++i)
	{
		if(i) out += L'|';
		out += s.substr(rows[i].first, rows[i].second - rows[i].first);
	}
	return out;
}

static void Expect(const char* name, const std::wstring& got, const std::wstring& expected)
{
	if(got != expected)
	{
		std::printf("FAIL %s: got '%ls' expected '%ls'\n", name, got.c_str(), expected.c_str());
		++gFailures;
	}
}

int main()
{
	// Latin: greedy at spaces, the space at a break is dropped (stock behaviour).
	Expect("fits", Wrap(L"hello world", 20, NoBreak), L"hello world");
	Expect("two rows", Wrap(L"hello world foo", 11, NoBreak), L"hello world|foo");
	Expect("each word", Wrap(L"aa bb cc", 2, NoBreak), L"aa|bb|cc");
	Expect("newline", Wrap(L"ab\ncd", 20, NoBreak), L"ab|cd");
	Expect("newline then wrap", Wrap(L"x\naa bb", 3, NoBreak), L"x|aa|bb");
	// An over-long word stays whole: no empty row, no lost first character (stock bug).
	Expect("long word", Wrap(L"abcdefgh", 3, NoBreak), L"abcdefgh");
	Expect("long word after short", Wrap(L"a abcdefgh b", 3, NoBreak), L"a|abcdefgh|b");

	// CJK (2 units per char): breaks between characters, never inside Latin.
	Expect("cjk", Wrap(L"\x4F60\x597D\x4E16\x754C", 4, CjkBreak), L"\x4F60\x597D|\x4E16\x754C"); // 你好|世界
	// 避頭尾: '，' may not start a row, so 好， moves down together.
	Expect("kinsoku start", Wrap(L"\x4F60\x597D\xFF0C\x4E16", 4, CjkBreak), L"\x4F60|\x597D\xFF0C|\x4E16");
	// 避頭尾: '「' may not end a row.
	Expect("kinsoku end", Wrap(L"\x4F60\x300C\x597D\x300D", 4, CjkBreak), L"\x4F60|\x300C\x597D\x300D");
	// Mixed: Latin word kept whole, break after a space or between CJK.
	Expect("mixed", Wrap(L"Mandus \x5148\x751F\x8D70", 8, CjkBreak), L"Mandus|\x5148\x751F\x8D70");
	Expect("mixed narrow", Wrap(L"Mandus \x5148\x751F\x8D70", 6, CjkBreak), L"Mandus|\x5148\x751F\x8D70");
	Expect("cjk newline", Wrap(L"\x4F60\n\x597D", 20, CjkBreak), L"\x4F60|\x597D");
	Expect("empty", Wrap(L"", 5, CjkBreak), L"");

	if(gFailures == 0) std::printf("test_word_wrap: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
