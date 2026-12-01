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

#include "LuxPlayer.h"
#include "LuxKeywordText.h" // AMFP-2026
#include "LuxComfort.h"
#include "LuxComfortCam.h"
#include "LuxScriptedMotion.h" // old setting names, for migration
#include "LuxContextControls.h"
#include "input/ActionGamepadButton.h"
#include "input/ActionGamepadAxis.h"
#include "input/ActionGamepadHat.h"
#include "LuxJournal.h"
#include "LuxInputHandler.h"

// The HUD table mirrors these engine enums.
static_assert((int)eLuxPlayerState_Ladder == (int)eLuxCtxState_Ladder && (int)eLuxPlayerState_LastEnum == (int)eLuxCtxState_LastEnum, "eLuxCtxState out of sync");
static_assert((int)eLuxFocusCrosshair_Note == (int)eLuxCtxFocus_Note && (int)eLuxFocusCrosshair_LastEnum == (int)eLuxCtxFocus_LastEnum, "eLuxCtxFocus out of sync");

#include "LuxMap.h"
#include "LuxInventory.h"
#include "LuxMessageHandler.h"
#include "LuxMapHandler.h"
#include "LuxHelpFuncs.h"

#include "LuxPlayerState_Normal.h"
#include "LuxPlayerState_HandObject.h"
#include "LuxPlayerState_UseItem.h"
#include "LuxPlayerState_InteractGrab.h"
#include "LuxPlayerState_InteractPush.h"
#include "LuxPlayerState_InteractSlide.h"
#include "LuxPlayerState_InteractSwingDoor.h"
#include "LuxPlayerState_InteractLever.h"
#include "LuxPlayerState_InteractWheel.h"
#include "LuxPlayerState_Ladder.h"
#include "LuxHintHandler.h"
#include "LuxEffectHandler.h"

#include "LuxEntity.h"

#include "LuxMoveState_Normal.h"
#include "LuxMoveState_ClimbLedge.h"

#include "LuxPlayerHelpers.h"
#include "LuxPlayerHands.h"

#include "LuxAreaNodes.h"


//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxPlayer::cLuxPlayer() : iLuxUpdateable("LuxPlayer"), iLuxCollideCallbackContainer()
{
	mComfort = LuxComfortProfile(eLuxComfort_Comfort); // AMFP-2026: the default until the profile's user config loads
	mfComfortCue = 0;
	mfComfortCueGoal = 0;
	mfCameraRollMul = 1.0f;
	mfHeadSpinCueTime = 0;
	mfCamPrevPitch = 0;
	mfCamPrevYaw = 0;
	mbCamPrevValid = false;
	mfCamAngularSpeedDeg = 0;
	mbShowControlsHud = true;
	mbShowJournalToast = true;
	mlHudTextSize = eLuxHudText_Large;
	mlGuidance = -1;
	SetGuidance(eLuxGuidance_Normal);
	mfObjectiveTime = 0;
	mbObjectiveIsNudge = false;
	mpCtxKeyGfx = NULL;

	//////////////////////////////////
	// Init data pointers
	mpCharBody = NULL;

    mbUsesDragFootsteps = false;

	//////////////////////////////////
	// Create and setup camera
	mpCamera = gpBase->mpEngine->GetScene()->CreateCamera(eCameraMoveMode_Walk);

	//TODO: More setup?
	cVector2f vScreenSize = gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetScreenSizeFloat();
	mfAspect = vScreenSize.x / vScreenSize.y;
	mfFOV = cMath::ToRad(gpBase->mpGameCfg->GetFloat("Player_General","FOV", 0));
	
	mpCamera->SetFOV(mfFOV);
	mpCamera->SetAspect(mfAspect);
	mpCamera->SetFarClipPlane(gpBase->mpGameCfg->GetFloat("Player_General","FarClipPlane",0));
	mpCamera->SetNearClipPlane(gpBase->mpGameCfg->GetFloat("Player_General","NearClipPlane",0));
	mpCamera->SetPitchLimits(-cMath::ToRad(70), cMath::ToRad(70) );

	//////////////////////////////////
	// Init General properties
	mfHeadSpinDamageSpeed = gpBase->mpGameCfg->GetFloat("Player_General","HeadSpinDamageSpeed",0);
	mfHeadSpinDeacc = gpBase->mpGameCfg->GetFloat("Player_General","HeadSpinDeacc",0);

	msTerrorSound = gpBase->mpGameCfg->GetString("Player_General","TerrorSound","");

	mfTerrorIncSpeed = gpBase->mpGameCfg->GetFloat("Player_General","TerrorIncSpeed",0);
	mfTerrorDecSpeed = gpBase->mpGameCfg->GetFloat("Player_General","TerrorDecSpeed",0);

	mlMaxPrevSpeeds = gpBase->mpGameCfg->GetInt("Player_General","MaxPrevSpeedsSaved",0);

	mfAutoKillYPos = gpBase->mpGameCfg->GetFloat("Player_General","AutoKillYPos",0);

	msHeadSpinHitSound = gpBase->mpGameCfg->GetString("Player_General","HeadSpinHitSound","");

	//////////////////////////////////
	// Init body properties
	mvBodySize = gpBase->mpGameCfg->GetVector3f("Player_Body","Size",0);
	mvBodyCrouchSize = gpBase->mpGameCfg->GetVector3f("Player_Body","CrouchSize",0);
	
	mvCameraPosAdd = gpBase->mpGameCfg->GetVector3f("Player_Body","CameraPosAdd",0);

	mfDefaultMass = gpBase->mpGameCfg->GetFloat("Player_Body","Mass",0);

	miNumberOfInfectionLevels = gpBase->mpGameCfg->GetFloat("Player_Infection","NumberOfInfectionLevels",0);

	mfInfectionLevelOneSpeedMul = gpBase->mpGameCfg->GetFloat("Player_Infection","InfectionLevelOneSpeedMultiplier",0);
	mfInfectionLevelTwoSpeedMul = gpBase->mpGameCfg->GetFloat("Player_Infection","InfectionLevelTwoSpeedMultiplier",0);
	mfInfectionLevelThreeSpeedMul = gpBase->mpGameCfg->GetFloat("Player_Infection","InfectionLevelThreeSpeedMultiplier",0);
	mfInfectionLevelFourSpeedMul = gpBase->mpGameCfg->GetFloat("Player_Infection","InfectionLevelFourSpeedMultiplier",0);

	mnMaxInfectionLevelAtWhichPlayerCanRun = gpBase->mpGameCfg->GetInt("Player_Infection","MaxInfectionLevelAtWhichPlayerCanRun",0);
	//////////////////////////////////
	// Init some other variables
	mbUsePermaDeath = gpBase->mbPTestActivated;

	mbRandomEscapeFail = true;
	mlRandomEscapeFailCount = 0;
	mbBeingChased = false;

	//////////////////////////////////
	// Create states
	mvStates.resize(eLuxPlayerState_LastEnum);

	mvStates[eLuxPlayerState_Normal] = hplNew( cLuxPlayerState_Normal, (this) );
	mvStates[eLuxPlayerState_HandObject] = hplNew( cLuxPlayerState_HandObject, (this) );
	mvStates[eLuxPlayerState_UseItem] = hplNew( cLuxPlayerState_UseItem, (this) );
	mvStates[eLuxPlayerState_InteractGrab] = hplNew( cLuxPlayerState_InteractGrab, (this) );
	mvStates[eLuxPlayerState_InteractPush] = hplNew( cLuxPlayerState_InteractPush, (this) );
	mvStates[eLuxPlayerState_InteractSlide] = hplNew( cLuxPlayerState_InteractSlide, (this) );
	mvStates[eLuxPlayerState_InteractSwingDoor] = hplNew( cLuxPlayerState_InteractSwingDoor, (this) );
	mvStates[eLuxPlayerState_InteractLever] = hplNew( cLuxPlayerState_InteractLever, (this) );
	mvStates[eLuxPlayerState_InteractWheel] = hplNew( cLuxPlayerState_InteractWheel, (this) );
	mvStates[eLuxPlayerState_Ladder] = hplNew( cLuxPlayerState_Ladder, (this) );

	//////////////////////////////////
	// Create move states
	mvMoveStates.resize(eLuxMoveState_LastEnum);

	mvMoveStates[eLuxMoveState_Normal] = hplNew( cLuxMoveState_Normal, (this) );
	mvMoveStates[eLuxMoveState_ClimbLedge] = hplNew( cLuxMoveState_ClimbLedge, (this) );

	//////////////////////////////////
	// Create head pos adds
	mvHeadPosAdds.resize(eLuxHeadPosAdd_LastEnum);


	//////////////////////////////////
	// Create graphics
	mpFocusFont = NULL;
	
	//////////////////////////////////
	// Create helpers
	mpHudEffect = hplNew( cLuxPlayerHudEffect, (this) );
	mvHelpers.push_back(mpHudEffect);

	mpHelperLightLevel = hplNew( cLuxPlayerLightLevel, (this) );
	mvHelpers.push_back(mpHelperLightLevel);

	//mpHelperInDarkness = hplNew( cLuxPlayerInDarkness, (this) );
	//mvHelpers.push_back(mpHelperInDarkness);

    mpHelperIsMoving = hplNew( cLuxPlayerIsMoving, (this) );
	mvHelpers.push_back(mpHelperIsMoving);

	mpLean = hplNew( cLuxPlayerLean, (this) );
	mvHelpers.push_back(mpLean);

	mpDeath = hplNew( cLuxPlayerDeath, (this) );
	mvHelpers.push_back(mpDeath);

	mpHands = hplNew( cLuxPlayerHands, (this) );
	mvHelpers.push_back(mpHands);

	mpLantern = hplNew( cLuxPlayerLantern, (this) );
	mvHelpers.push_back(mpLantern);

	mpInfection = hplNew( cLuxPlayerInfection, (this) );
	mvHelpers.push_back(mpInfection);

	mpLookAt = hplNew( cLuxPlayerLookAt, (this) );
	mvHelpers.push_back(mpLookAt);

	mpFlashback = hplNew( cLuxPlayerFlashback, (this) );
	mvHelpers.push_back(mpFlashback);

	mpHurt = hplNew( cLuxPlayerHurt, (this) );
	mvHelpers.push_back(mpHurt);

	mpSpawnPS = hplNew( cLuxPlayerSpawnPS, (this) );
	mvHelpers.push_back(mpSpawnPS);

	mpCamDirEffects = hplNew( cLuxPlayerCamDirEffects, (this));
	mvHelpers.push_back(mpCamDirEffects);

	mpInfectionCollapse = hplNew( cLuxPlayerInfectionCollapse, (this));
	mvHelpers.push_back(mpInfectionCollapse);

	mpPlayerStamina = hplNew( cLuxPlayerStamina, (this));
	mvHelpers.push_back(mpPlayerStamina);

	mpVoiceFlashback = hplNew( cLuxPlayerVoiceFlashback, (this));
	mvHelpers.push_back(mpVoiceFlashback);

	mfVomitEffectDuration = gpBase->mpGameCfg->GetInt("Player_Infection","VomitEffectDuration",1.0);
	mfTimeSinceLastVomit = mfVomitEffectDuration + 10.0f;
}

//-----------------------------------------------------------------------

cLuxPlayer::~cLuxPlayer()
{
	DestroyCollideCallbacks();

	STLDeleteAll(mvHelpers);
	STLDeleteAll(mvStates);
	STLDeleteAll(mvMoveStates);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxPlayer::LoadFonts()
{
	tString sFontFile = gpBase->mpGameCfg->GetString("Player_General","FocusTextFont","");
	mpFocusFont = LoadFont(sFontFile);

	RunHelperLuxMessage(eLuxUpdateableMessage_LoadFonts,NULL);
}

//-----------------------------------------------------------------------

void cLuxPlayer::Reset()
{
	////////////////////////
	// Reset variables
	mbActive = true;

	mMoveState = eLuxMoveState_Normal;
	mvMoveStates[mMoveState]->OnEnterState(eLuxMoveState_LastEnum);
	
	mState = eLuxPlayerState_Normal;
	mvStates[mState]->OnEnterState(eLuxPlayerState_LastEnum);
	
	mbPressedMove = false;
	mbPressingRun = false;
	mbPressingJump = false;

	mbJumpDisabled = false;
	mbCrouchDisabled = false;

	mbIsInWater = false;
	msWaterStepSound = "";
	mfWaterSpeedMul = 1.0f;

	mvHeadSpeed =0;
	mvHeadSpinSpeed =0;

	mfInteractionMoveSpeedMul = 1.0f;

	mfLookSpeedMul = 1.0f;

	mfEventMoveSpeedMul = 1.0f;
	mfEventRunSpeedMul = 1.0f;

	mfScriptMoveSpeedMul = 1.0f;
	mfScriptRunSpeedMul = 1.0f;

	mfHurtMoveSpeedMul = 1.0f;

	mfInfectionCollapseSpeedMul = 1.0f;
	
	mfStaminaSpeedMul = 1.0f;

	mfCurrentFocusDistance = 0;
	mpEntityInFocus = NULL;
	mpBodyInFocus = NULL;

	mpCharBody = NULL;

	msCurrentPermaDeathSound = "";

	mfHealth = 100;
	mfInfection = 0;
	mlTinderboxes =0;

	mvHeadPosAddSum =0;

	mfTerror =0;

	mlCoins =0;

	mfAvgSpeed =0;
	mlstPrevSpeeds.clear();

	mlstPrevMoveDirs.clear();
	mvAvgMoveDir2D = cVector3f(0,0,1);
	mfAddMoveDirCount=100;

	msFocusText = _W("");
	msLastFocusText = _W("");
	mfFocusTextAlpha =0;

	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();
	if(mpTerrorSound && pSoundHandler->IsValid(mpTerrorSound, mlTerrorSoundID)) mpTerrorSound->Stop();
	mpTerrorSound = NULL;
	mlTerrorSoundID = -1;

	mfAspectMul = 1.0f;
	mfFOVMul = 1.0f;
	mfAspectMulGoal = 1.0f;
	mfFOVMulGoal = 1.0f;
	mfAspectMulSpeed = 0.0f;
	mfFOVMulSpeed = 0.0f;
	mfRoll=0;
	mfRollGoal=0;
	mfRollSpeedMul=0;
	mfRollMaxSpeed=0;

    mbFadingPitch = false;
    mfPitchGoal=0;
	mfPitchSpeedMul=0;
	mfPitchMaxSpeed=0;

	mfLeanRoll=0;
	mfLeanRollGoal=0;
	mfLeanRollSpeedMul=0;
	mfLeanRollMaxSpeed=0;

	mvCamAnimPos =0;
	mvCamAnimPosGoal=0;
	mfRollSpeedMul=0;
	mfRollMaxSpeed=0;

	mbNoFallDamage = false;

	mbScriptShowFocusIconAndCrossHair = true;

	for(size_t i=0; i<mvHeadPosAdds.size(); ++i)
	{
		mvHeadPosAdds[i].mbMoving = false;
		mvHeadPosAdds[i].mvAdd = 0;
	}

	DestroyCollideCallbacks();

	m_setTerrorEnemies.clear();

	////////////////////////
	//Reset camera
	mpCamera->SetRoll(0.0f);
	mpCamera->SetPitch(0.0f);
	mpCamera->SetYaw(0.0f);
	ApplyCameraFovAspect(); // AMFP-2026: base FOV and pulses as Comfort sets them (Original: stock)
	mfHeadSpinCueTime = 0;
	mbCamPrevValid = false;

	////////////////////////
	// Reset Helpers
	RunHelperMessage(eUpdateableMessage_Reset,0);

    mbUsesDragFootsteps = false;
}

//-----------------------------------------------------------------------

void cLuxPlayer::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxPlayer::Update(float afTimeStep)
{
	mJournalToast.Update(afTimeStep); // AMFP-2026: only runs while playing
	// AMFP-2026: the stuck timer counts only while the player walks around freely.
	mStuckTimer.Update(afTimeStep, LuxGuidanceNudges(mlGuidance) && mbActive && IsDead() == false && GetScriptMoveSpeedMul() > 0.3f);
	if(mStuckTimer.TakeNudge() && gpBase->mpJournal->GetHintNum() > 0) ShowObjective(true);
	if(mfObjectiveTime > 0) mfObjectiveTime -= afTimeStep;
	UpdateComfortCue(afTimeStep); // AMFP-2026
	mfTimeSinceLastVomit += afTimeStep;

	////////////////////////
	// Update current move state
	mvMoveStates[mMoveState]->Update(afTimeStep);

	////////////////////////
	// Update current state
	mvStates[mState]->Update(afTimeStep);

	////////////////////////
	// Update head
	UpdateHeadPosAdd(afTimeStep);
	UpdateHeadSpin(afTimeStep);

	//mpCamera->AddYaw(afTimeStep * kPif);
	//mpCharBody->AddYaw(afTimeStep * kPif * 0.5f);

	////////////////////////
	// Run Helper message
	RunHelperMessage(eUpdateableMessage_Update,afTimeStep);

	////////////////////////
	//Clear some variables
	mbPressedMove = false;

	////////////////////////
	//Check if too far down
	if(mpCharBody->GetPosition().y < mfAutoKillYPos) SetHealth(0);
			
	////////////////////////
	// Update misc
	CheckCollisionCallback("Player", gpBase->mpMapHandler->GetCurrentMap());
	UpdateCamera(afTimeStep);
	UpdateCameraAngularSpeed(afTimeStep); // AMFP-2026: for the dev bridge trace
	UpdateTerror(afTimeStep);
	UpdateFocusText(afTimeStep);
	UpdateAvgSpeed(afTimeStep);
	UpdateAvgMoveDir(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxPlayer::PostUpdate(float afTimeStep)
{
	////////////////////////
	// Run Helper message
	RunHelperMessage(eUpdateableMessage_PostUpdate,afTimeStep);

	////////////////////////
	// Post Update current state
	mvStates[mState]->PostUpdate(afTimeStep);
}

//-----------------------------------------------------------------------

void cLuxPlayer::OnDraw(float afFrameTime)
{
	////////////////////////
	// Draw with current move state
	mvMoveStates[mMoveState]->OnDraw(afFrameTime);

	////////////////////////
	// Draw with current state
	mvStates[mState]->OnDraw(gpBase->mpGameHudSet, afFrameTime);

	////////////////////////
	// Run Helper message
	RunHelperMessage(eUpdateableMessage_OnDraw,afFrameTime);

	////////////////////////
	// Draw player HUD
	DrawHud(afFrameTime);
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetComfort(const cLuxComfortValues& aX)
{
	mComfort = LuxComfortSanitize(aX);
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateComfortCue(float afTimeStep)
{
	// Effects report what Comfort removed during the frame; the edge darkening eases toward it.
	float fGoal = mComfort.mbEdgeCue ? mfComfortCueGoal : 0.0f;
	mfComfortCue = LuxComfortEaseCue(mfComfortCue, fGoal, afTimeStep);
	mfComfortCueGoal = 0;
}

//-----------------------------------------------------------------------

void cLuxPlayer::LoadUserConfig()
{
	mbShowCrossHair = gpBase->mpUserConfig->GetBool("Game", "ShowCrossHair", true);
	mFocusIconStyle = StringToFocusIconStyle(gpBase->mpUserConfig->GetString("Game", "FocusIconStyle", "Default"));
	mbShowControlsHud = gpBase->mpUserConfig->GetBool("Game", "ShowControlsHud", true);
	// Comfort values; profiles from before the comfort tab kept two older settings.
	{
		cConfigFile *pCfg = gpBase->mpUserConfig;
		int lProfile = eLuxComfort_Comfort;
		tString sOld = pCfg->GetString("Game", "ScriptedMotion", "");
		if(sOld != "") lProfile = LuxComfortFromOld(LuxScriptedMotionFromString(sOld.c_str()), pCfg->GetBool("Game", "ReduceHeadBob", true));
		cLuxComfortValues v = LuxComfortProfile(lProfile);
		v.mfHeadBob = pCfg->GetFloat("Comfort", "HeadBob", v.mfHeadBob);
		v.mfRoll = pCfg->GetFloat("Comfort", "Roll", v.mfRoll);
		v.mfShake = pCfg->GetFloat("Comfort", "Shake", v.mfShake);
		v.mfBlur = pCfg->GetFloat("Comfort", "Blur", v.mfBlur);
		v.mfZoom = pCfg->GetFloat("Comfort", "Zoom", v.mfZoom);
		v.mfHeadSpin = pCfg->GetFloat("Comfort", "HeadSpin", v.mfHeadSpin);
		v.mfTurnSpeed = pCfg->GetFloat("Comfort", "TurnSpeed", v.mfTurnSpeed);
		v.mfLanternSway = pCfg->GetFloat("Comfort", "LanternSway", v.mfLanternSway);
		v.mfArmLag = pCfg->GetFloat("Comfort", "ArmLag", v.mfArmLag);
		v.mfFov = pCfg->GetFloat("Comfort", "FieldOfView", v.mfFov);
		v.mbCentreDot = pCfg->GetBool("Comfort", "CentreDot", v.mbCentreDot);
		v.mbEdgeCue = pCfg->GetBool("Comfort", "EdgeCue", v.mbEdgeCue);
		v.mbSteadyView = pCfg->GetBool("Comfort", "SteadyView", v.mbSteadyView);
		SetComfort(v);
	}
	mbShowJournalToast = gpBase->mpUserConfig->GetBool("Game", "ShowJournalToast", true);
	mlHudTextSize = gpBase->mpUserConfig->GetInt("Game", "HudTextSize", eLuxHudText_Large);
	// Guidance level; profiles from before it existed kept two checkboxes.
	int lOldGuidance = LuxGuidanceFromChecks(gpBase->mpUserConfig->GetBool("Game", "ObjectiveReminder", true),
											 gpBase->mpUserConfig->GetBool("Game", "StuckNudge", true));
	SetGuidance(gpBase->mpUserConfig->GetInt("Game", "Guidance", lOldGuidance));

	RunHelperLuxMessage(eLuxUpdateableMessage_LoadUserConfig,0);
}

void cLuxPlayer::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Game", "ShowCrossHair", mbShowCrossHair);
	gpBase->mpUserConfig->SetString("Game", "FocusIconStyle", FocusIconStyleToString(mFocusIconStyle));
	gpBase->mpUserConfig->SetBool("Game", "ShowControlsHud", mbShowControlsHud);
	{
		cConfigFile *pCfg = gpBase->mpUserConfig;
		const cLuxComfortValues& v = mComfort;
		pCfg->SetInt("Comfort", "Profile", LuxComfortDetect(v)); // for reading only; the values rule
		pCfg->SetFloat("Comfort", "HeadBob", v.mfHeadBob);
		pCfg->SetFloat("Comfort", "Roll", v.mfRoll);
		pCfg->SetFloat("Comfort", "Shake", v.mfShake);
		pCfg->SetFloat("Comfort", "Blur", v.mfBlur);
		pCfg->SetFloat("Comfort", "Zoom", v.mfZoom);
		pCfg->SetFloat("Comfort", "HeadSpin", v.mfHeadSpin);
		pCfg->SetFloat("Comfort", "TurnSpeed", v.mfTurnSpeed);
		pCfg->SetFloat("Comfort", "LanternSway", v.mfLanternSway);
		pCfg->SetFloat("Comfort", "ArmLag", v.mfArmLag);
		pCfg->SetFloat("Comfort", "FieldOfView", v.mfFov);
		pCfg->SetBool("Comfort", "CentreDot", v.mbCentreDot);
		pCfg->SetBool("Comfort", "EdgeCue", v.mbEdgeCue);
		pCfg->SetBool("Comfort", "SteadyView", v.mbSteadyView);
	}
	gpBase->mpUserConfig->SetBool("Game", "ShowJournalToast", mbShowJournalToast);
	gpBase->mpUserConfig->SetInt("Game", "HudTextSize", mlHudTextSize);
	gpBase->mpUserConfig->SetInt("Game", "Guidance", mlGuidance);

	RunHelperLuxMessage(eLuxUpdateableMessage_SaveUserConfig,0);
}

//-----------------------------------------------------------------------

void cLuxPlayer::OnMapEnter(cLuxMap *apMap)
{
	mStuckTimer.OnProgress(); // AMFP-2026: a new map is progress
	////////////////////////////////
	//Init all move states 
	for(int i=0; i<eLuxMoveState_LastEnum; ++i) mvMoveStates[i]->OnMapEnter();
	

	////////////////////////////////
	//Init current move state
	mvMoveStates[mMoveState]->OnEnterState(mMoveState);

	////////////////////////////////
	//Call current state
	mvStates[mState]->OnMapEnter(apMap);

	////////////////////////
	// Run Helper message
	RunHelperLuxMessage(eLuxUpdateableMessage_OnMapEnter, apMap);
	
	////////////////////////////////
	//Reset focus text
	msFocusText = _W("");
	msLastFocusText = _W("");
	mfFocusTextAlpha =0;

	////////////////////////////////
	//Reset variables
	mbIsInWater = false;
	mpEntityInFocus = NULL;
	mpBodyInFocus = NULL;
	mlstPrevMoveDirs.clear();
	mvAvgMoveDir2D = cVector3f(0,0,1);
	mfAddMoveDirCount=100;
}

//-----------------------------------------------------------------------

void cLuxPlayer::OnMapLeave(cLuxMap *apMap)
{
	////////////////////////
	// Set default state
	ChangeState(eLuxPlayerState_Normal);
	
	////////////////////////////////
	//Call current state
	mvStates[mState]->OnMapLeave(apMap);

	////////////////////////
	// Clear collide callbacks
	DestroyCollideCallbacks();

	////////////////////////
	// Run Helper message
	RunHelperLuxMessage(eLuxUpdateableMessage_OnMapLeave, apMap);

	/////////////////////
	// Reset stuff
	m_setTerrorEnemies.clear();
	
	mfAspectMulGoal = 1.0f;
	mfAspectMul = 1.0f;
	mfFOVMulGoal = 1.0f;
	mfFOVMul = 1.0f;
	mfRollGoal=0;
	mfRoll=0;

    mbFadingPitch = false;
    mfPitchGoal=0;
	mfPitchSpeedMul=0;
	mfPitchMaxSpeed=0;

	mfLeanRoll=0;
	mfLeanRollGoal=0;
	mfLeanRollSpeedMul=0;
	mfLeanRollMaxSpeed=0;

	mpCamera->SetRoll(0.0f);
	ApplyCameraFovAspect(); // AMFP-2026
	mbCamPrevValid = false;
}

//-----------------------------------------------------------------------

void cLuxPlayer::CreateWorldEntities(cLuxMap *apMap)
{
	////////////////////////////////
	//Create and Init character body
	CreateCharacterBody(apMap->GetPhysicsWorld());
	
	////////////////////////
	// Run Helper message
	for(size_t i=0; i<mvHelpers.size(); ++i) mvHelpers[i]->CreateWorldEntities(apMap);
}

void cLuxPlayer::DestroyWorldEntities(cLuxMap *apMap)
{
	////////////////////////////////
	//Destroy character body
	if(mpCharBody)
	{
		apMap->GetPhysicsWorld()->DestroyCharacterBody(mpCharBody);
		mpCharBody = NULL;
	}

	////////////////////////
	// Run Helper message
	for(size_t i=0; i<mvHelpers.size(); ++i) mvHelpers[i]->DestroyWorldEntities(apMap);
}
//-----------------------------------------------------------------------

void cLuxPlayer::OnEnterContainer(const tString& asOldContainer)
{
	
}

void cLuxPlayer::OnLeaveContainer(const tString& asNewContainer)
{
	//Reset some variables
	mbPressingRun = false;
	mbPressingJump = false;

	//Do not be in an interaction mode 
	if(	mState == eLuxPlayerState_InteractGrab || 
		mState == eLuxPlayerState_InteractSlide ||
		mState == eLuxPlayerState_InteractPush ||
		mState == eLuxPlayerState_InteractWheel ||
		mState == eLuxPlayerState_InteractLever)
	{
		ChangeState(eLuxPlayerState_Normal);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::RenderSolid(cRendererCallbackFunctions* apFunctions)
{
	mvStates[mState]->RenderSolid(apFunctions);

	for(size_t i=0; i<mvHelpers.size(); ++i) mvHelpers[i]->RenderSolid(apFunctions);
}

void cLuxPlayer::RenderTrans(cRendererCallbackFunctions* apFunctions)
{
	mvStates[mState]->RenderTrans(apFunctions);
}


//-----------------------------------------------------------------------

void cLuxPlayer::GiveDamage(float afAmount, int alStrength, eLuxDamageType aType, bool abSpinHead, bool abLethal)
{
	if(mfHealth <=0) return;

	mfHealth -= afAmount;

	if(mState==eLuxPlayerState_Ladder) ChangeState(eLuxPlayerState_Normal);

	mpHudEffect->AddDamageSplash(aType);
	mpHudEffect->Flash(cColor(0.6f,0,0, 0.5f),eGuiMaterial_Alpha,0,0.25f);
	if(abSpinHead) SpinHead(mfHeadSpinDamageSpeed);

	if(abSpinHead) 
		gpBase->mpHelpFuncs->PlayGuiSoundData(msHeadSpinHitSound, eSoundEntryType_Gui);

	if(abLethal==false && mfHealth < 10)
	{
		mfHealth = 10;
	}
	 
	if(mfHealth <=0)
	{
		mpDeath->Start();
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::GiveInfectionDamage(float afAmount)
{
	gpBase->mpHintHandler->Add("InfectionHit", kTranslate("Hints", "InfectionHit"), 0);

	IncreaseInfection(afAmount, true);

	mpInfection->StartHit();
}

void cLuxPlayer::IncreaseInfection(float afAmount, bool abUseEffect)
{
	if(mfHealth <=0) return;

	mfInfection += afAmount;
	if(mfInfection >= 100.0f)
	{
		mfInfection = 100.0f;
		//mpInfectionCollapse->Start();
	}

	if(abUseEffect)
	{
		mpInfection->StartInfectionIncreaseEffects();
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::Move(eCharDir aDir, float afMul)
{	
	mbPressedMove = true;
	if(mvStates[mState]->OnMove(aDir, afMul))
	{
		if(mvMoveStates[mMoveState]->OnMove(aDir, afMul))
		{
			mpCharBody->Move(aDir, afMul);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::AddYaw(float afAmount)
{
	afAmount = afAmount * mfLookSpeedMul;

	if(mvStates[mState]->OnAddYaw(afAmount))
	{
		if(mvMoveStates[mMoveState]->OnAddYaw(afAmount))
		{
			//must do like this or else limits will fail!
			mpCamera->AddYaw( mpCamDirEffects->AddAndGetYawAdd(afAmount * 2.0f) );
			mpCharBody->SetYaw(mpCamera->GetYaw());
		}
	}
}

void cLuxPlayer::AddPitch(float afAmount)
{
	afAmount = afAmount * mfLookSpeedMul;

	if(mvStates[mState]->OnAddPitch(afAmount))
	{
		if(mvMoveStates[mMoveState]->OnAddPitch(afAmount))
		{
			mpCamera->AddPitch( mpCamDirEffects->AddAndGetPitchAdd(afAmount * 2.0f) );
		}
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::Lean(float afMul)
{
	mpLean->Lean(afMul);
}

//-----------------------------------------------------------------------

void cLuxPlayer::Scroll(float afAmount)
{
	mvStates[mState]->OnScroll(afAmount);
}

//-----------------------------------------------------------------------


void cLuxPlayer::DoAction(eLuxPlayerAction aAction, bool abPressed)
{
	if(mvStates[mState]->OnDoAction(aAction, abPressed))
	{
		if(aAction== eLuxPlayerAction_Lantern && abPressed)
		{
			mpLantern->SetActive(!mpLantern->IsActive(), true);
		}

	}
}

//-----------------------------------------------------------------------


void cLuxPlayer::Run(bool abPressed)
{
	mbPressingRun = abPressed;
	if(mvStates[mState]->OnRun(abPressed))
	{
		mvMoveStates[mMoveState]->OnRun(abPressed);
	}
}

void cLuxPlayer::Jump(bool abPressed)
{
	if(abPressed && (mbJumpDisabled || mpInfectionCollapse->IsActive()) ) return;

	mbPressingJump = abPressed;
	if(mvStates[mState]->OnJump(abPressed))
	{
		mvMoveStates[mMoveState]->OnJump(abPressed);
	}
}

void cLuxPlayer::Crouch(bool abPressed)
{
	if(abPressed && (mbCrouchDisabled || mpInfectionCollapse->IsActive()) ) return;

	if(mvStates[mState]->OnCrouch(abPressed))
	{
		mvMoveStates[mMoveState]->OnCrouch(abPressed);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::ChangeState(eLuxPlayerState aState)
{
	if(mState == aState) return;

	mvStates[mState]->OnLeaveState(aState);

	eLuxPlayerState prevState = mState;
	mState = aState;

	mvStates[mState]->SetPreviousState(prevState);
	mvStates[mState]->OnEnterState(prevState);
}

//-----------------------------------------------------------------------

void cLuxPlayer::ChangeMoveState(eLuxMoveState aState)
{
	if(mMoveState == aState) return;

	mvMoveStates[mMoveState]->OnLeaveState(aState);

	eLuxMoveState prevState = mMoveState;
	mMoveState = aState;

	mvMoveStates[mMoveState]->OnEnterState(prevState);
}

//-----------------------------------------------------------------------

void cLuxPlayer::MoveHeadPosAdd(eLuxHeadPosAdd aType, const cVector3f& avGoal, float afSpeed, float afSlowdownDist)
{
	mvHeadPosAdds[aType].mbMoving = true;
	mvHeadPosAdds[aType].mvMoveGoal = avGoal;
	mvHeadPosAdds[aType].mfMoveSpeed = afSpeed;
	mvHeadPosAdds[aType].mfMoveSlowDownDist = afSlowdownDist;
}

//-----------------------------------------------------------------------

void cLuxPlayer::PlaceAtStartNode(cLuxNode_PlayerStart *apNode)
{
	ChangeState(eLuxPlayerState_Normal);

	SetIsInWater(false);//Needs to rest this or else player will spalsh when walking on the ground.
	if(mpSpawnPS->IsActive())
		mpSpawnPS->RespawnAll(); //Needs to respawn all!

	mpCharBody->SetFeetPosition(apNode->GetPosition());
	mpCharBody->SetYaw(apNode->GetAngle());
	mpCamera->SetYaw(apNode->GetAngle());
	mpCamera->SetPitch(0);
	mpCharBody->Update(0.001f);
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetHeadPosAdd(eLuxHeadPosAdd aType, const cVector3f& avVector)
{
	mvHeadPosAdds[aType].mvAdd = avVector;
}

const cVector3f& cLuxPlayer::GetHeadPosAdd(eLuxHeadPosAdd aType)
{
	return mvHeadPosAdds[aType].mvAdd;
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetActive(bool abX)
{
	mbActive = abX;
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetHealth(float afX)
{
	if(mfHealth <=0 && afX <= 0) return;

	mfHealth = afX;

	if(mfHealth <=0)
	{
		mpDeath->Start();
	}
}

void cLuxPlayer::SetInfection(float afX, bool abShowEffect)
{
	mfInfection = afX;

	if (mfInfection < 0) mfInfection = 0;
	
	if ( mfInfection >= 100.0f )
	{
		mfInfection = 100.0f;
		//mpInfectionCollapse->Start();
	}

    if ( abShowEffect )
    {
        if ( afX < 0 )
        {
//		    gpBase->mpEffectHandler->GetInfectionHealFlash()->Start();
        }
        else if ( afX > 0 )
        {
            mpInfection->StartInfectionIncreaseEffects();
        }
    }
}

void cLuxPlayer::SetInfectionLevel( int aiInfectionLevel )
{
	SetInfection( GetInfectionForInfectionLevel( aiInfectionLevel ) );
}

int cLuxPlayer::GetInfectionLevel()
{
	return GetInfectionLevelForInfection( mfInfection );
}

bool cLuxPlayer::IsAtMaxInfectionLevel()
{
	return GetInfectionLevel() == miNumberOfInfectionLevels;
}

int cLuxPlayer::GetInfectionLevelForInfection( float afInfection )
{
	return afInfection < 0.001f ? 0 : 1 + (int) ( miNumberOfInfectionLevels * ( (int) ( mfInfection - 0.001f ) ) ) / 100;
}

float cLuxPlayer::GetInfectionForInfectionLevel( int aiInfectionLevel )
{
	return aiInfectionLevel == 0 ? 0.0f : ( aiInfectionLevel + 0.5f ) * 100.0f / (miNumberOfInfectionLevels + 1);
}

//-----------------------------------------------------------------------

void cLuxPlayer::AddHealth(float afX)
{
	if( (mfHealth >= 100 && afX>0) || mfHealth<0) return;
	
	mfHealth += afX;
	if(mfHealth > 100) mfHealth = 100;

	if(mfHealth <=0)
	{
		mpDeath->Start();
	}
}

void cLuxPlayer::AddInfection(float afX, bool abShowEffect)
{
	if (mfInfection <= 0 && afX<0) return;

	mfInfection += afX;

	if (mfInfection < 0) mfInfection = 0;
	
	if ( mfInfection >= 100.0f )
	{
		mfInfection = 100.0f;
		//mpInfectionCollapse->Start();
	}

	if ( afX < 0 && abShowEffect )
	{
		//gpBase->mpEffectHandler->GetInfectionHealFlash()->Start();
	}
}

void cLuxPlayer::VomitDamage()
{
	mfTimeSinceLastVomit = 0.0f;

	/*if ( GetInfectionLevel() < 3 )
	{
		SetInfectionLevel( 3 );
	}
	else*/ if ( GetInfectionLevel() < 4 )
	{
		SetInfectionLevel( 4 );
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::AddTerrorEnemy(iLuxEnemy *apEnemy)
{
	m_setTerrorEnemies.insert(apEnemy);
}

void cLuxPlayer::RemoveTerrorEnemy(iLuxEnemy *apEnemy)
{
	m_setTerrorEnemies.erase(apEnemy);
}

void cLuxPlayer::ClearTerrorEnemies()
{
	m_setTerrorEnemies.clear();
}

void cLuxPlayer::StopTerrorSound()
{
	if(mpTerrorSound && gpBase->mpEngine->GetSound()->GetSoundHandler()->IsValid(mpTerrorSound, mlTerrorSoundID))
	{
		mpTerrorSound->Stop();
		mpTerrorSound = NULL;
		mlTerrorSoundID = -1;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetFocusText(const tWString &asText)
{
	if(msFocusText == asText) return;

	msLastFocusText = msFocusText;
	msFocusText = asText;
}

//-----------------------------------------------------------------------

void cLuxPlayer::AddCoins(int alX)
{
	mlCoins += alX;
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetCurrentHandObjectDrawn(bool abX)
{
	cLuxInventory_Item *pItem = gpBase->mpInventory->GetEquippedHandItem();
	if(pItem == NULL) return;

	////////////////
	// Draw
    if(abX)
	{
		mpHands->SetActiveHandObject(pItem->GetSubType());
	}
	////////////////
	// Holster
	else
	{
		mpHands->SetActiveHandObject("");
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::FadeFOVMulTo(float afX, float afSpeed)
{
	mfFOVMulGoal = afX;
	mfFOVMulSpeed = afSpeed;
}

void cLuxPlayer::FadeAspectMulTo(float afX, float afSpeed)
{
	mfAspectMulGoal = afX;
	mfAspectMulSpeed = afSpeed;
}

void cLuxPlayer::FadeRollTo(float afX, float afSpeedMul, float afMaxSpeed)
{
	mfRollGoal = afX;
	mfRollSpeedMul = afSpeedMul;
	mfRollMaxSpeed = afMaxSpeed;
}

void cLuxPlayer::FadePitchTo(float afX, float afSpeedMul, float afMaxSpeed)
{
    float fPitchLimitMin = mpCamera->GetPitchMinLimit();
    float fPitchLimitMax = mpCamera->GetPitchMaxLimit();

    if(fPitchLimitMin!=0 || fPitchLimitMax!=0)
	{
		if(afX > fPitchLimitMax) afX = fPitchLimitMax;
		if(afX < fPitchLimitMin) afX = fPitchLimitMin;
	}

	mfPitchGoal = afX;
	mfPitchSpeedMul = afSpeedMul;
	mfPitchMaxSpeed = afMaxSpeed;
    mbFadingPitch = true;
}

void cLuxPlayer::FadeLeanRollTo(float afX, float afSpeedMul, float afMaxSpeed)
{
	mfLeanRollGoal = afX;
	mfLeanRollSpeedMul = afSpeedMul;
	mfLeanRollMaxSpeed = afMaxSpeed;
}

void cLuxPlayer::SetRoll(float afX)
{
	mfRoll = afX;
	mfRollGoal = afX;

}

//-----------------------------------------------------------------------

void cLuxPlayer::StartRandomEscapeFail()
{
	if(mbRandomEscapeFail && cMath::RandRectf(0, 1) < 0.33f)
	{
		mbRandomEscapeFail = false;
		mlRandomEscapeFailCount = 3;
	}
}

void cLuxPlayer::EndRandomEscapeFail()
{
	////////////
	// If the player did not try to press escape let it happen again
	if(mlRandomEscapeFailCount == 3)
	{
		mbRandomEscapeFail = true;
	}

	mlRandomEscapeFailCount = 0;
}


//-----------------------------------------------------------------------

eLuxFocusIconStyle cLuxPlayer::StringToFocusIconStyle(const tString& asX)
{
	tString sLowCase = cString::ToLowerCase(asX);
	
	if(sLowCase=="default")
		return eLuxFocusIconStyle_Default;
	else if(sLowCase=="simple")
		return eLuxFocusIconStyle_Simple;
	else
		Log("Error converting string to FocusIconStyle : '%s'\n", asX.c_str());

	return eLuxFocusIconStyle_Default;
}

tString cLuxPlayer::FocusIconStyleToString(eLuxFocusIconStyle aX)
{
	if(aX==eLuxFocusIconStyle_Default)
		return "Default";
	else if(aX==eLuxFocusIconStyle_Simple)
		return "Simple";

	return "Default";
}

//-----------------------------------------------------------------------


//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxPlayer::CanDrawCrossHair()
{
	if(gpBase->mpMessageHandler->IsPauseMessageActive()) return false;
	if(mbScriptShowFocusIconAndCrossHair==false) return false;
	if(mbShowCrossHair==false && mState != eLuxPlayerState_UseItem)
	{
		if(mpEntityInFocus)
		{
			if(mpEntityInFocus->CanInteract(mpBodyInFocus) && mfCurrentFocusDistance <= mpEntityInFocus->GetMaxFocusDistance()) 
				return true;
			else
				return false;
		}
		else
		{
			return false;
		}
	}
	return true;
}

//-----------------------------------------------------------------------

void cLuxPlayer::DrawHud(float afFrameTime)
{
	cVector2f vSetSize = gpBase->mvHudVirtualCenterSize;

	/////////////////////////////////////////
	// Cross hair
	if(CanDrawCrossHair())
	{
        cGuiGfxElement *pCrossGfx = mvStates[mState]->GetCrosshair();
		if(pCrossGfx)
		{
			cVector2f vGfxSize = pCrossGfx->GetImageSize();
			cVector2f vPos = (vSetSize - vGfxSize)/2.0f;
			cVector3f vFinalPos = cVector3f(vPos.x, vPos.y,1);

			if(mvStates[mState]->OnDrawCrossHair(pCrossGfx,vFinalPos, vGfxSize))
			{
				//Log("Drawcrosshair: %p\n", pCrossGfx);
				gpBase->mpGameHudSet->DrawGfx(pCrossGfx,vFinalPos,vGfxSize,cColor(1,1));
			}
		}
	}
	
	/////////////////////////////////////////
	// Focus text
	float fFocusTextY = 450;
	if(msFocusText != _W(""))
	{
		tWStringVec vRows;
		mpFocusFont->GetWordWrapRows(500, 28, 28, msFocusText,&vRows);
        
		for(size_t i=0; i<vRows.size(); ++i)
			gpBase->mpGameHudSet->DrawFont(vRows[i],mpFocusFont,cVector3f(400, fFocusTextY+i*24,1),28,cColor(1,mfFocusTextAlpha),	eFontAlign_Center);
	}
	else if(mfFocusTextAlpha >0)
	{
		tWStringVec vRows;
		mpFocusFont->GetWordWrapRows(500, 28, 28, msLastFocusText,&vRows);

		for(size_t i=0; i<vRows.size(); ++i)
			gpBase->mpGameHudSet->DrawFont(vRows[i],mpFocusFont,cVector3f(400, fFocusTextY+i*24,1),28,cColor(1,mfFocusTextAlpha),	eFontAlign_Center);
	}

	DrawContextControls();
	DrawGuidance(); // AMFP-2026
	DrawComfortHud(); // AMFP-2026: edge darkening, centre dot
	DrawStorySkip();
}

//-----------------------------------------------------------------------

void cLuxPlayer::DrawStorySkip()
{
	cLuxStorySkip *pSkip = gpBase->mpInputHandler->GetStorySkip();
	float fAlpha = pSkip->IsSkipping() ? 0.7f : pSkip->PromptAlpha();
	if(fAlpha <= 0) return;
	// Follows the HUD text size option like the objective line; the base was a little small.
	const float fScale = GetHudTextScale();
	const float fSize = 20 * fScale, fIconSize = 25 * fScale, fGap = 9 * fScale;
	float fRight = gpBase->mvHudVirtualStartPos.x + gpBase->mvHudVirtualSize.x - 18;
	float fY = gpBase->mvHudVirtualStartPos.y + gpBase->mvHudVirtualSize.y - 14 - fIconSize - 4;
	cGuiSet *pSet = gpBase->mpGameHudSet;
	if(mpCtxKeyGfx == NULL) mpCtxKeyGfx = gpBase->mpEngine->GetGui()->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Alpha);
	if(pSkip->IsSkipping())
	{
		// Cover the fast-forward: a black screen with the label in the middle.
		pSet->DrawGfx(mpCtxKeyGfx, gpBase->mvHudVirtualStartPos + cVector3f(0, 0, 19), gpBase->mvHudVirtualSize, cColor(0, 1));
		pSet->DrawFont(kTranslate("AMFP2026", "Skipping"), mpFocusFont, cVector3f(400, 290, 20), fSize, cColor(0.92f, 0.8f), eFontAlign_Center);
		return;
	}
	// [button] Press again to skip: B icon with a pad connected, otherwise an Esc keycap.
	tWString sLabel = kTranslate("AMFP2026", "SkipPrompt");
	float fLabelW = mpFocusFont->GetLength(cVector2f(fSize), sLabel.c_str());
	float fKeyWidth;
	cGuiGfxElement *pIcon = gpBase->mpInputHandler->IsGamepadMode() ? gpBase->mpHintHandler->GetGamepadButtonIcon(eGamepadButton_B) : NULL;
	if(pIcon)
	{
		cVector2f vImg = pIcon->GetImageSize();
		fKeyWidth = vImg.y > 0 ? fIconSize * vImg.x / vImg.y : fIconSize;
		pSet->DrawGfx(pIcon, cVector3f(fRight - fLabelW - fGap - fKeyWidth, fY - 2, 20), cVector2f(fKeyWidth, fIconSize), cColor(1, fAlpha));
	}
	else
	{
		tWString sKey = kTranslate("AMFP2026", "KeyEscape");
		if(sKey == _W("")) sKey = _W("Esc");
		fKeyWidth = cMath::Max(mpFocusFont->GetLength(cVector2f(fSize), sKey.c_str()) + 12, fIconSize);
		cVector3f vCap(fRight - fLabelW - fGap - fKeyWidth, fY - 2, 20);
		pSet->DrawGfx(mpCtxKeyGfx, vCap, cVector2f(fKeyWidth, fIconSize), cColor(0.85f, 0.8f, 0.7f, 0.85f * fAlpha));
		pSet->DrawGfx(mpCtxKeyGfx, vCap + cVector3f(1.5f, 1.5f, 0.05f), cVector2f(fKeyWidth - 3, fIconSize - 3), cColor(0.08f, 0.06f, 0.05f, 0.9f * fAlpha));
		pSet->DrawFont(sKey, mpFocusFont, cVector3f(vCap.x + fKeyWidth * 0.5f, fY + (fIconSize - fSize) * 0.5f - 2, 20.1f), fSize, cColor(0.95f, 0.92f, 0.85f, fAlpha), eFontAlign_Center);
	}
	pSet->DrawFont(sLabel, mpFocusFont, cVector3f(fRight, fY + (fIconSize - fSize) * 0.5f - 2, 20), fSize, cColor(0.92f, fAlpha), eFontAlign_Right);
}

//-----------------------------------------------------------------------

void cLuxPlayer::SetGuidance(int alX)
{
	if(alX < eLuxGuidance_Off || alX >= eLuxGuidance_LastEnum) alX = eLuxGuidance_Normal;
	if(alX == mlGuidance) return;
	mlGuidance = alX;
	mStuckTimer.SetTimes(kLuxStuckNudgeTime, LuxGuidanceRepeat(alX));
}

//-----------------------------------------------------------------------

void cLuxPlayer::ShowObjective(bool abNudge)
{
	if(LuxGuidanceObjective(mlGuidance) == false) return; // AMFP-2026: Guidance Off
	mfObjectiveTime = kLuxObjectiveShowTime;
	mbObjectiveIsNudge = abNudge;
}

//-----------------------------------------------------------------------

void cLuxPlayer::DrawGuidance()
{
	// AMFP-2026: the objective line, bottom left: a small header, then the latest hint's title
	// and first sentence in the game's own words (LuxGuidance.h). Fades in and out.
	if(mfObjectiveTime <= 0 || mbActive == false || IsDead()) return;
	if(gpBase->mpMessageHandler->IsPauseMessageActive()) return;
	float fShown = kLuxObjectiveShowTime - mfObjectiveTime;
	float fAlpha = cMath::Min(1.0f, cMath::Min(fShown / 0.3f, mfObjectiveTime / 1.0f));
	if(fAlpha <= 0) return;

	tWString sText;
	int lHints = gpBase->mpJournal->GetHintNum();
	if(lHints > 0)
	{
		cLuxHint *pHint = gpBase->mpJournal->GetHint(lHints - 1);
		tWString sName = kTranslate("Journal", pHint->msNameEntry);
		tWString sFirst = LuxFirstSentence(kTranslate("Journal", pHint->msTextEntry), 160);
		// A hint whose text is missing (a mod's, or a typo) showed a lone ": ".
		if(sName != _W("") && sFirst != _W("")) sText = sName + _W(": ") + sFirst;
		else sText = sName + sFirst;
	}
	if(sText == _W("")) sText = kTranslate("AMFP2026", "ObjectiveNone");
	tWString sHeader = kTranslate("AMFP2026", mbObjectiveIsNudge ? "ObjectiveNudge" : "ObjectiveHeader");

	// Left edge, lower middle (HUD 800x600 units): below the hint messages (top centre, from
	// y 40), above where subtitles reach (bottom centre, y 520-580, x 100-700), clear of the
	// crosshair (x 400) and of the prompts and journal icon (bottom right).
	const float fScale = GetHudTextScale();
	const float fSize = 21 * fScale, fHeaderSize = 16 * fScale, fRowHeight = 26 * fScale; // AMFP-2026: was 17, small in play
	float fLeft = gpBase->mvHudVirtualStartPos.x + 24;
	float fBottom = 470;
	float fWidth = cMath::Min(gpBase->mvHudVirtualSize.x * 0.35f, 300.0f - fLeft);
	tWStringVec vRows;
	mpFocusFont->GetWordWrapRows(fWidth, fRowHeight, cVector2f(fSize), sText, &vRows);
	cGuiSet *pSet = gpBase->mpGameHudSet;
	float fY = fBottom - (float)vRows.size() * fRowHeight - fHeaderSize - 6;
	// Above screen fades (like hint text), so it reads during dark scenes too.
	pSet->DrawFont(sHeader, mpFocusFont, cVector3f(fLeft, fY, 9.6f), fHeaderSize, cColor(0.85f, 0.75f, 0.55f, 0.8f * fAlpha), eFontAlign_Left);
	fY += fHeaderSize + 6;
	for(size_t i = 0; i < vRows.size(); ++i, fY += fRowHeight)
		LuxDrawTextRow(pSet, mpFocusFont, cVector3f(fLeft, fY, 9.6f), fSize, cColor(0.92f, 0.85f * fAlpha), vRows[i]);
}

//-----------------------------------------------------------------------

void cLuxPlayer::DrawContextControls()
{
	if((mbShowControlsHud==false && mbShowJournalToast==false) || mbActive==false || IsDead()) return;
	if(gpBase->mpMessageHandler->IsPauseMessageActive() || mbScriptShowFocusIconAndCrossHair==false) return;

	// Same focus test as the crosshair.
	int lFocus = kLuxCtxNoFocus;
	if(mpEntityInFocus && mpBodyInFocus && mpEntityInFocus->GetInteractionDisabled()==false &&
	   mpEntityInFocus->CanInteract(mpBodyInFocus) && mfCurrentFocusDistance <= mpEntityInFocus->GetMaxFocusDistance())
	{
		eLuxFocusCrosshair crossHair = mpEntityInFocus->GetFocusCrosshair(mpBodyInFocus, mpBodyInFocus->GetWorldPosition());
		lFocus = crossHair == eLuxFocusCrosshair_LastEnum ? (int)eLuxFocusCrosshair_Default : (int)crossHair;
	}

	// Rows top to bottom: new hint / note (fading), then what the focused thing takes.
	cLuxCtxPrompt vPrompts[kLuxCtxMaxPrompts + 2];
	float vAlpha[kLuxCtxMaxPrompts + 2];
	int lCount = 0;
	if(mbShowJournalToast)
	{
		if(mJournalToast.HintAlpha() > 0) { vPrompts[lCount].mlAction = eLuxCtxAction_QuestLog; vPrompts[lCount].msLabel = "CtxNewHint"; vAlpha[lCount++] = mJournalToast.HintAlpha(); }
		if(mJournalToast.NoteAlpha() > 0) { vPrompts[lCount].mlAction = eLuxCtxAction_RecentText; vPrompts[lCount].msLabel = "CtxNewNote"; vAlpha[lCount++] = mJournalToast.NoteAlpha(); }
	}
	const int lToastCount = lCount; // drawn above the stock "note added" icon, which shows at the same time
	if(mbShowControlsHud)
	{
		int lFocusRows = LuxContextPrompts((int)mState, lFocus, vPrompts + lCount, kLuxCtxMaxPrompts);
		for(int i = 0; i < lFocusRows; ++i) vAlpha[lCount++] = 1;
	}

	// Layout in HUD units (800x600 virtual): label, then the key as an icon or keycap.
	// Near the subtitle size (VoiceTextFontSize 18) so the hints never outshout the story; 17 read
	// too small in play, now the same as the skip prompt.
	const float fScale = GetHudTextScale(); // HUD text size option
	const float fSize = 20 * fScale, fRowHeight = 29 * fScale, fIconSize = 25 * fScale, fGap = 9 * fScale;
	float fRight = gpBase->mvHudVirtualStartPos.x + gpBase->mvHudVirtualSize.x - 18;
	float fBottom = gpBase->mvHudVirtualStartPos.y + gpBase->mvHudVirtualSize.y - 14;
	bool bGamepad = gpBase->mpInputHandler->IsGamepadPresent() && gpBase->mpInputHandler->IsGamepadMode();
	cGuiSet *pSet = gpBase->mpGameHudSet;
	if(mpCtxKeyGfx == NULL) mpCtxKeyGfx = gpBase->mpEngine->GetGui()->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Alpha);

	int lRow = 0, lToastRow = 0;
	const float fToastLift = 72; // clears the journal icon in the corner (which does not scale)
	for(int i=lCount-1; i>=0; --i)
	{
		const char* sAction = LuxCtxActionName(vPrompts[i].mlAction);

		// Gamepad: the game's own button art when a pad is connected.
		cGuiGfxElement *pIcon = NULL;
		if(bGamepad)
		{
			cAction *pAction = gpBase->mpEngine->GetInput()->GetAction(sAction);
			for(int j=0; pAction && pIcon==NULL && j<pAction->GetSubActionNum(); ++j)
			{
				iSubAction *pSub = pAction->GetSubAction(j);
				if(pSub->GetInputType() == "GamepadButton")
					pIcon = gpBase->mpHintHandler->GetGamepadButtonIcon(static_cast<cActionGamepadButton*>(pSub)->GetButton());
				else if(pSub->GetInputType() == "GamepadHat") // D-pad on Windows
					pIcon = gpBase->mpHintHandler->GetGamepadHatIcon(static_cast<cActionGamepadHat*>(pSub)->GetHatState());
				else if(pSub->GetInputType() == "GamepadAxis")
				{
					cActionGamepadAxis *pAxis = static_cast<cActionGamepadAxis*>(pSub);
					pIcon = gpBase->mpHintHandler->GetGamepadAxisIcon(pAxis->GetAxis(), pAxis->GetRange());
				}
			}
		}

		// With a pad connected, show only what the pad can do: never mix keycaps into pad prompts.
		if(bGamepad && pIcon == NULL) continue;
		float fZ = i < lToastCount ? 8.0f : 0.0f; // notifications draw above screen fades (like hint text)
		float fY = i < lToastCount ? fBottom - fToastLift - (++lToastRow) * fRowHeight : fBottom - (++lRow) * fRowHeight;

		// Modern convention: [button] label, the row's right edge on the screen corner.
		tWString sLabel = kTranslate("AMFP2026", vPrompts[i].msLabel);
		float fLabelW = mpFocusFont->GetLength(cVector2f(fSize), sLabel.c_str());
		float fKeyWidth;
		if(pIcon)
		{
			cVector2f vImg = pIcon->GetImageSize();
			fKeyWidth = vImg.y > 0 ? fIconSize * vImg.x / vImg.y : fIconSize;
			pSet->DrawGfx(pIcon, cVector3f(fRight - fLabelW - fGap - fKeyWidth, fY - 2, 1.6f + fZ), cVector2f(fKeyWidth, fIconSize), cColor(1, 0.9f * vAlpha[i]));
		}
		else
		{
			// Keyboard / mouse: key name in a keycap. Short names (e.g. mouse buttons) come
			// from amfp2026_<lang>.lang as Key<InputName>, else the engine's name is used.
			tString sInput = cString::To8Char(gpBase->mpInputHandler->GetInputName(sAction));
			tWString sKey = kTranslate("AMFP2026", "Key" + cString::ReplaceCharTo(sInput, " ", ""));
			if(sKey == _W("")) sKey = cString::To16Char(sInput);
			float fTextW = mpFocusFont->GetLength(cVector2f(fSize), sKey.c_str());
			fKeyWidth = cMath::Max(fTextW + 12, fIconSize);
			cVector3f vCap(fRight - fLabelW - fGap - fKeyWidth, fY - 2, 1.5f + fZ); // under screen fades, like the crosshair
			pSet->DrawGfx(mpCtxKeyGfx, vCap, cVector2f(fKeyWidth, fIconSize), cColor(0.85f, 0.8f, 0.7f, 0.85f * vAlpha[i]));
			pSet->DrawGfx(mpCtxKeyGfx, vCap + cVector3f(1.5f, 1.5f, 0.05f), cVector2f(fKeyWidth - 3, fIconSize - 3), cColor(0.08f, 0.06f, 0.05f, 0.9f * vAlpha[i]));
			pSet->DrawFont(sKey, mpFocusFont, cVector3f(vCap.x + fKeyWidth * 0.5f, fY + (fIconSize - fSize) * 0.5f - 2, 1.6f + fZ), fSize, cColor(0.95f, 0.92f, 0.85f, vAlpha[i]), eFontAlign_Center);
		}

		pSet->DrawFont(sLabel, mpFocusFont, cVector3f(fRight, fY + (fIconSize - fSize) * 0.5f - 2, 1.6f + fZ), fSize, cColor(0.92f, 0.85f * vAlpha[i]), eFontAlign_Right);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::RunHelperMessage(eUpdateableMessage aMessage, float afX)
{
	for(size_t i=0; i<mvHelpers.size(); ++i)
	{
		iLuxPlayerHelper *pHelper = mvHelpers[i];
		pHelper->RunMessage(aMessage, afX);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::RunHelperLuxMessage(eLuxUpdateableMessage aMessage, void *apData)
{
	for(size_t i=0; i<mvHelpers.size(); ++i)
	{
		iLuxPlayerHelper *pHelper = mvHelpers[i];
		pHelper->LuxRunMessage(aMessage, apData);
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateHeadPosAdd(float afTimeStep)
{
	cVector3f vAdd = mvCameraPosAdd;

	/////////////////////////
	// Iterate different head offsets and add
    for(size_t i=0; i<mvHeadPosAdds.size(); ++i)
	{
		cLuxHeadPosAdd *pPosAdd = &mvHeadPosAdds[i];

		/////////////////////
		// Movement
		if(pPosAdd->mbMoving)
		{
			cVector3f vDir = pPosAdd->mvMoveGoal - pPosAdd->mvAdd;
			float fDist = vDir.Length();
			vDir = vDir / fDist;
			
			//If close enough to goal, slow down.
            float fSpeed = pPosAdd->mfMoveSpeed;
			// AMFP-2026: scripted head moves (MovePlayerHeadPos, m/s) are capped with the turn speed.
			if(i == eLuxHeadPosAdd_Script && mComfort.mfTurnSpeed < 1)
			{
				float fCap = LuxComfortHeadMoveCap(mComfort.mfTurnSpeed);
				if(fCap > 0 && fSpeed > fCap) fSpeed = fCap;
			}
			if(fDist < pPosAdd->mfMoveSlowDownDist)
			{
				fSpeed *= fDist / pPosAdd->mfMoveSlowDownDist;
			}

			pPosAdd->mvAdd += vDir * fSpeed * afTimeStep;

			if(fDist < 0.001f)
			{
				pPosAdd->mbMoving = false;
				pPosAdd->mvAdd = pPosAdd->mvMoveGoal;
			}
		}

		vAdd += pPosAdd->mvAdd;
	}
	mvHeadPosAddSum = vAdd - mvCameraPosAdd;

	
	mpCharBody->SetCameraPosAdd(vAdd);
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateCamera(float afTimeStep)
{
	////////////////
	// FOV
	if(mfFOVMul != mfFOVMulGoal)
	{
		float fSpeed = (mfFOVMulGoal - mfFOVMul) * mfFOVMulSpeed;
		mfFOVMul += afTimeStep * fSpeed;
		
		if(cMath::Abs(mfFOVMulGoal - mfFOVMul) < 0.004f) 
			mfFOVMul = mfFOVMulGoal;
	}

	////////////////
	// Aspect
	if(mfAspectMul != mfAspectMulGoal)
	{
		float fSpeed = (mfAspectMulGoal - mfAspectMul) * mfAspectMulSpeed;
		mfAspectMul += afTimeStep * fSpeed;
		
		if(cMath::Abs(mfAspectMulGoal - mfAspectMul) < 0.004f) mfAspectMul = mfAspectMulGoal;
	}

	// AMFP-2026: the pulses keep vanilla values; Comfort scales them where they reach the camera,
	// every frame, so a changed option or FOV applies at once (cCamera ignores an unchanged value).
	ApplyCameraFovAspect();
	if(mComfort.mfZoom < 1)
	{
		float fFovGone = LuxComfortRemoved(mfFOVMul, LuxComfortMul(mfFOVMul, mComfort.mfZoom), kLuxCueFullFovMul);
		float fAspectGone = LuxComfortRemoved(mfAspectMul, LuxComfortMul(mfAspectMul, mComfort.mfZoom), kLuxCueFullFovMul);
		ReportComfortRemoved(fFovGone > fAspectGone ? fFovGone : fAspectGone);
	}

	bool bUpdatedRoll = false;
	////////////////
	// Roll
	if(mfRoll != mfRollGoal)
	{
		float fSpeed = (mfRollGoal - mfRoll) * mfRollSpeedMul;
		if(fSpeed > mfRollMaxSpeed) fSpeed = mfRollMaxSpeed;
		if(fSpeed < -mfRollMaxSpeed) fSpeed = -mfRollMaxSpeed;
		
		mfRoll += afTimeStep * fSpeed;

		if(cMath::Abs(mfRollGoal - mfRoll) < 0.004f) mfRoll = mfRollGoal;

		bUpdatedRoll = true;
	}

    ////////////////
	// Pitch
	if(mbFadingPitch)
	{
		float fSpeed = (mfPitchGoal - mpCamera->GetPitch()) * mfPitchSpeedMul;
		if(fSpeed > mfPitchMaxSpeed) fSpeed = mfPitchMaxSpeed;
		if(fSpeed < -mfPitchMaxSpeed) fSpeed = -mfPitchMaxSpeed;

		// AMFP-2026: forced pitch fades (rad/s) are capped by the comfort turn speed. No momentum,
		// so the capped fade still ends at its goal, only later (mbFadingPitch is not script-visible).
		float fStep = afTimeStep * fSpeed;
		if(mComfort.mfTurnSpeed < 1) fStep = LuxComfortLimitStep(fStep, afTimeStep, LuxComfortTurnCapDeg(mComfort.mfTurnSpeed));
		
        mpCamera->SetPitch( mpCamera->GetPitch() + fStep );

		if(cMath::Abs(mfPitchGoal - mpCamera->GetPitch()) < 0.004f)
        {
            mpCamera->SetPitch( mfPitchGoal );
            mbFadingPitch = false;
        }
	}

	////////////////
	// Lean Roll
	if(mfLeanRoll != mfLeanRollGoal)
	{
		float fSpeed = (mfLeanRollGoal - mfLeanRoll) * mfLeanRollSpeedMul;
		if(fSpeed > mfLeanRollMaxSpeed) fSpeed = mfLeanRollMaxSpeed;
		if(fSpeed < -mfLeanRollMaxSpeed) fSpeed = -mfLeanRollMaxSpeed;

		mfLeanRoll += afTimeStep * fSpeed;

		if(cMath::Abs(mfLeanRollGoal - mfLeanRoll) < 0.004f) mfLeanRoll = mfLeanRollGoal;

		bUpdatedRoll = true;
	}

	// AMFP-2026: scripted roll, death / collapse roll and lean tilt keep vanilla values; Comfort
	// scales their sum where it reaches the camera (the lean's sideways step is untouched).
	if(bUpdatedRoll || mComfort.mfRoll != mfCameraRollMul)
	{
		float fRoll = mfRoll + mfLeanRoll;
		if(mComfort.mfRoll < 1) fRoll *= mComfort.mfRoll;
		mpCamera->SetRoll(fRoll);
		mfCameraRollMul = mComfort.mfRoll;
	}
	if(mComfort.mfRoll < 1 && mfRoll != 0) // the share of scripted / death roll removed
		ReportComfortRemoved(LuxComfortRemoved(mfRoll, mfRoll * mComfort.mfRoll, kLuxCueFullRollRad));

	////////////////
	// Cam pos
	if(mvCamAnimPos != mvCamAnimPosGoal)
	{
		cVector3f vDir = mvCamAnimPosGoal - mvCamAnimPos;
		float fSpeed = vDir.Length() * mfCamAnimPosSpeedMul;
		if(fSpeed > mfCamAnimPosMaxSpeed) fSpeed = mfCamAnimPosMaxSpeed;
		vDir.Normalize();

        mvCamAnimPos += vDir * fSpeed;
	}

}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateTerror(float afTimeStep)
{
	if(m_setTerrorEnemies.empty() || IsDead())
	{
		mfTerror -= mfTerrorDecSpeed * afTimeStep;
		if(mfTerror < 0) mfTerror =0;
	}
	else
	{
		float fSpeed = mpCharBody->GetVelocity(afTimeStep).Length();

		mfTerror += mfTerrorIncSpeed * afTimeStep; //+ fSpeed * afTimeStep * 0.1f;
		if(mfTerror > 1) mfTerror = 1;
	}


	cSoundHandler *pSoundHandler = gpBase->mpEngine->GetSound()->GetSoundHandler();

	if(mfTerror > 0)
	{
		if(mpTerrorSound == NULL)
		{
			mpTerrorSound = pSoundHandler->PlayGui(msTerrorSound,true,1.0f);
			if(mpTerrorSound)
			{
				mpTerrorSound->SetVolumeMul(0.0f);
				mlTerrorSoundID = mpTerrorSound->GetId();
			}
		}
	}
	if(mpTerrorSound && pSoundHandler->IsValid(mpTerrorSound, mlTerrorSoundID))
	{
		mpTerrorSound->SetVolumeMul(mfTerror);
		if(mfTerror <= 0)
		{
			mpTerrorSound->GetChannel()->Stop();
			mpTerrorSound = NULL;
			mlTerrorSoundID = -1;
		}
	}

	/////////////
	// See if there are any nearby enemies
	bool bBeingChased = mfTerror >= 0.95f;

	if(mbBeingChased == false && bBeingChased)
	{
		///////////
		// 33% chance to block escape from working
		mbBeingChased = true;
		StartRandomEscapeFail();
	}
	else if(mbBeingChased == true && bBeingChased == false)
	{
		//////////////
		// Remoive the block of escape
		mbBeingChased = false;
		EndRandomEscapeFail();
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::SpinHead(float afSpeed)
{
	// AMFP-2026: comfort scales the spin angle (Comfort about 7 deg instead of 46); the hit sound
	// and the damage flash stay. The edge darkening runs as long as the vanilla spin would.
	if(mComfort.mfHeadSpin < 1)
	{
		if(mfHeadSpinDeacc > 0) mfHeadSpinCueTime = afSpeed / mfHeadSpinDeacc;
		afSpeed = LuxComfortSpinSpeed(afSpeed, mComfort.mfHeadSpin);
	}
	mvHeadSpinSpeed = cVector2f(cMath::RandRectf(-1,1), cMath::RandRectf(0,0.5f));
	if(mvHeadSpinSpeed.x == 0 && mvHeadSpinSpeed.y == 0) mvHeadSpinSpeed.x = 1;
	else mvHeadSpinSpeed.Normalize();

	mvHeadSpinSpeed *= afSpeed;

}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateHeadSpin(float afTimeStep)
{
	if(mfHeadSpinCueTime > 0) // AMFP-2026: the share of the spin Comfort removed
	{
		mfHeadSpinCueTime -= afTimeStep;
		ReportComfortRemoved(1.0f - LuxComfortClamp01(mComfort.mfHeadSpin));
	}
	if(mvHeadSpinSpeed == 0)
	{
		return;
	}

	mpCamera->AddPitch(mvHeadSpinSpeed.y * afTimeStep);
	mpCamera->AddYaw(mvHeadSpinSpeed.x * afTimeStep);
	mpCharBody->SetYaw(mpCamera->GetYaw());

	float fLength = mvHeadSpinSpeed.Length();
	cVector2f vDir = mvHeadSpinSpeed;
	vDir.Normalize();
	
	fLength -= afTimeStep * mfHeadSpinDeacc;
	if(fLength < 0) fLength = 0;
    mvHeadSpinSpeed = vDir * fLength;	
}

//-----------------------------------------------------------------------

// AMFP-2026: comfort pass, camera side. Original (FOV 70, zoom 1) gives exactly the stock
// mfFOV * mfFOVMul and mfAspect * mfAspectMul.
float cLuxPlayer::GetCameraFOVTarget()
{
	float fMul = mfFOVMul;
	if(mComfort.mfZoom < 1) fMul = LuxComfortMul(fMul, mComfort.mfZoom);
	return LuxComfortBaseFovRad(mfFOV, mComfort.mfFov) * fMul;
}

float cLuxPlayer::GetCameraAspectTarget()
{
	float fMul = mfAspectMul;
	if(mComfort.mfZoom < 1) fMul = LuxComfortMul(fMul, mComfort.mfZoom);
	return mfAspect * fMul;
}

void cLuxPlayer::ApplyCameraFovAspect()
{
	mpCamera->SetFOV(GetCameraFOVTarget());
	mpCamera->SetAspect(GetCameraAspectTarget());
}

void cLuxPlayer::UpdateCameraAngularSpeed(float afTimeStep)
{
	float fPitch = mpCamera->GetPitch(), fYaw = mpCamera->GetYaw();
	mfCamAngularSpeedDeg = mbCamPrevValid ? LuxComfortAngularSpeedDeg(mfCamPrevPitch, mfCamPrevYaw, fPitch, fYaw, afTimeStep) : 0;
	mfCamPrevPitch = fPitch;
	mfCamPrevYaw = fYaw;
	mbCamPrevValid = true;
}

float cLuxPlayer::GetCameraRollDeg() const
{
	return cMath::ToDeg(mpCamera->GetRoll());
}

float cLuxPlayer::GetCameraFovDeg() const
{
	return cMath::ToDeg(mpCamera->GetFOV());
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateFocusText(float afTimeStep)
{
	if(	gpBase->mpMessageHandler->IsPauseMessageActive() || 
		//gpBase->mpMessageHandler->IsMessageActive() || <- this interfeere with signs and stuff so not a good thing to have!
		msFocusText == _W(""))
	{
		mfFocusTextAlpha -= afTimeStep*2.0f;
		if(mfFocusTextAlpha < 0.0f) mfFocusTextAlpha =0;
	}
	else
	{
		mfFocusTextAlpha += afTimeStep*2.0f;
		if(mfFocusTextAlpha > 1.0f) mfFocusTextAlpha =1;
	}
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateAvgSpeed(float afTimeStep)
{
	float fSpeed = mpCharBody->GetVelocity(afTimeStep).Length();
	mlstPrevSpeeds.push_back(fSpeed);
	if((int)mlstPrevSpeeds.size() > mlMaxPrevSpeeds) mlstPrevSpeeds.pop_front();

	mfAvgSpeed = 0;
	std::list<float>::iterator it = mlstPrevSpeeds.begin();
	for(; it != mlstPrevSpeeds.end(); ++it)
	{
		mfAvgSpeed += *it;
	}
	mfAvgSpeed /= (float)mlstPrevSpeeds.size();
}

//-----------------------------------------------------------------------

void cLuxPlayer::UpdateAvgMoveDir(float afTimeStep)
{
	mfAddMoveDirCount+=afTimeStep;
	if(mfAddMoveDirCount<0.25f) return;
	mfAddMoveDirCount =0;

	///////////////////////////////
	// Add new dir
	mlstPrevMoveDirs.push_back(mpCharBody->GetForward());
	if(mlstPrevMoveDirs.size()>12) mlstPrevMoveDirs.pop_front();

	////////////////////////////////////
	//Calculate the average walking direction
	tVector3fListIt firstIt = mlstPrevMoveDirs.begin();
	
	mvAvgMoveDir2D =0;
	float fTotalCount=0;
	for(; firstIt != mlstPrevMoveDirs.end(); ++firstIt)
	{
		cVector3f vDir = *firstIt;
		vDir.y=0; vDir.Normalize();

		mvAvgMoveDir2D += vDir;
		fTotalCount++;
	}
	mvAvgMoveDir2D = mvAvgMoveDir2D / fTotalCount;
	mvAvgMoveDir2D.Normalize();
}

//-----------------------------------------------------------------------

void cLuxPlayer::CreateCharacterBody(iPhysicsWorld *apPhysicsWorld)
{
	mpCharBody = apPhysicsWorld->CreateCharacterBody("Player",mvBodySize);
	
	//TODO: Use config here.
	mpCharBody->SetCustomGravity(	gpBase->mpGameCfg->GetVector3f("Player_Body","GravityForce",0) );
	mpCharBody->SetCustomGravityActive(true);
	mpCharBody->SetMass(mfDefaultMass);

	mpCharBody->SetAccurateClimbing(	gpBase->mpGameCfg->GetBool("Player_Body","AccurateClimbing",false) );
	mpCharBody->SetMaxNoSlideSlopeAngle(cMath::ToRad(gpBase->mpGameCfg->GetFloat("Player_Body","MaxNoSlideSlopeAngle",0) ) );
	mpCharBody->SetMaxPushMass(			gpBase->mpGameCfg->GetFloat("Player_Body","MaxPushMass",0) );
	mpCharBody->SetPushForce(			gpBase->mpGameCfg->GetFloat("Player_Body","PushForce",0) );
	mpCharBody->SetCharacterMaxPushMass(gpBase->mpGameCfg->GetFloat("Player_Body","CharacterMaxPushMass",0) );
	mpCharBody->SetCharacterPushForce(	gpBase->mpGameCfg->GetFloat("Player_Body","CharacterPushForce",0) );
	mpCharBody->SetMaxStepSize(			gpBase->mpGameCfg->GetFloat("Player_Body","MaxStepSize",0) );
	mpCharBody->SetMaxStepSizeInAir(	gpBase->mpGameCfg->GetFloat("Player_Body","MaxStepSizeInAir",0) );
	mpCharBody->SetStepClimbSpeed(		gpBase->mpGameCfg->GetFloat("Player_Body","StepClimbSpeed",0) );
	
	mpCharBody->SetCamera(mpCamera);
	mpCharBody->SetCameraPosAdd(mvCameraPosAdd);
	mpCharBody->SetCameraSmoothPosNum(	gpBase->mpGameCfg->GetInt("Player_Body","CameraSmoothPosNum",0) );

	//Create crouch extra
	mpCharBody->AddExtraSize(mvBodyCrouchSize);

	//temp placement!
	mpCharBody->SetFeetPosition(cVector3f(8.5f, 5.2f, 9.25f));
	mpCharBody->Update(0.001f);

	//mpCharBody->SetActive(false);
}


//-----------------------------------------------------------------------

float cLuxPlayer::GetInfectionSpeedMul()
{
	switch ( GetInfectionLevel() )
	{
	case 1:
		{
			return mfInfectionLevelOneSpeedMul;
		}
	case 2:
		{
			return mfInfectionLevelTwoSpeedMul;
		}
	case 3:
		{
			return mfInfectionLevelThreeSpeedMul;
		}
	case 4:
		{
			return mfInfectionLevelFourSpeedMul;
		}
	
	}

	return 1.0f;
}

//-----------------------------------------------------------------------

bool cLuxPlayer::CanRun()
{
	return GetInfectionLevel() <= mnMaxInfectionLevelAtWhichPlayerCanRun;
}

//-----------------------------------------------------------------------

float cLuxPlayer::GetExhaustionFactor()
{
	return mpPlayerStamina ?  mpPlayerStamina->GetExhaustionFactor() : 0.0f;
}


//-----------------------------------------------------------------------

void cLuxPlayer::ReleasePlayerFromLimbo()
{
	GetHelperDeath()->ReleasePlayerFromLimbo();
}