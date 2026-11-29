// The hpl-cjk-text C ABI from C++, linked like the game links it (any platform, 32 or 64-bit).
// Build and run: pixi run test-cpp
#include "../../crates/hpl-cjk-text/include/hpl_cjk_text.h"
#include <cstdio>
#include <cstring>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	Expect("abi version", hpl_cjk_abi_version() == HPL_CJK_ABI_VERSION);
	Expect("result layout", sizeof(HplCjkDecodeResult) == 12);

	// "豬a" + U+20000, decoded to 16-bit units. The engine widens each unit to wchar_t
	// (16-bit on Windows, 32-bit on Linux / macOS); astral code points become U+FFFD.
	const char src[] = "\xE8\xB1\xAC" "a" "\xF0\xA0\x80\x80";
	uint16_t dst[16];
	HplCjkDecodeResult res;
	int32_t rc = hpl_cjk_decode_utf8((const uint8_t*)src, (uint32_t)std::strlen(src), dst, 16, &res);
	Expect("decode ok", rc == HPL_CJK_OK);
	Expect("decode len", res.len == 3);
	Expect("decode chars", dst[0] == 0x8C6C && dst[1] == 'a' && dst[2] == 0xFFFD);
	Expect("decode astral", res.astral == 1 && res.invalid == 0);
#ifdef _WIN32
	Expect("wchar_t is 16-bit on Windows", sizeof(wchar_t) == sizeof(uint16_t));
#endif

	Expect("break cjk", hpl_cjk_break_allowed(0x4F60, 0x597D) == 1);     // 你好
	Expect("no break before ，", hpl_cjk_break_allowed(0x597D, 0xFF0C) == 0);
	Expect("is cjk", hpl_cjk_is_cjk(0x8C6C) == 1 && hpl_cjk_is_cjk('a') == 0);

	if(gFailures == 0) std::printf("test_cjk_ffi: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
