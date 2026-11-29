/*
 * AMFP-2026: gamepad control of the profile window (the stock window was mouse-only in
 * practice). Pure mapping, unit tested in tests/cpp/test_profile_pad.cpp. The flag values
 * mirror hpl::eUIButton (checked by static_asserts in LuxMainMenu_Profile.cpp).
 */
#ifndef LUX_PROFILE_PAD_H
#define LUX_PROFILE_PAD_H

static const int kLuxUIPrimary = 1 << 0;   // A
static const int kLuxUISecondary = 1 << 1; // B
static const int kLuxUIPrevPage = 1 << 2;  // LB / LT
static const int kLuxUINextPage = 1 << 3;  // RB / RT
static const int kLuxUIDelete = 1 << 5;    // X
static const int kLuxUIClear = 1 << 6;     // Y

enum eLuxProfilePad
{
	eLuxProfilePad_None,
	eLuxProfilePad_Select,
	eLuxProfilePad_Create,
	eLuxProfilePad_Delete,
	eLuxProfilePad_Back,
};

inline int LuxProfilePadAction(int alUIButton)
{
	switch(alUIButton)
	{
	case kLuxUIPrimary:   return eLuxProfilePad_Select;
	case kLuxUIClear:     return eLuxProfilePad_Create;
	case kLuxUIDelete:    return eLuxProfilePad_Delete;
	case kLuxUISecondary: return eLuxProfilePad_Back;
	default:              return eLuxProfilePad_None;
	}
}

/** Next selected row for an up (-1) / down (+1) press, clamped to the list. */
inline int LuxListStep(int alCurrent, int alCount, int alDir)
{
	if(alCount <= 0) return -1;
	if(alCurrent < 0) return 0;
	int lNext = alCurrent + (alDir < 0 ? -1 : 1);
	if(lNext < 0) lNext = 0;
	if(lNext >= alCount) lNext = alCount - 1;
	return lNext;
}

#endif
