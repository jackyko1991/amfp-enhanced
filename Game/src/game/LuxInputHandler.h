/*
 * Copyright © 2011-2020 Frictional Games
 * 
 * This file is part of Amnesia: A Machine For Pigs.
 * 
 * Amnesia: A Machine For Pigs is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version. 

 * Amnesia: A Machine For Pigs is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with Amnesia: A Machine For Pigs.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef LUX_INPUT_HANDLER_H
#define LUX_INPUT_HANDLER_H

//----------------------------------------------

#include "LuxBase.h"
#include "LuxStorySkip.h"
#include "LuxPadLayout.h"
#include "LuxPadLook.h"
#include "LuxTypes.h"

//----------------------------------------------

class cLuxAction
{	
public:
	cLuxAction() : msName(""){}
	cLuxAction(const tString& asName, 
			   int alId, 
			   bool abConfigurable, 
			   eLuxActionCategory aCat) : msName(asName), mlId(alId), mbConfigurable(abConfigurable), mCat(aCat){}

	tString msName;
	int mlId;
	bool mbConfigurable;
	eLuxActionCategory mCat;
};

typedef std::vector<cLuxAction*> tLuxActionVec;
typedef tLuxActionVec::iterator tLuxActionVecIt;

//----------------------------------------------

class cLuxInput
{
public:
	cLuxInput() : msInputType(""){}
	cLuxInput(const tString& asInputType, int alValue, int alActionId) : 
				msInputType(asInputType), mlValue(alValue), mlActionId(alActionId){}

	
    tString msInputType;
	int mlValue;
	int mlActionId;
};

typedef std::vector<cLuxInput*> tLuxInputVec;
typedef tLuxInputVec::iterator	tLuxInputVecIt;

//----------------------------------------------

class cLuxPlayer;

//----------------------------------------------


class cLuxInputHandler : public iLuxUpdateable
{
public:	
	cLuxInputHandler();
	~cLuxInputHandler();

	void LoadUserConfig();
	void SaveUserConfig();
	
	void OnStart();
	void Update(float afTimeStep);
	void Reset();
	void OnPostRender(float afFrameTime);

	tWString GetInputName(const tString& asActionName);
	cLuxStorySkip* GetStorySkip() { return &mStorySkip; } // AMFP-2026
	void DevPressExit() { mbDevPressExit = true; } // AMFP-2026: dev bridge
	bool IsGamepadMode() { return mbGamepadMode; } // AMFP-2026: last input was the pad (LuxInputMode.h)

	void ChangeState(eLuxInputState aState);
	eLuxInputState GetState(){ return mState; }

	bool GetInvertMouse(){ return mbInvertMouse;}
	void SetInvertMouse(bool abX) { mbInvertMouse = abX; }

	bool GetSmoothMouse() { return mbSmoothMouse; }
	void SetSmoothMouse(bool abX) { mbSmoothMouse = abX; }

	float GetMouseSensitivity() { return mfMouseSensitivity; }
	void SetMouseSensitivity(float afX);

#ifdef USE_GAMEPAD
	bool GetInvertGamepadLook() { return mbGamepadLookInvert; }
	void SetInvertGamepadLook(bool abX) { mbGamepadLookInvert = abX; }

	float GetGamepadLookSensitivity() { return mfGamepadLookSensitivity; }
	void SetGamepadLookSensitivity(float afX);

	// AMFP-2026: layouts (LuxPadLayout.h) and look response (LuxPadLook.h)
	int GetPadLayout() { return mlPadLayout; }
	void SetPadLayout(int alLayout);
	bool GetPadLookAccel() { return mbPadLookAccel; }
	void SetPadLookAccel(bool abX) { mbPadLookAccel = abX; }
	float GetGamepadLookSensitivityY() { return mfGamepadLookSensitivityY; }
	void SetGamepadLookSensitivityY(float afX) { mfGamepadLookSensitivityY = afX; }
	float GetPadDeadZone() { return mfPadDeadZone; }
	void SetPadDeadZone(float afX);

	iGamepad* GetGamepad() { return mpPad; }
#endif

	cLuxAction*   GetActionByName(const tString& asName);
	cLuxAction*	  GetActionById(int alId);
	tLuxActionVec GetActionsByCategory(eLuxActionCategory aCat);

	tLuxInputVec GetDefaultInputsByActionId(int alId);

	void FadeEventSensitityModifierTo(float afTime, float afGoalSensitivity);
	void UpdateEventSensitityModifier(float afTimeStep);

	void ResetSmoothMousePos();
	cVector2f GetSmoothMousePos(const cVector2f& avRelPosMouse);
	cVector2f GetSluggishMousePos(const cVector2f& avRelPosMouse);
	
#ifdef USE_GAMEPAD
	bool IsGamepadPresent();

	void AppDeviceWasPlugged();
	void AppDeviceWasRemoved();
#endif

private:
	cLuxStorySkip mStorySkip; // AMFP-2026
	bool mbPrevPadB;
	bool mbDevPressExit;
	bool mbSkipMuted;
	bool mbGamepadMode;
	bool mbPrevLoadAnyKey; // AMFP-2026: load screen continue (fresh presses only)
	void UpdateInputMode();
	int mlPadLayout;
	bool mbPadLookAccel;
	float mfGamepadLookSensitivityY;
	float mfPadDeadZone;
	cLuxPadLookBoost mLookBoost;
	cLuxSprintToggle mSprint;
	bool mbPrevL3;
	void LoadKeyBindings();
	void ApplyPadLayoutToKeyConfig(int alLayout);
	void AddPadLayoutAliases();
	void AddGamepadButtonOnce(int alAction, eGamepadButton aButton); // AMFP-2026
	void BackupUserKeys();
	static const int kLuxSkipVolumeId = 40; // global volume slot, clear of eLuxGlobalVolumeType

	void UpdateGlobalInput();
	bool UpdateGamepadUIInput();
	
	void UpdateGameInput();
	void UpdateGamePlayerInput();
	void UpdateGameMessageInput();
	void UpdateGameEffectInput();
	
	void UpdatePreMenuInput();
	void UpdateMainMenuInput();
	void UpdateInventoryInput();
	void UpdateJournalInput();
	void UpdateDebugInput();
	void UpdateCreditsInput();
	void UpdateDemoEndInput();
	void UpdateLoadScreenInput();

	bool CurrentStateSendsInputToGui();

	void CreateActions();

	void CreateSubAction(cAction *apAction,const tStringVec& avType, int alValue);

	tStringVec GetInputValueStrings(const tString& asX);

	bool CreateSubActionFromInputString(cAction* apAction, const tString& asInputString);

	bool ShowMouseOnMouseInput();

#ifdef USE_GAMEPAD
	void SetUpGamepad();
#endif

	cGraphics *mpGraphics;
	cInput *mpInput;

	cLuxPlayer *mpPlayer;

	eLuxInputState mState;

	bool mbSmoothMouse;
	bool mbInvertMouse;

	double mfMouseActiveAt;

	float mfMouseSensitivity;

	int mlMaxSmoothMousePos;
	float mfPrevSmoothMousePosMul;
	tVector2fList mlstSmoothMousePos;
	float mfSensitivityDropAtMaxLevel;

	int mlMaxSluggishMousePos;
	float mfPrevSluggishMousePosMul;
	tVector2fList mlstSluggishMousePos;

	cVector2l mvLastAbsMousePos;

	float mfEventSensitivityModifier;
	float mfEventSensitivityModifierGoal;
	float mfEventSensitivityModifierSpeed;

	float mfPointerSpeed;

#ifdef USE_GAMEPAD
	float mfGamepadWalkSensitivity;
	float mfGamepadLookSensitivity;
	bool mbGamepadLookInvert;
	iGamepad* mpPad;
	bool mbGamepadUIInput;
#endif
};

//----------------------------------------------


#endif // LUX_INPUT_HANDLER_H
