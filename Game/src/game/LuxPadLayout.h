/*
 * AMFP-2026: Classic / Modern gamepad layouts (Input tab). A layout sets the gamepad input of
 * each listed action in the profile's user_keys.cfg; keyboard / mouse bindings are kept.
 * Pure data and string logic, unit tested in tests/cpp/test_pad_layout.cpp.
 *
 * Modern (user approved): RT interact, LT lean, RB throw, Y journal, L3 sprint toggle,
 * plus aliases added at load (not saved): View journal, D-pad up lantern.
 */
#ifndef LUX_PAD_LAYOUT_H
#define LUX_PAD_LAYOUT_H

#include <cstring>
#include <string>

enum eLuxPadLayout
{
	eLuxPadLayout_Classic,
	eLuxPadLayout_Modern,
	eLuxPadLayout_LastEnum
};

struct cLuxPadBinding
{
	const char* msAction; // action name in user_keys.cfg
	const char* msInput;  // "" = no gamepad input
};

// Windows reads the pad in the SDL1 order (HPL2 GamepadSDL2.cpp remap): buttons by number,
// D-pad as hat 0, both triggers on axis 2 (LT positive, RT negative). Named strings such as
// "Button RightShoulder" are not parsed there, so layouts write these.
#define LUX_PAD_A      "GamepadButton.Button 0"
#define LUX_PAD_B      "GamepadButton.Button 1"
#define LUX_PAD_X      "GamepadButton.Button 2"
#define LUX_PAD_Y      "GamepadButton.Button 3"
#define LUX_PAD_LB     "GamepadButton.Button 4"
#define LUX_PAD_RB     "GamepadButton.Button 5"
#define LUX_PAD_VIEW   "GamepadButton.Button 6"
#define LUX_PAD_L3     "GamepadButton.Button 8"
#define LUX_PAD_R3     "GamepadButton.Button 9"
#define LUX_PAD_LEFT   "GamepadHat.Hat 0.Left"
#define LUX_PAD_RIGHT  "GamepadHat.Hat 0.Right"
#define LUX_PAD_LT     "GamepadAxis.Axis 2.Positive"
#define LUX_PAD_RT     "GamepadAxis.Axis 2.Negative"

#define LUX_PAD_MOVE 	{ "Forward", "GamepadAxis.Axis 1.Negative" }, { "Backward", "GamepadAxis.Axis 1.Positive" }, 	{ "Right", "GamepadAxis.Axis 0.Positive" },   { "Left", "GamepadAxis.Axis 0.Negative" }

static const cLuxPadBinding gvLuxPadClassic[] = {
	LUX_PAD_MOVE,
	{ "Jump", LUX_PAD_A },        { "Crouch", LUX_PAD_B },
	{ "Lantern", LUX_PAD_X },     { "Journal", LUX_PAD_Y },
	{ "Interact", LUX_PAD_RB },   { "Attack", LUX_PAD_LB },
	{ "Run", LUX_PAD_LT },        { "Lean", LUX_PAD_RT },
	{ "Rotate", LUX_PAD_R3 },
	{ "QuestLog", LUX_PAD_RIGHT }, { "RecentText", LUX_PAD_LEFT },
	{ "Inventory", "" }, // AMFP has no inventory screen; stock bound it to B with Crouch
};

static const cLuxPadBinding gvLuxPadModern[] = {
	LUX_PAD_MOVE,
	{ "Jump", LUX_PAD_A },        { "Crouch", LUX_PAD_B },
	{ "Lantern", LUX_PAD_X },     { "Journal", LUX_PAD_Y },
	{ "Interact", LUX_PAD_RT },   { "Attack", LUX_PAD_RB },
	{ "Run", "" },                { "Lean", LUX_PAD_LT },   // sprint: L3 click (LuxPadLayoutSprintToggle)
	{ "Rotate", LUX_PAD_R3 },
	{ "QuestLog", LUX_PAD_RIGHT }, { "RecentText", LUX_PAD_LEFT },
	{ "Inventory", "" },
};

#undef LUX_PAD_MOVE

/** Bumped when a layout changes, so profiles on that layout get it again once.
 *  2: Modern journal moved from View to Y (View stays, as an alias). */
static const int kLuxPadLayoutRevision = 2;

inline int LuxPadLayoutCount(int alLayout)
{
	return alLayout == eLuxPadLayout_Modern ? (int)(sizeof(gvLuxPadModern) / sizeof(gvLuxPadModern[0]))
	                                        : (int)(sizeof(gvLuxPadClassic) / sizeof(gvLuxPadClassic[0]));
}

inline const cLuxPadBinding& LuxPadLayoutAt(int alLayout, int alIdx)
{
	return alLayout == eLuxPadLayout_Modern ? gvLuxPadModern[alIdx] : gvLuxPadClassic[alIdx];
}

/** The layout's gamepad input for an action, "" for none, NULL if the layout leaves it alone. */
inline const char* LuxPadLayoutInput(int alLayout, const char* asAction)
{
	for(int i = 0; i < LuxPadLayoutCount(alLayout); ++i)
		if(std::strcmp(LuxPadLayoutAt(alLayout, i).msAction, asAction) == 0) return LuxPadLayoutAt(alLayout, i).msInput;
	return NULL;
}

/** Modern sprints with an L3 click instead of holding a trigger. */
inline bool LuxPadLayoutSprintToggle(int alLayout) { return alLayout == eLuxPadLayout_Modern; }

/** New Primary / Secondary for an action: its non-gamepad inputs first, then asPad (if any). */
inline void LuxMergePadInput(const std::string& asPrimary, const std::string& asSecondary, const std::string& asPad,
							 std::string& asOutPrimary, std::string& asOutSecondary)
{
	std::string vSlots[3];
	int n = 0;
	const std::string* vIn[2] = { &asPrimary, &asSecondary };
	for(int i = 0; i < 2; ++i)
		if(vIn[i]->empty() == false && vIn[i]->compare(0, 7, "Gamepad") != 0) vSlots[n++] = *vIn[i];
	if(asPad.empty() == false) vSlots[n++] = asPad;
	asOutPrimary = vSlots[0];
	asOutSecondary = vSlots[1];
}

/** L3 sprint: a click toggles it; it ends once you have moved and then stopped. */
class cLuxSprintToggle
{
public:
	cLuxSprintToggle() : mbOn(false), mbMoved(false) {}
	void Update(bool abClicked, float afMoveAmount)
	{
		bool bMoving = afMoveAmount > 0.2f;
		if(abClicked) { mbOn = !mbOn; mbMoved = bMoving; return; }
		if(mbOn == false) return;
		if(bMoving) mbMoved = true;
		else if(mbMoved) mbOn = false;
	}
	bool IsOn() const { return mbOn; }
	void Reset() { mbOn = mbMoved = false; }
private:
	bool mbOn, mbMoved;
};

#endif
