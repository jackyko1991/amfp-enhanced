// AMFP-2026: see LuxKeywordText.h
#include "LuxKeywordText.h"
#include "LuxKeywords.h"
#include "LuxPlayer.h"

bool LuxKeywordsActive()
{
	return gpBase->mpPlayer && gpBase->mpPlayer->ShowKeywords();
}

static const std::vector<std::wstring>& Keywords()
{
	// The list is translated (AMFP2026/Keywords); parse again only when the language changes.
	static tWString sRaw;
	static std::vector<std::wstring> vWords;
	tWString sNow = kTranslate("AMFP2026", "Keywords");
	if(sNow != sRaw) { sRaw = sNow; vWords = LuxParseKeywords(sNow); }
	return vWords;
}

void LuxDrawTextRow(cGuiSet *apSet, iFontData *apFont, const cVector3f& avPos, const cVector2f& avSize,
					const cColor& aColor, const tWString& asRow, eFontAlign aAlign)
{
	std::vector<cLuxTextSpan> vSpans;
	if(LuxKeywordsActive()) vSpans = LuxKeywordSpans(asRow, Keywords());
	bool bAny = false;
	for(size_t i = 0; i < vSpans.size(); ++i) bAny = bAny || vSpans[i].mbKeyword;
	if(bAny == false)
	{
		apSet->DrawFont(asRow, apFont, avPos, avSize, aColor, aAlign);
		return;
	}

	// Bitmap fonts have no kerning, so the runs drawn one after another line up exactly.
	cVector3f vPos = avPos;
	float fTotal = apFont->GetLength(avSize, asRow.c_str());
	if(aAlign == eFontAlign_Center) vPos.x -= fTotal * 0.5f;
	else if(aAlign == eFontAlign_Right) vPos.x -= fTotal;
	cColor keyColor(aColor.r, aColor.g * 0.8f, aColor.b * 0.5f, aColor.a);   // warm amber
	for(size_t i = 0; i < vSpans.size(); ++i)
	{
		tWString sRun = asRow.substr(vSpans[i].mlStart, vSpans[i].mlLength);
		apSet->DrawFont(sRun, apFont, vPos, avSize, vSpans[i].mbKeyword ? keyColor : aColor, eFontAlign_Left);
		vPos.x += apFont->GetLength(avSize, sRun.c_str());
	}
}
