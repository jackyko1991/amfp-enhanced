/*
 * AMFP-2026: which control prompts the bottom-right HUD shows for the player's state and the
 * entity in focus. Pure table, unit tested in tests/cpp/test_context_controls.cpp. The enums
 * mirror eLuxPlayerState / eLuxFocusCrosshair (checked by static_asserts in LuxPlayer.cpp).
 * Labels are keys in the AMFP2026 category of amfp2026_<lang>.lang.
 */
#ifndef LUX_CONTEXT_CONTROLS_H
#define LUX_CONTEXT_CONTROLS_H

enum eLuxCtxState
{
	eLuxCtxState_Normal,
	eLuxCtxState_HandObject,
	eLuxCtxState_UseItem,
	eLuxCtxState_InteractGrab,
	eLuxCtxState_InteractPush,
	eLuxCtxState_InteractSwingDoor,
	eLuxCtxState_InteractLever,
	eLuxCtxState_InteractWheel,
	eLuxCtxState_InteractSlide,
	eLuxCtxState_Ladder,
	eLuxCtxState_LastEnum
};

enum eLuxCtxFocus
{
	eLuxCtxFocus_Default,
	eLuxCtxFocus_Grab,
	eLuxCtxFocus_Push,
	eLuxCtxFocus_Ignite,
	eLuxCtxFocus_Pick,
	eLuxCtxFocus_LevelDoor,
	eLuxCtxFocus_Ladder,
	eLuxCtxFocus_VoiceOver,
	eLuxCtxFocus_PhoneBox,
	eLuxCtxFocus_Note,
	eLuxCtxFocus_LastEnum
};

static const int kLuxCtxNoFocus = -1;
static const int kLuxCtxMaxPrompts = 4;

enum eLuxCtxAction
{
	eLuxCtxAction_Interact,
	eLuxCtxAction_Attack,
	eLuxCtxAction_Rotate,
	eLuxCtxAction_Forward,
	eLuxCtxAction_Backward,
	eLuxCtxAction_QuestLog,
	eLuxCtxAction_RecentText,
	eLuxCtxAction_LastEnum
};

struct cLuxCtxPrompt
{
	int mlAction;          // eLuxCtxAction
	const char* msLabel;   // lang key
};

/** Input action name as used by cLuxInputHandler::GetInputName / user_keys.cfg. */
inline const char* LuxCtxActionName(int alAction)
{
	static const char* const vNames[eLuxCtxAction_LastEnum] = {
		"Interact", "Attack", "Rotate", "Forward", "Backward", "QuestLog", "RecentText" };
	if(alAction < 0 || alAction >= eLuxCtxAction_LastEnum) return "";
	return vNames[alAction];
}

/** What Interact does with an entity showing this focus crosshair. */
inline const char* LuxCtxFocusLabel(int alFocus)
{
	switch(alFocus)
	{
	case eLuxCtxFocus_Grab:      return "CtxGrab";
	case eLuxCtxFocus_Push:      return "CtxPush";
	case eLuxCtxFocus_Pick:      return "CtxPickUp";
	case eLuxCtxFocus_LevelDoor: return "CtxEnter";
	case eLuxCtxFocus_Ladder:    return "CtxClimb";
	case eLuxCtxFocus_Note:      return "CtxRead";
	default:                     return "CtxUse";
	}
}

/** Fills apOut (capacity alMax) and returns the number of prompts. */
inline int LuxContextPrompts(int alState, int alFocus, cLuxCtxPrompt* apOut, int alMax)
{
	cLuxCtxPrompt v[kLuxCtxMaxPrompts];
	int n = 0;
	switch(alState)
	{
	case eLuxCtxState_Normal:
	case eLuxCtxState_HandObject:
		if(alFocus >= 0 && alFocus < eLuxCtxFocus_LastEnum)
		{
			v[n].mlAction = eLuxCtxAction_Interact; v[n].msLabel = LuxCtxFocusLabel(alFocus); ++n;
		}
		v[n].mlAction = eLuxCtxAction_QuestLog;   v[n].msLabel = "CtxLatestHint"; ++n;
		v[n].mlAction = eLuxCtxAction_RecentText; v[n].msLabel = "CtxLastNote"; ++n;
		break;
	case eLuxCtxState_UseItem:
		v[n].mlAction = eLuxCtxAction_Interact; v[n].msLabel = "CtxUseItem"; ++n;
		break;
	case eLuxCtxState_InteractGrab:
		v[n].mlAction = eLuxCtxAction_Interact; v[n].msLabel = "CtxHoldToCarry"; ++n;
		v[n].mlAction = eLuxCtxAction_Attack;   v[n].msLabel = "CtxThrow"; ++n;
		v[n].mlAction = eLuxCtxAction_Rotate;   v[n].msLabel = "CtxRotate"; ++n;
		break;
	case eLuxCtxState_InteractPush:
		v[n].mlAction = eLuxCtxAction_Forward;  v[n].msLabel = "CtxPush"; ++n;
		v[n].mlAction = eLuxCtxAction_Interact; v[n].msLabel = "CtxLetGo"; ++n;
		break;
	case eLuxCtxState_InteractSwingDoor:
	case eLuxCtxState_InteractLever:
	case eLuxCtxState_InteractWheel:
	case eLuxCtxState_InteractSlide:
		v[n].mlAction = eLuxCtxAction_Interact; v[n].msLabel = "CtxHoldAndMove"; ++n;
		break;
	case eLuxCtxState_Ladder:
		v[n].mlAction = eLuxCtxAction_Forward;  v[n].msLabel = "CtxClimbUp"; ++n;
		v[n].mlAction = eLuxCtxAction_Backward; v[n].msLabel = "CtxClimbDown"; ++n;
		break;
	default:
		break;
	}
	int lCount = n < alMax ? n : alMax;
	for(int i = 0; i < lCount; ++i) apOut[i] = v[i];
	return lCount;
}

#endif
