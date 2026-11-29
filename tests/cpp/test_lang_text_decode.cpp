// Unit tests for hpl::LangDecodeText. Build and run: pixi run test-cpp
#include "../../HPL2/core/include/resources/LangTextDecode.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, const std::wstring& got, const std::wstring& expected)
{
	if(got != expected)
	{
		std::printf("FAIL %s: got [", name);
		for(size_t i = 0; i < got.size(); ++i) std::printf(" %04X", (unsigned)got[i]);
		std::printf(" ] expected [");
		for(size_t i = 0; i < expected.size(); ++i) std::printf(" %04X", (unsigned)expected[i]);
		std::printf(" ]\n");
		++gFailures;
	}
}

int main()
{
	for(int native = 0; native < 2; ++native)
	{
		bool b = native != 0;
		// Shared behaviour: ASCII, commands, 2-byte UTF-8 (stock files rely on these).
		Expect("ascii", hpl::LangDecodeText("Hello", b), L"Hello");
		Expect("br", hpl::LangDecodeText("a[br]b", b), L"a\nb");
		Expect("u escape", hpl::LangDecodeText("[u20013][u25991]", b), L"\x4E2D\x6587");
		Expect("unknown command kept", hpl::LangDecodeText("[x]y", b), L"[x]y");
		Expect("two-byte", hpl::LangDecodeText("\xC4\x8C" "e", b), L"\x010C" L"e"); // Če
		Expect("empty", hpl::LangDecodeText("", b), L"");
	}

	// Native: 3-byte UTF-8 (CJK, German quotes) decodes; stock mangles it.
	Expect("native cjk", hpl::LangDecodeText("\xE8\xB1\xAC\xE7\x8E\x80", true), L"\x8C6C\x7380");
	Expect("native quote", hpl::LangDecodeText("\xE2\x80\x9E" "a", true), L"\x201E" L"a");
	Expect("native cjk around commands", hpl::LangDecodeText("\xE4\xBD\xA0[br]\xE5\xA5\xBD[u65]", true), L"\x4F60\n\x597D" L"A");
	// Astral and malformed bytes: U+FFFD, never a surrogate pair.
	Expect("native astral", hpl::LangDecodeText("\xF0\xA0\x80\x80" "x", true), L"\xFFFD" L"x");
	Expect("native stray byte", hpl::LangDecodeText("a\x80" "b", true), L"a\xFFFD" L"b");
	Expect("native truncated at end", hpl::LangDecodeText("a\xE4\xBD", true), L"a\xFFFD");

	// Stock decoder, kept bit-for-bit when native is off: 3-byte input is mangled.
	std::wstring stock = hpl::LangDecodeText("\xE8\xB1\xAC", false);
	// E8 B1 -> 0x231; AC then pairs with the terminating NUL -> 0x300 (stock reads past the end).
	Expect("stock mangles 3-byte", stock, L"\x0231\x0300");

	if(gFailures == 0) std::printf("test_lang_text_decode: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
