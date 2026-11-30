/*
 * AMFP-2026: draw a row of text with its clue words in a warm colour (LuxKeywords.h), when the
 * Guidance level asks for it (LuxGuidance.h). Otherwise the same single DrawFont as before.
 */
#ifndef LUX_KEYWORD_TEXT_H
#define LUX_KEYWORD_TEXT_H

#include "LuxBase.h"

/** True when clue words should be coloured right now (Guidance Full, or Normal while stuck). */
bool LuxKeywordsActive();

void LuxDrawTextRow(cGuiSet *apSet, iFontData *apFont, const cVector3f& avPos, const cVector2f& avSize,
					const cColor& aColor, const tWString& asRow, eFontAlign aAlign = eFontAlign_Left);

#endif
