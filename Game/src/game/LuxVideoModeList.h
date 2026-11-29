/*
 * AMFP-2026: de-duplication of the options-menu resolution list, as a template so it can be
 * unit tested without the engine (tests/cpp/test_video_mode_list.cpp).
 * T needs mlDisplay, mvScreenSize (with ==) and mlRefreshRate.
 */
#ifndef LUX_VIDEO_MODE_LIST_H
#define LUX_VIDEO_MODE_LIST_H

#include <vector>

/**
 * Collapses runs of adjacent modes with the same size into one entry with the highest
 * refresh rate. The input is expected sorted so equal modes are adjacent.
 */
template<class T>
void LuxDedupVideoModes(std::vector<T> &avModes)
{
	// Stock code (LuxMainMenu_Options.cpp) read [i] instead of [j] for the refresh rate and
	// ignored the display, merging equal sizes on adjacent monitors.
	std::vector<T> vOut;
	vOut.reserve(avModes.size());
	for(size_t i=0;i<avModes.size();++i)
	{
		const T &mode = avModes[i];
		if(!vOut.empty() && vOut.back().mlDisplay == mode.mlDisplay &&
			vOut.back().mvScreenSize == mode.mvScreenSize)
		{
			if(mode.mlRefreshRate > vOut.back().mlRefreshRate)
				vOut.back().mlRefreshRate = mode.mlRefreshRate;
		}
		else
		{
			vOut.push_back(mode);
		}
	}
	avModes.swap(vOut);
}

#endif
