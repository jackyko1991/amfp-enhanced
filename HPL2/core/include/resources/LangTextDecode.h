/*
 * AMFP-2026: decoding of a .lang <Entry> text into the engine's 16-bit wide string.
 * Moved out of LanguageFile.cpp so it can be unit tested (tests/cpp/test_lang_text_decode.cpp).
 *
 * Commands: [br] -> '\n', [uNNNN] -> that code unit. Other bytes are UTF-8.
 * abNativeUtf8=false keeps the stock decoder, which only understands 2-byte UTF-8.
 * abNativeUtf8=true decodes 1-4 byte UTF-8 through hpl-cjk-text (BMP only; astral code
 * points and malformed bytes become U+FFFD).
 */
#ifndef HPL_LANG_TEXT_DECODE_H
#define HPL_LANG_TEXT_DECODE_H

#include <cstdlib>
#include <string>
#include <vector>
#include "../../../../crates/hpl-cjk-text/include/hpl_cjk_text.h"

namespace hpl {

/** Appends asText[aStart, aEnd) (non-ASCII bytes) decoded by hpl-cjk-text. */
inline void LangAppendUtf8(const std::string& asText, size_t aStart, size_t aEnd, std::wstring& aOut)
{
	uint32_t lLen = (uint32_t)(aEnd - aStart);
	std::vector<uint16_t> vBuf(lLen > 0 ? lLen : 1);
	HplCjkDecodeResult res;
	int32_t rc = hpl_cjk_decode_utf8((const uint8_t*)asText.data() + aStart, lLen, &vBuf[0], lLen, &res);
	if(rc != HPL_CJK_OK) { aOut += (wchar_t)0xFFFD; return; }
	for(uint32_t i = 0; i < res.len; ++i) aOut += (wchar_t)vBuf[i];
}

inline std::wstring LangDecodeText(const std::string& sString, bool abNativeUtf8)
{
	std::wstring wsText;
	for(size_t i=0; i< sString.length(); ++i)
	{
		unsigned char c = sString[i];
		if(c=='[')
		{
			// Stock command parsing, unchanged.
			bool bFoundCommand = true;
			std::string sCommand = "";
			int lCount =1;

			while(sString[i+lCount] != ']' && i+lCount<sString.length() && lCount < 16)
			{
				sCommand += sString[i+lCount];
				lCount++;
			}

			if(sCommand=="br")
			{
				wsText += L'\n';
			}
			else if(sCommand[0]=='u')
			{
				int lNum = std::atoi(sCommand.substr(1).c_str());
				wsText += (wchar_t)lNum;
			}
			else
			{
				bFoundCommand = false;
			}

			if(bFoundCommand)
				i += lCount;
			else
				wsText += sString[i];
		}
		else if(c >= 128 && abNativeUtf8)
		{
			// A UTF-8 multi-byte sequence never contains a byte < 128, so decode the whole
			// non-ASCII run at once.
			size_t lEnd = i;
			while(lEnd < sString.length() && (unsigned char)sString[lEnd] >= 128) ++lEnd;
			LangAppendUtf8(sString, i, lEnd, wsText);
			i = lEnd - 1;
		}
		else if(c >= 128)
		{
			// Stock: 2-byte UTF-8 only.
			unsigned char c2 = sString[i+1];

			int lNum = c & 0x1f; // c AND 0001 1111
			lNum = lNum << 6;
			lNum = lNum | (c2 & 0x3f);// c AND 0011 1111

			wsText += (wchar_t)lNum;
			++i;
		}
		else
		{
			wsText += c;
		}
	}
	return wsText;
}

}

#endif
