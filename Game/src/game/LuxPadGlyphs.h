/*
 * AMFP-2026: a gamepad glyph shown on a button only while the pad is in use (last input,
 * cLuxInputHandler::IsGamepadMode). The texture is created once and toggled, never leaked.
 */
#ifndef LUX_PAD_GLYPHS_H
#define LUX_PAD_GLYPHS_H

#include "LuxBase.h"

class cLuxPadGlyph
{
public:
	cLuxPadGlyph() : mpButton(NULL), mpGfx(NULL) {}

	void Init(cGuiSet* apSet, cWidgetButton* apButton, const tString& asIcon)
	{
		mpButton = apButton;
		mpGfx = apSet->GetGui()->CreateGfxTexture(asIcon, eGuiMaterial_Alpha, eTextureType_2D, cColor(1,1), false);
	}

	void Update(bool abGamepad)
	{
		if(mpButton == NULL || mpGfx == NULL) return;
		if(abGamepad)
		{
			if(mpButton->GetImage() != mpGfx) { mpButton->SetImage(mpGfx, false); mpButton->SetImageAtLeft(true); }
		}
		else if(mpButton->GetImage() == mpGfx) mpButton->SetImage(NULL, false);
	}

private:
	cWidgetButton* mpButton;
	cGuiGfxElement* mpGfx;
};

#endif
