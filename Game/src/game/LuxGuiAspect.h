/*
 * AMFP-2026: GUI virtual-size aspect calculation, kept free of engine types so it can be
 * unit tested on its own (tests/cpp/test_gui_aspect.cpp).
 *
 * The GUI is authored for a 4:3 virtual canvas (e.g. 800x600). On a wider screen the canvas
 * is widened so one virtual unit stays square, and the original 4:3 area is centred.
 */
#ifndef LUX_GUI_ASPECT_H
#define LUX_GUI_ASPECT_H

struct cLuxGuiAspectResult
{
	float mfSizeX, mfSizeY;     // size of the whole screen in virtual units
	float mfOffsetX, mfOffsetY; // where the authored canvas starts
};

/**
 * abFixAspect=false reproduces the stock exe exactly (the extra width is scaled by the
 * virtual WIDTH, so everything is about 7.7% too narrow at 16:9).
 */
inline cLuxGuiAspectResult LuxCalcGuiAspect(float afVirtualX, float afVirtualY,
											float afScreenX, float afScreenY, bool abFixAspect)
{
	cLuxGuiAspectResult res;
	float fWantedRatio = afVirtualX / afVirtualY;
	float fScreenRatio = afScreenX / afScreenY;

	if(fScreenRatio >= (4.0f / 3.0f)-0.001f)
	{
		//The "left overs" on both sides. Stock scaled by the virtual width; the correct
		//extra width is virtualY * screenRatio - virtualX = virtualY * (ratio difference).
		float fBase = abFixAspect ? afVirtualY : afVirtualX;
		float fAddX = fBase * (fScreenRatio-fWantedRatio);
		res.mfSizeX = afVirtualX + fAddX;
		res.mfSizeY = afVirtualY;
		res.mfOffsetX = fAddX*0.5f;
		res.mfOffsetY = 0;
	}
	else
	{
		res.mfSizeX = afVirtualX;
		res.mfSizeY = afVirtualY;
		res.mfOffsetX = 0;
		res.mfOffsetY = 0;
	}
	return res;
}

#endif
