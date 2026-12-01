/*
 * AMFP-2026: menu size on high-resolution screens. The main and pause menu windows (Options,
 * Load game, Profiles, pop-ups) are authored in screen pixels for the 1024x768-era screens the
 * engine targeted, so they shrank as screens grew: a third of a 1080p screen, a quarter of a
 * Retina panel. The menu GUI set gets a virtual canvas of screen / k, k = height / 768 (never
 * below 1): windows keep their 768p proportions at any resolution, items placed by relative
 * size stay put. Main config [Graphics] FixMenuScale="false" restores the stock pixel sizes.
 * Pure, unit tested in tests/cpp/test_menu_scale.cpp.
 */
#ifndef LUX_MENU_SCALE_H
#define LUX_MENU_SCALE_H

static const float kLuxMenuReferenceHeight = 768.0f;

/** Screen pixels per menu unit (1 = stock). */
inline float LuxMenuScale(float afScreenHeight, bool abFix)
{
	if(!abFix || !(afScreenHeight > kLuxMenuReferenceHeight)) return 1.0f;
	return afScreenHeight / kLuxMenuReferenceHeight;
}

/** The menu's virtual canvas for a screen size. */
inline void LuxMenuVirtualSize(float afScreenW, float afScreenH, bool abFix, float& afOutW, float& afOutH)
{
	float k = LuxMenuScale(afScreenH, abFix);
	afOutW = afScreenW / k;
	afOutH = afScreenH / k;
}

#endif
