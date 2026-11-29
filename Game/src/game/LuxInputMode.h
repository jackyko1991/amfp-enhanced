/*
 * AMFP-2026: which input the player used last (gamepad or keyboard/mouse), so prompts and
 * dialogs show matching buttons. Unit tested in tests/cpp/test_input_mode.cpp.
 */
#ifndef LUX_INPUT_MODE_H
#define LUX_INPUT_MODE_H

inline bool LuxNextInputMode(bool abGamepadMode, bool abPadActivity, bool abKbmActivity)
{
	if(abPadActivity) return true;   // the pad wins a tie: a resting hand on the mouse jitters
	if(abKbmActivity) return false;
	return abGamepadMode;
}

/** A controller appearing (at start or plugged in) switches to gamepad mode; losing it switches back. */
inline bool LuxInputModeOnPadChange(bool abGamepadMode, bool abHadPad, bool abHasPad)
{
	if(abHasPad && !abHadPad) return true;
	if(abHadPad && !abHasPad) return false;
	return abGamepadMode;
}

/** Stick deflection beyond the dead zone counts as gamepad use. */
inline bool LuxStickActive(float afValue)
{
	return afValue > 0.5f || afValue < -0.5f;
}

#endif
