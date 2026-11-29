// Unit tests for the bottom-right context controls table. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxContextControls.h"
#include <cstdio>
#include <cstring>
#include <string>

static int gFailures = 0;

static std::string Prompts(int alState, int alFocus)
{
	cLuxCtxPrompt v[kLuxCtxMaxPrompts];
	int n = LuxContextPrompts(alState, alFocus, v, kLuxCtxMaxPrompts);
	std::string s;
	for(int i = 0; i < n; ++i)
	{
		if(i) s += " ";
		s += LuxCtxActionName(v[i].mlAction);
		s += "=";
		s += v[i].msLabel;
	}
	return s;
}

static void Expect(const char* name, const std::string& got, const char* expected)
{
	if(got != expected)
	{
		std::printf("FAIL %s:\n  got      %s\n  expected %s\n", name, got.c_str(), expected);
		++gFailures;
	}
}

int main()
{
	// Nothing to interact with: the HUD stays empty (user decision: show buttons only when
	// something can be interacted with).
	Expect("idle", Prompts(eLuxCtxState_Normal, kLuxCtxNoFocus), "");
	// Looking at something: one label for every interactable thing (user decision: 互動 everywhere).
	Expect("grab", Prompts(eLuxCtxState_Normal, eLuxCtxFocus_Grab), "Interact=CtxInteract");
	Expect("note", Prompts(eLuxCtxState_Normal, eLuxCtxFocus_Note), "Interact=CtxInteract");
	Expect("door", Prompts(eLuxCtxState_Normal, eLuxCtxFocus_LevelDoor), "Interact=CtxInteract");
	Expect("pick", Prompts(eLuxCtxState_Normal, eLuxCtxFocus_Pick), "Interact=CtxInteract");
	Expect("ladder focus", Prompts(eLuxCtxState_Normal, eLuxCtxFocus_Ladder), "Interact=CtxInteract");
	Expect("push focus", Prompts(eLuxCtxState_Normal, eLuxCtxFocus_Push), "Interact=CtxInteract");
	Expect("default focus", Prompts(eLuxCtxState_Normal, eLuxCtxFocus_Default), "Interact=CtxInteract");
	Expect("phone", Prompts(eLuxCtxState_Normal, eLuxCtxFocus_PhoneBox), "Interact=CtxInteract");
	Expect("lantern in hand", Prompts(eLuxCtxState_HandObject, kLuxCtxNoFocus), "");

	// Interaction states: how to operate the thing, no shortcuts (keep the HUD short).
	Expect("carrying", Prompts(eLuxCtxState_InteractGrab, kLuxCtxNoFocus),
		   "Interact=CtxHoldToCarry Attack=CtxThrow Rotate=CtxRotate");
	Expect("pushing", Prompts(eLuxCtxState_InteractPush, kLuxCtxNoFocus), "Forward=CtxPush Interact=CtxLetGo");
	Expect("door swing", Prompts(eLuxCtxState_InteractSwingDoor, kLuxCtxNoFocus), "Interact=CtxHoldAndMove");
	Expect("lever", Prompts(eLuxCtxState_InteractLever, kLuxCtxNoFocus), "Interact=CtxHoldAndMove");
	Expect("wheel", Prompts(eLuxCtxState_InteractWheel, kLuxCtxNoFocus), "Interact=CtxHoldAndMove");
	Expect("slide", Prompts(eLuxCtxState_InteractSlide, kLuxCtxNoFocus), "Interact=CtxHoldAndMove");
	Expect("ladder", Prompts(eLuxCtxState_Ladder, kLuxCtxNoFocus), "Forward=CtxClimbUp Backward=CtxClimbDown");
	Expect("use item", Prompts(eLuxCtxState_UseItem, kLuxCtxNoFocus), "Interact=CtxUseItem");

	// Robustness: unknown values and a tiny output buffer.
	Expect("unknown state", Prompts(99, kLuxCtxNoFocus), "");
	Expect("unknown focus", Prompts(eLuxCtxState_Normal, 99), "");
	cLuxCtxPrompt one[1];
	if(LuxContextPrompts(eLuxCtxState_InteractGrab, kLuxCtxNoFocus, one, 1) != 1) { std::printf("FAIL capacity\n"); ++gFailures; }

	if(gFailures == 0) std::printf("test_context_controls: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
