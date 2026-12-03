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

#include "LuxMainMenu_Options.h"
#include "LuxPresets.h"
#include "LuxSaveHandler.h" // AMFP-2026: autosave option
#include "LuxLoadScreenHandler.h" // AMFP-2026: quick transitions
#include "LuxVideoModeList.h"

#include "LuxMap.h"
#include "LuxMapHandler.h"
#include "LuxInputHandler.h"
#include "LuxHintHandler.h"
#include "LuxConfigHandler.h"
#include "LuxPostEffects.h"
#include "LuxMessageHandler.h"
#include "LuxPlayerHelpers.h"
#include "LuxPlayer.h"
#include "LuxHelpFuncs.h"

//////////////////////////////////////////////////////////////////////////
// HELPERS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

static int GetIndexFromAnisotropy(float afX)
{
	if(afX <= 1) return 0;
	if(afX <= 2) return 1;
	if(afX <= 4) return 2;
	if(afX <= 8) return 3;
	if(afX <= 16) return 4;
	return 0;
}

static float GetAnisotropyFromIndex(int alX)
{
	switch(alX)
	{
	case 0: return 1.0f;
	case 1: return 2.0f;
	case 2: return 4.0f;
	case 3: return 8.0f;
	case 4: return 16.0f;
	}
	return 1.0f;
}

//-----------------------------------------------------------------------

static int GetIndexFromSSAOSamples(int alX)
{
	if(alX <= 4) return 0;
	if(alX <= 8) return 1;
	if(alX <= 16) return 2;
	if(alX <= 32) return 3;
	//if(alX <= 64) return 4;
	//if(alX <= 128) return 5;
	return 0;
}

static int GetSSAOSamplesFromIndex(int alX)
{
	switch(alX)
	{
	case 0: return 4;
	case 1: return 8;
	case 2: return 16;
	case 3: return 32;
	//case 4: return 64;
	//case 5: return 128;
	}
	return 3;
}

//-----------------------------------------------------------------------

cResourceVarsObject cLuxMainMenu_Options::mInitialValues = cResourceVarsObject();
cResourceVarsObject cLuxMainMenu_Options::mCurrentValues = cResourceVarsObject();

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxMainMenu_Options::cLuxMainMenu_Options(cGuiSet *apGuiSet, cGuiSkin *apGuiSkin) : iLuxMainMenuWindow(apGuiSet, apGuiSkin)
{
	mvWindowSize = cVector2f(620,460);

	mbTipFadeRestart = false;
	mbTipWidgetUpdated = true;
	mbTipTextReset = false;
	mpCurrentTipWidget = NULL;

	mfGammaMin = 0.3f;
	mfGammaStep = 0.05f;
	mfGammaMax = 2.0f;

	mfMouseSensitivityMin = 0.2f;
	mfMouseSensitivityStep = 0.1f;
	mfMouseSensitivityMax = 5.0f;

#ifdef USE_GAMEPAD
	mfGamepadLookSensitivityMin = 0.5f;
	mfGamepadLookSensitivityStep = 0.05f;
	mfGamepadLookSensitivityMax = 3.0f;
#endif

	mfVolumeMin = 0.0f;
	mfVolumeStep = 0.1f;
	mfVolumeMax = 1.0f;

	mbSettingInitialValues = false;
	mbApplyingPreset = false;
	mpCBPreset = NULL;
	mbRefreshingComfort = false;
	mpTabComfort = NULL; mpCBComfortProfile = NULL;
	for(int i = 0; i < 10; ++i) { mpSComfort[i] = NULL; mpLComfort[i] = NULL; }
	for(int i = 0; i < 3; ++i) mpChBComfort[i] = NULL;
	mpSFogAmount = mpSFogColor = NULL; mpLFogAmount = mpLFogColor = NULL;
	mComfortEdit = LuxComfortProfile(eLuxComfort_Comfort);

	mbKeyConfigOpen = false;
}

//-----------------------------------------------------------------------

cLuxMainMenu_Options::~cLuxMainMenu_Options()
{
	STLDeleteAll(mvOptionData);
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////


//-----------------------------------------------------------------------

void cLuxMainMenu_Options::CreateGui()
{
	CreateMainGui();
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::ExitPressed()
{
	if(mpGuiSet->PopUpIsActive()) return;

	// AMFP-2026: Start = Cancel, so live previews (gamma, sensitivity, volume) are reverted.
	PressCancel(NULL, cGuiMessageData());
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::CreateMainGui()
{
	cWidgetButton *pButton;
	float fLeftBorderSize = 30;
	float fUpperBorderSize = 10;

	cVector3f vPos(fLeftBorderSize, 35+fUpperBorderSize,1);

	//////////////////////////
	//Window
	mpWindow = mpGuiSet->CreateWidgetWindow(eWidgetWindowButtonFlag_None,cVector3f(0,0,5),mvWindowSize,kTranslate("MainMenu","Options"));
	mpWindow->AddCallback(eGuiMessage_OnUpdate, this, kGuiCallback(Window_OnUpdate));
	mpWindow->SetStatic(true);

	//////////////////////////
	//Buttons
	float fButtonWidth = 80;
	float fButtonSepp = 3;
	vPos.x = mpWindow->GetSize().x - fButtonWidth*2-fButtonSepp-5;
	vPos.y = mpWindow->GetSize().y - 25 - 10;
	
	mpBOK = mpGuiSet->CreateWidgetButton(vPos,cVector2f(fButtonWidth,30),kTranslate("MainMenu","OK"),mpWindow);
	mpBOK->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressOK));

	vPos.x += fButtonWidth + fButtonSepp;
	mpBCancel = mpGuiSet->CreateWidgetButton(vPos,cVector2f(fButtonWidth,30),kTranslate("MainMenu","Cancel"),mpWindow);
	mpBCancel->AddCallback(eGuiMessage_ButtonPressed,this, kGuiCallback(PressCancel));
	mpBCancel->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(UIPressCancel));
	// AMFP-2026: Y = OK from anywhere in the window (A drives the focused control).
	mpBOK->AddCallback(eGuiMessage_UIButtonPress,this, kGuiCallback(UIPressOK));
	mpBOK->SetGlobalUIInputListener(true);
	mGlyphOK.Init(mpGuiSet, mpBOK, "gamepad_y.tga");
	mGlyphCancel.Init(mpGuiSet, mpBCancel, "gamepad_b.tga");
	mpBCancel->SetGlobalUIInputListener(true);

	mpBOK->SetFocusNavigation(eUIArrow_Right, mpBCancel);
	mpBCancel->SetFocusNavigation(eUIArrow_Left, mpBOK);


    

	vPos = cVector3f(fLeftBorderSize, 35+fUpperBorderSize,1);

	//////////////////////////
	//Tabs
	cVector2f vTabFrameSize(mvWindowSize.x-fLeftBorderSize*2, mvWindowSize.y-fUpperBorderSize*3-30-25-20);
	cWidgetTabFrame *pTabFrame = mpGuiSet->CreateWidgetTabFrame(vPos,vTabFrameSize,_W(""),mpWindow, false, true);
	pTabFrame->SetGlobalUIInputListener(true);


	pTabFrame->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(TabFrame_OnPageChange));



#ifdef USE_ONLIVE
	mpTabGame = pTabFrame->AddTab(kTranslate("MainMenu","OptionsGame"));
	mpTabInput = pTabFrame->AddTab(kTranslate("MainMenu","OptionsInput"));
	mpTabGraphics = NULL;
	mpTabSound = NULL;
#else
	mpTabGame = pTabFrame->AddTab(kTranslate("MainMenu","OptionsGame"));
	mpTabGraphics = pTabFrame->AddTab(kTranslate("MainMenu","OptionsGraphics"));
	mpTabInput = pTabFrame->AddTab(kTranslate("MainMenu","OptionsInput"));
	mpTabSound = pTabFrame->AddTab(kTranslate("MainMenu","OptionsSound"));
#endif
	mpTab2026 = pTabFrame->AddTab(kTranslate("AMFP2026","OptionsTab")); // AMFP-2026
	mpTabComfort = pTabFrame->AddTab(kTranslate("AMFP2026","ComfortTab")); // AMFP-2026: LuxComfort.h

#if USE_GAMEPAD
	///////////////////
	// Add help icons for tabs
	cVector2f vImageSize = fUpperBorderSize * 2; vImageSize.x *= 1.5f;
	vPos.y -= 1;
	// AMFP-2026: the stock icons were hard to read; 1.6x, still centred on the tab row
	vPos.y -= vImageSize.y * 0.3f;
	vPos.x -= vImageSize.x * 0.6f; // grow leftwards, clear of the first tab
	vImageSize *= 1.6f;
	vPos.x -= fUpperBorderSize * 1.3f;

	mpShoulderHint[0] = mpGuiSet->CreateWidgetImage("gamepad_lb.tga", vPos, vImageSize, eGuiMaterial_Alpha, false, mpWindow, "LB Tip");

	vPos.x = mpWindow->GetSize().x - fUpperBorderSize * 5.0f - vImageSize.x * 0.375f;

	mpShoulderHint[1] = mpGuiSet->CreateWidgetImage("gamepad_rb.tga", vPos, vImageSize, eGuiMaterial_Alpha, false, mpWindow, "RB Tip");
#endif

	for(int i=0; i<pTabFrame->GetTabNum(); ++i)
	{
		cWidgetTab* pTab = pTabFrame->GetTab(i);
		int lPrev = i-1;
		int lNext = i+1;

		if(lPrev>=0)
			pTab->GetTabLabel()->SetFocusNavigation(eUIArrow_Left, pTabFrame->GetTab(lPrev)->GetTabLabel());
		if(lNext<pTabFrame->GetTabNum())
			pTab->GetTabLabel()->SetFocusNavigation(eUIArrow_Right, pTabFrame->GetTab(lNext)->GetTabLabel());
	}

#ifndef USE_ONLIVE
	AddGraphicsOptions(mpTabGraphics);
	AddSoundOptions(mpTabSound);
	Add2026Options(mpTab2026);
	AddComfortOptions(mpTabComfort);
#endif
	AddGameOptions(mpTabGame);
	AddInputOptions(mpTabInput);

	//////////////////////////
	//Tip Label
	vPos.x = fLeftBorderSize;
	vPos.y = mpWindow->GetSize().y - 25 - 10;
	mpLTip = mpGuiSet->CreateWidgetLabel(vPos + cVector3f(10,0,0), cVector2f(400,30), _W(""), mpWindow);
	mpLTip->SetDefaultFontColor(cColor(1,1));
	mpLTip->SetWordWrap(true);
	mpLTip->SetClipActive(true);
	mpLTip->SetScrollSpeedMul(4.0f);
	mpLTip->SetDrawBackGround(true);
	mpLTip->SetBackGroundColor(cColor(0, 0.5f));

	mpLastFocusedWidget = mpCBLanguage;
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddGameOptions(cWidgetTab* apTab)
{
	float fBorderSize = 15;
	cVector3f vPos(fBorderSize, 6 + fBorderSize + 10,0.1f);

	///////////////////////////////////////////////
	// Language Combobox
	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu","Language"), apTab);
	mpCBLanguage = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(pLabel->GetSize().x + 5,-2,0), cVector2f(150,25), _W(""), apTab);
	SetUpInput(pLabel, mpCBLanguage, false, kTranslate("OptionsMenu", "LanguageTip"));
	mpCBLanguage->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(ChangeLanguage));
	
	vPos.y += mpCBLanguage->GetSize().y + 15;
	
	///////////////////////////////////////////////
	// Subtitles Checkbox
	mpChBShowSubtitles = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu","ShowSubtitles"), apTab);
	SetUpInput(NULL, mpChBShowSubtitles, false, kTranslate("OptionsMenu", "ShowSubtitlesTip"));

	vPos.y += mpChBShowSubtitles->GetSize().y + 15;

	///////////////////////////////////////////////
	// Hints Checkbox
	mpChBShowHints = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu","ShowHints"), apTab);
	SetUpInput(NULL, mpChBShowHints, false, kTranslate("OptionsMenu", "ShowHintsTip"));
	
	vPos.y += mpChBShowHints->GetSize().y + 15;

	///////////////////////////////////////////////
	// Death Hints subtitles Checkbox
	//mpChBShowDeathHints = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu","ShowDeathHints"), apTab);
	//SetUpInput(NULL, mpChBShowDeathHints, false, kTranslate("OptionsMenu", "ShowDeathHintsTip"));
	
	//vPos.y += mpChBShowDeathHints->GetSize().y + 15;

	///////////////////////////////////////////////
	// Crosshair Checkbox
	mpChBShowCrosshair = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "ShowCrosshair"), apTab);
	SetUpInput(NULL, mpChBShowCrosshair, false, kTranslate("OptionsMenu", "ShowCrosshairTip"));
	vPos.y += mpChBShowCrosshair->GetSize().y + 15;

	///////////////////////////////////////////////
	// Focus Icon style Combobox
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu","FocusIconStyle"), apTab);
	mpCBFocusIconStyle = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(pLabel->GetSize().x + 5,-2,0), cVector2f(150, 25), _W(""), apTab);
	SetUpInput(pLabel, mpCBFocusIconStyle, false, kTranslate("OptionsMenu", "FocusIconStyleTip"));
	mpCBFocusIconStyle->AddItem(kTranslate("OptionsMenu", "FocusIconStyleDefault"));
	mpCBFocusIconStyle->AddItem(kTranslate("OptionsMenu", "FocusIconStyleSimple"));
	vPos.y += pLabel->GetSize().y + 15;


	// Populate languages
	PopulateLanguageList();


	//////////////////////////////////////////////////////////////////////////////////
	// Set up navigation

	iWidget* pLastWidget = NULL;

	// Down
	mpCBLanguage->SetFocusNavigation(eUIArrow_Down, mpChBShowSubtitles);
	mpChBShowSubtitles->SetFocusNavigation(eUIArrow_Down, mpChBShowHints);
	mpChBShowHints->SetFocusNavigation(eUIArrow_Down, mpChBShowCrosshair);
	//mpChBShowDeathHints->SetFocusNavigation(eUIArrow_Down, mpChBShowCrosshair);
	mpChBShowCrosshair->SetFocusNavigation(eUIArrow_Down, mpCBFocusIconStyle);

	mpCBFocusIconStyle->SetFocusNavigation(eUIArrow_Down, mpBOK);

	pLastWidget = mpCBFocusIconStyle;

	apTab->SetUserData(pLastWidget);
	apTab->GetTabLabel()->SetUserData(mpCBLanguage);


	// Up
	mpChBShowSubtitles->SetFocusNavigation(eUIArrow_Up, mpCBLanguage);
	mpChBShowHints->SetFocusNavigation(eUIArrow_Up, mpChBShowSubtitles);
	//mpChBShowDeathHints->SetFocusNavigation(eUIArrow_Up, mpChBShowHints);
	mpChBShowCrosshair->SetFocusNavigation(eUIArrow_Up, mpChBShowHints);
	mpCBFocusIconStyle->SetFocusNavigation(eUIArrow_Up, mpChBShowCrosshair);
}

//-----------------------------------------------------------------------

// AMFP-2026: Original / Modern presets (LuxPresets.h). The preset box only shows which preset
// the current values match; picking one fills them in, any single change shows Custom.
void cLuxMainMenu_Options::Add2026Options(cWidgetTab* apTab)
{
	float fBorderSize = 15;
	cVector3f vPos(fBorderSize, 6 + fBorderSize + 4, 0.1f);
	float fRow = 10; // tighter than the stock tabs: leaves room for the two-line tooltip strip

	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("AMFP2026","Preset"), apTab);
	mpCBPreset = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(pLabel->GetSize().x + 5,-2,0), cVector2f(150,25), _W(""), apTab);
	SetUpInput(pLabel, mpCBPreset, false, kTranslate("AMFP2026", "PresetTip"));
	mpCBPreset->AddItem(kTranslate("AMFP2026", "PresetOriginal"));
	mpCBPreset->AddItem(kTranslate("AMFP2026", "PresetModern"));
	mpCBPreset->AddItem(kTranslate("AMFP2026", "PresetCustom"));
	mpCBPreset->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(Preset_OnChange));
	// HUD text size, on the preset row (hints, control prompts, objective line)
	cWidgetLabel* pSizeLabel = mpGuiSet->CreateWidgetLabel(vPos + cVector3f(pLabel->GetSize().x + 5 + 160, 0, 0), -1, kTranslate("AMFP2026","HudTextSize"), apTab);
	mpCBHudTextSize = mpGuiSet->CreateWidgetComboBox(pSizeLabel->GetLocalPosition() + cVector3f(pSizeLabel->GetSize().x + 5,-2,0), cVector2f(110,25), _W(""), apTab);
	SetUpInput(pSizeLabel, mpCBHudTextSize, false, kTranslate("AMFP2026", "HudTextSizeTip"));
	mpCBHudTextSize->AddItem(kTranslate("AMFP2026", "HudTextNormal"));
	mpCBHudTextSize->AddItem(kTranslate("AMFP2026", "HudTextLarge"));
	mpCBHudTextSize->AddItem(kTranslate("AMFP2026", "HudTextLarger"));
	vPos.y += mpCBPreset->GetSize().y + fRow + 6;

	// Guidance level (LuxGuidance.h): objective line, stuck nudge, coloured clue words
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("AMFP2026","Guidance"), apTab);
	mpCBGuidance = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(pLabel->GetSize().x + 5,-2,0), cVector2f(150, 25), _W(""), apTab);
	SetUpInput(pLabel, mpCBGuidance, false, kTranslate("AMFP2026", "GuidanceTip"));
	mpCBGuidance->AddItem(kTranslate("AMFP2026", "GuidanceOff"));
	mpCBGuidance->AddItem(kTranslate("AMFP2026", "GuidanceLight"));
	mpCBGuidance->AddItem(kTranslate("AMFP2026", "GuidanceNormal"));
	mpCBGuidance->AddItem(kTranslate("AMFP2026", "GuidanceFull"));
	// Autosave, on the guidance row (LuxAutoSave.h)
	cWidgetLabel* pSaveLabel = mpGuiSet->CreateWidgetLabel(vPos + cVector3f(pLabel->GetSize().x + 5 + 160, 0, 0), -1, kTranslate("AMFP2026","AutoSave"), apTab);
	mpCBAutoSave = mpGuiSet->CreateWidgetComboBox(pSaveLabel->GetLocalPosition() + cVector3f(pSaveLabel->GetSize().x + 5,-2,0), cVector2f(140,25), _W(""), apTab);
	SetUpInput(pSaveLabel, mpCBAutoSave, false, kTranslate("AMFP2026", "AutoSaveTip"));
	mpCBAutoSave->AddItem(kTranslate("AMFP2026", "AutoSaveOff"));
	mpCBAutoSave->AddItem(kTranslate("AMFP2026", "AutoSaveMapChange"));
	mpCBAutoSave->AddItem(kTranslate("AMFP2026", "AutoSave5"));
	mpCBAutoSave->AddItem(kTranslate("AMFP2026", "AutoSave10"));
	mpCBAutoSave->AddItem(kTranslate("AMFP2026", "AutoSave15"));
	vPos.y += mpCBGuidance->GetSize().y + fRow;

	cWidgetCheckBox** vBoxes[] = { &mpChBShowControlsHud, &mpChBJournalToast, &mpChBQuickTransitions,
								   &mpChBFixMouseScale, &mpChBReadableLoadingText, &mpChBFixGuiAspect, &mpChBSmoothShadows, &mpChBHDShadows };
	const char* vKeys[] = { "ShowControlsHud", "JournalToast", "QuickTransitions",
							"FixMouseScale", "ReadableLoadingText", "FixGuiAspect", "SmoothShadows", "HDShadows" };
	bool vRestart[] = { false, false, false, false, false, true, true, true };
	for(int i = 0; i < 8; ++i)
	{
		*vBoxes[i] = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("AMFP2026", vKeys[i]), apTab);
		SetUpInput(NULL, *vBoxes[i], vRestart[i], kTranslate("AMFP2026", tString(vKeys[i]) + "Tip"));
		vPos.y += (*vBoxes[i])->GetSize().y + fRow;
	}

	// Fog: thickness and tint of the map's global fog, applied while dragging (cWorld fog scales).
	{
		vPos.y += 4;
		cWidgetSlider** vSliders[] = { &mpSFogAmount, &mpSFogColor };
		cWidgetLabel** vValues[] = { &mpLFogAmount, &mpLFogColor };
		const char* vFogKeys[] = { "FogAmount", "FogColor" };
		for(int i = 0; i < 2; ++i)
		{
			cWidgetLabel* pFogLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("AMFP2026", vFogKeys[i]), apTab);
			*vSliders[i] = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, vPos + cVector3f(140, 0, 0), cVector2f(110, 20), 0, apTab);
			SetUpSlider(*vSliders[i], 0, 1, 0.05f, kGuiCallback(FogSlider_OnMove), vValues[i]);
			SetUpInput(pFogLabel, *vSliders[i], false, kTranslate("AMFP2026", tString(vFogKeys[i]) + "Tip"));
			vPos.y += 26;
		}
	}

	// Navigation, top to bottom
	mpCBPreset->SetFocusNavigation(eUIArrow_Right, mpCBHudTextSize);
	mpCBHudTextSize->SetFocusNavigation(eUIArrow_Left, mpCBPreset);
	mpCBHudTextSize->SetFocusNavigation(eUIArrow_Down, mpCBAutoSave);
	mpCBGuidance->SetFocusNavigation(eUIArrow_Right, mpCBAutoSave);
	mpCBAutoSave->SetFocusNavigation(eUIArrow_Left, mpCBGuidance);
	mpCBAutoSave->SetFocusNavigation(eUIArrow_Up, mpCBHudTextSize);
	mpCBAutoSave->SetFocusNavigation(eUIArrow_Down, mpChBShowControlsHud);
	iWidget* vOrder[] = { mpCBPreset, mpCBGuidance, mpChBShowControlsHud, mpChBJournalToast, mpChBQuickTransitions,
						  mpChBFixMouseScale,
						  mpChBReadableLoadingText, mpChBFixGuiAspect, mpChBSmoothShadows, mpChBHDShadows,
						  mpSFogAmount, mpSFogColor };
	const int lNum = 12;
	for(int i = 0; i < lNum; ++i)
	{
		vOrder[i]->SetFocusNavigation(eUIArrow_Down, i + 1 < lNum ? vOrder[i + 1] : (iWidget*)mpBOK);
		if(i > 0) vOrder[i]->SetFocusNavigation(eUIArrow_Up, vOrder[i - 1]);
	}
	apTab->SetUserData(vOrder[lNum - 1]);
	apTab->GetTabLabel()->SetUserData(mpCBPreset);
}

cLuxPresetValues cLuxMainMenu_Options::GetCurrentPresetValues()
{
	cLuxPresetValues v = LuxPresetValues(eLuxPreset_Original);
	v.mbFixGuiAspect = mpChBFixGuiAspect->IsChecked();
	v.mbFixMouseScale = mpChBFixMouseScale->IsChecked();
	v.mbReadableLoadingText = mpChBReadableLoadingText->IsChecked();
	v.mbSmoothShadows = mpChBSmoothShadows->IsChecked();
	v.mbHDShadows = mpChBHDShadows->IsChecked();
	v.mfFogAmount = GetSliderValue(mpSFogAmount, 0, 1);
	v.mfFogColor = GetSliderValue(mpSFogColor, 0, 1);
	v.mbControlsHud = mpChBShowControlsHud->IsChecked();
	v.mbSmoothMouse = mpChBSmoothMouse->IsChecked();
	v.mbJournalToast = mpChBJournalToast->IsChecked();
	v.mlGuidance = mpCBGuidance->GetSelectedItem();
	v.mlAutoSave = mpCBAutoSave->GetSelectedItem();
	v.mbQuickTransitions = mpChBQuickTransitions->IsChecked();
	v.mlHudTextSize = mpCBHudTextSize->GetSelectedItem();
	v.mbPadLookAccel = mpChBPadLookAccel ? mpChBPadLookAccel->IsChecked() : true;
	v.mlComfort = LuxComfortDetect(mComfortEdit);
	if(mpCBTextureFilter) v.mlTextureFilter = mpCBTextureFilter->GetSelectedItem();
	if(mpCBAnisotropy) v.mfAnisotropy = GetAnisotropyFromIndex(mpCBAnisotropy->GetSelectedItem());
	if(mpCBShadowQuality) v.mlShadowQuality = mpCBShadowQuality->GetSelectedItem();
	if(mpCBParallaxQuality) v.mlParallaxQuality = mpCBParallaxQuality->GetSelectedItem();
	if(mpCBSSAOSamples) v.mlSSAOSamples = GetSSAOSamplesFromIndex(mpCBSSAOSamples->GetSelectedItem());
	return v;
}

void cLuxMainMenu_Options::ApplyPreset(int alPreset)
{
	if(alPreset != eLuxPreset_Original && alPreset != eLuxPreset_Modern) return;
	cLuxPresetValues v = LuxPresetValues(alPreset);
	mbApplyingPreset = true;
	mpChBFixGuiAspect->SetChecked(v.mbFixGuiAspect, true);
	mpChBFixMouseScale->SetChecked(v.mbFixMouseScale, true);
	mpChBReadableLoadingText->SetChecked(v.mbReadableLoadingText, true);
	mpChBSmoothShadows->SetChecked(v.mbSmoothShadows, true);
	mpChBHDShadows->SetChecked(v.mbHDShadows, true);
	SetSliderValue(mpSFogAmount, v.mfFogAmount, true, 0, 1);
	SetSliderValue(mpSFogColor, v.mfFogColor, true, 0, 1);
	mpChBShowControlsHud->SetChecked(v.mbControlsHud, true);
	mpChBSmoothMouse->SetChecked(v.mbSmoothMouse, true);
	mpChBJournalToast->SetChecked(v.mbJournalToast, true);
	mpCBGuidance->SetSelectedItem(v.mlGuidance, false, true);
	mpCBAutoSave->SetSelectedItem(v.mlAutoSave, false, true);
	mpChBQuickTransitions->SetChecked(v.mbQuickTransitions, true);
	mpCBHudTextSize->SetSelectedItem(v.mlHudTextSize, false, true);
	if(mpChBPadLookAccel) mpChBPadLookAccel->SetChecked(v.mbPadLookAccel, true);
	mComfortEdit = LuxComfortProfile(v.mlComfort);
	RefreshComfortWidgets();
	if(mpCBTextureFilter) mpCBTextureFilter->SetSelectedItem(v.mlTextureFilter, false, true);
	if(mpCBAnisotropy)
	{
		int lIdx = GetIndexFromAnisotropy(v.mfAnisotropy);
		if(lIdx > mpCBAnisotropy->GetItemNum() - 1) lIdx = mpCBAnisotropy->GetItemNum() - 1;
		mpCBAnisotropy->SetSelectedItem(lIdx, false, true);
	}
	if(mpCBShadowQuality) mpCBShadowQuality->SetSelectedItem(v.mlShadowQuality, false, true);
	if(mpCBParallaxQuality) mpCBParallaxQuality->SetSelectedItem(v.mlParallaxQuality, false, true);
	if(mpCBSSAOSamples) mpCBSSAOSamples->SetSelectedItem(GetIndexFromSSAOSamples(v.mlSSAOSamples), false, true);
	mbApplyingPreset = false;
	UpdatePresetBox();
}

void cLuxMainMenu_Options::UpdatePresetBox()
{
	if(mpCBPreset == NULL) return;
	float fMaxAniso = mpCBAnisotropy ? GetAnisotropyFromIndex(mpCBAnisotropy->GetItemNum() - 1) : 16.0f;
	mpCBPreset->SetSelectedItem(LuxDetectPreset(GetCurrentPresetValues(), fMaxAniso), false, false);
}

bool cLuxMainMenu_Options::Preset_OnChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbSettingInitialValues || mbApplyingPreset) return true;
	ApplyPreset(mpCBPreset->GetSelectedItem());
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, Preset_OnChange);

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddGraphicsOptions(cWidgetTab* apTab)
{
	float fBorderSize = 15;
	cVector3f vPos(fBorderSize-5, 6 + fBorderSize, 0.1f);

	/////////////////////////////////
	// Basic options
	mpDBasicGfxOptions = mpGuiSet->CreateWidgetDummy(vPos, apTab);
	mpDBasicGfxOptions->SetVisible(true);
	mpDBasicGfxOptions->SetEnabled(true);
	AddBasicGfxOptions(mpDBasicGfxOptions);

	/////////////////////////////////
	// Avanced options
	mpDAdvancedGfxOptions = mpGuiSet->CreateWidgetDummy(vPos, apTab);
	mpDAdvancedGfxOptions->SetVisible(false);
	mpDAdvancedGfxOptions->SetEnabled(false);
	AddAdvancedGfxOptions(mpDAdvancedGfxOptions);

	// Basic/Advanced toggle button
	tWStringVec vToggleButtonStrings;
	vToggleButtonStrings.push_back(kTranslate("OptionsMenu","AdvancedOptions"));
	vToggleButtonStrings.push_back(kTranslate("OptionsMenu","BasicOptions"));

	float fButtonWidth=0;
	mpBToggleShowGfxOptions = mpGuiSet->CreateWidgetButton(0, 
														   cVector2f(0,25), 
														   vToggleButtonStrings[0],
														   apTab);
	mpBToggleShowGfxOptions->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressToggleShowGfxOptions));
	for(int i=0;i<(int)vToggleButtonStrings.size();++i)
	{
		float fStringLength = mpBToggleShowGfxOptions->GetDefaultFontType()->GetLength(mpBToggleShowGfxOptions->GetDefaultFontSize(), 
																					mpBToggleShowGfxOptions->GetText().c_str()) + 10;

		if(fButtonWidth < fStringLength)
			fButtonWidth = fStringLength;
	}

	
	mpBToggleShowGfxOptions->SetSize(cVector2f(fButtonWidth, mpBToggleShowGfxOptions->GetSize().y));
	mpBToggleShowGfxOptions->SetPosition(cVector3f(apTab->GetSize())-cVector3f(fButtonWidth, 50, -2));
	
	SetUpInput(NULL, mpBToggleShowGfxOptions, true, _W(""));

	mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Down, mpBOK);
	mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Up, mpSGamma);

	mpSGamma->SetFocusNavigation(eUIArrow_Down, mpBToggleShowGfxOptions);
	mpChBRefraction->SetFocusNavigation(eUIArrow_Down, mpBToggleShowGfxOptions);

	apTab->SetUserData(mpBToggleShowGfxOptions);
	apTab->GetTabLabel()->SetUserData(mpCBResolution);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddBasicGfxOptions(cWidgetDummy* apDummy)
{
	float fBorderSize = 0;
	cVector3f vPos(fBorderSize, 6 + fBorderSize, 0.1f);

	cWidgetLabel* pLabel = NULL;

	/////////////////////////////////
	// Screen group
	cWidgetGroup *pGroup = mpGuiSet->CreateWidgetGroup(vPos,0, kTranslate("OptionsMenu", "Screen"), apDummy);
	{
		float fBorderSize = 15;
		pGroup->SetSize(cVector2f(apDummy->GetParent()->GetSize().x-fBorderSize-fBorderSize,70));
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		/////////////////////////////////
		// Resolution
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu","Resolution"), pGroup);
		mpCBResolution = mpGuiSet->CreateWidgetComboBox(pLabel->GetLocalPosition() + cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(175, 25), _W(""), pGroup);
		SetUpInput(pLabel, mpCBResolution, true, kTranslate("OptionsMenu","ResolutionTip"));

		vPosInGroup.x += mpCBResolution->GetSize().x + 100;

		/////////////////////////////////
		// Full screen and Vsync
		mpChBFullScreen = mpGuiSet->CreateWidgetCheckBox(vPosInGroup + cVector3f(0,2,0), -1, kTranslate("OptionsMenu","FullScreen"), pGroup);
		SetUpInput(NULL, mpChBFullScreen, true, kTranslate("OptionsMenu","FullScreenTip"));
		
		mpChBVSync = mpGuiSet->CreateWidgetCheckBox(vPosInGroup + cVector3f(0,mpChBFullScreen->GetSize().y+10,0), 0, kTranslate("OptionsMenu","VSync"), pGroup);
		SetUpInput(NULL, mpChBVSync, false, kTranslate("OptionsMenu","VSyncTip"));

		mpChBAdaptiveVSync = mpGuiSet->CreateWidgetCheckBox(vPosInGroup + cVector3f(mpChBVSync->GetSize().x+10,mpChBFullScreen->GetSize().y+10,0), 0, kTranslate("OptionsMenu","AdaptiveVSync"), pGroup);
		SetUpInput(NULL, mpChBAdaptiveVSync, false, kTranslate("OptionsMenu","AdaptiveVSyncTip"));
	}

	vPos.y += pGroup->GetSize().y + 15;

	/////////////////////////////////
	// Texture Quality
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu","TexQuality"), apDummy);
	mpCBTextureSizeLevel = mpGuiSet->CreateWidgetComboBox(pLabel->GetLocalPosition() + cVector3f(0,pLabel->GetSize().y +5,0), cVector2f(100,25), _W(""), apDummy);
	SetUpInput(pLabel, mpCBTextureSizeLevel, true, kTranslate("OptionsMenu","TexQualityTip"));

	cMaterialManager* pMatMgr = gpBase->mpEngine->GetResources()->GetMaterialManager();
	tWStringVec vTexQualityStrings;
	vTexQualityStrings.push_back(kTranslate("OptionsMenu","Low"));
	vTexQualityStrings.push_back(kTranslate("OptionsMenu","Medium"));
	vTexQualityStrings.push_back(kTranslate("OptionsMenu","High"));

	mpCBTextureSizeLevel->ClearItems();
	for(int i=0;i<(int)vTexQualityStrings.size();++i)
		mpCBTextureSizeLevel->AddItem(vTexQualityStrings[i]);

	/////////////////////////////////
	// Gamma
	vPos.x += 140;

	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu","Gamma"), apDummy);
	{
		cVector3f vLabelPos(0, pLabel->GetSize().y+5, 0);

		cWidgetImage *pImg = mpGuiSet->CreateWidgetImage("menu_gamma.tga", vLabelPos, -1, eGuiMaterial_Alpha, false, pLabel);
		SetUpInput(NULL, pImg, false, kTranslate("OptionsMenu","GammaInstructions"));
		vLabelPos.y += pImg->GetSize().y + 5.0f;

		mpSGamma = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal,vLabelPos, cVector2f(pImg->GetSize().x, 20), 0, pLabel);
		//mpSGamma->AddCallback(eGuiMessage_SliderMove, this, kGuiCallback(GammaSlider_OnMove));
		SetUpInput(pLabel, mpSGamma, false, kTranslate("OptionsMenu","GammaInstructions"));
		SetUpSlider(mpSGamma, mfGammaMin, mfGammaMax, mfGammaStep, kGuiCallback(GammaSlider_OnMove), &mpLGamma);
		mpSGamma->SetBarValueSize(4);

		//mpLGamma = mpGuiSet->CreateWidgetLabel(cVector3f(mpSGamma->GetSize().x*0.5f,2,1), -1, _W(""), mpSGamma);
		//mpLGamma->SetTextAlign(eFontAlign_Center);

		vLabelPos.y += mpSGamma->GetSize().y + 4.0f;

		//cWidgetLabel *pLInstr = mpGuiSet->CreateWidgetLabel(vLabelPos, cVector2f(pImg->GetSize().x,27), kTranslate("OptionsMenu","GammaInstructions"), pLabel);
		//pLInstr->SetDrawBackGround(true);
		//pLInstr->SetBackGroundColor(cColor(0, 0.7f));
		//pLInstr->SetWordWrap(true);
		//pLInstr->SetDefaultFontSize(12);
	}

	mpCBResolution->SetFocusNavigation(eUIArrow_Down, mpCBTextureSizeLevel);
	mpCBResolution->SetFocusNavigation(eUIArrow_Right, mpChBFullScreen);

	mpChBFullScreen->SetFocusNavigation(eUIArrow_Left, mpCBResolution);
	mpChBFullScreen->SetFocusNavigation(eUIArrow_Down, mpChBVSync);
	
	mpChBVSync->SetFocusNavigation(eUIArrow_Left, mpCBResolution);
	mpChBVSync->SetFocusNavigation(eUIArrow_Right, mpChBAdaptiveVSync);
	mpChBVSync->SetFocusNavigation(eUIArrow_Up, mpChBFullScreen);
	mpChBVSync->SetFocusNavigation(eUIArrow_Down, mpCBTextureSizeLevel);
	
	mpChBAdaptiveVSync->SetFocusNavigation(eUIArrow_Left, mpChBVSync);
	mpChBAdaptiveVSync->SetFocusNavigation(eUIArrow_Up, mpChBFullScreen);
	mpChBAdaptiveVSync->SetFocusNavigation(eUIArrow_Down, mpCBTextureSizeLevel);

	mpCBTextureSizeLevel->SetFocusNavigation(eUIArrow_Up, mpCBResolution);
	mpCBTextureSizeLevel->SetFocusNavigation(eUIArrow_Down, mpSGamma);

	mpSGamma->SetFocusNavigation(eUIArrow_Up, mpCBTextureSizeLevel);
	
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddAdvancedGfxOptions(cWidgetDummy* apDummy)
{
	float fBorderSize = 0;
	cVector3f vPos(fBorderSize, 6 + fBorderSize, 0.1f);
	float fItemSep = 180;

	cWidgetFrame* pMainFrame = mpGuiSet->CreateWidgetFrame(cVector3f(0,0,1), cVector2f(550,275), false, apDummy, false, true);
	pMainFrame->SetDrawBackground(false);

	cWidgetLabel* pLabel = NULL;

	cVector2f vGroupSize = cVector2f(520, 70);

	////////////////////////////
	// Texture
	cWidgetGroup *pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, kTranslate("OptionsMenu","Material"), pMainFrame);
	{
		float fBorderSize = 15;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		////////////////////////////
		// Texture filter
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu","TexFilter"), pGroup);
		mpCBTextureFilter = mpGuiSet->CreateWidgetComboBox(cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(150,25), _W(""), pLabel);
		SetUpInput(pLabel, mpCBTextureFilter, false, kTranslate("OptionsMenu","TexFilterTip"));

		//vPosInGroup.x += mpCBTextureFilter->GetSize().x + 20;

		vPosInGroup.x += fItemSep;

		/////////////////////////////
		// Anisotropy
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu","Anisotropy"), pGroup);
		mpCBAnisotropy = mpGuiSet->CreateWidgetComboBox(cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(100,25), _W(""), pLabel);
		SetUpInput(pLabel, mpCBAnisotropy, false, kTranslate("OptionsMenu","AnisotropyTip"));

		//vPosInGroup.x += mpCBAnisotropy->GetSize().x + 20;

		vPosInGroup.x += fItemSep;

		/////////////////////////////
		// Parallax Quality
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("Launcher","Parallax"), pGroup);
		mpCBParallaxQuality = mpGuiSet->CreateWidgetComboBox(cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(100,25), _W(""), pLabel);
		SetUpInput(pLabel, mpCBParallaxQuality, true, kTranslate("OptionsMenu","ParallaxQualityTip"));
	}

	vPos.y += pGroup->GetSize().y + 10;

    /////////////////////////////
	// Shadows Group
	pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, kTranslate("OptionsMenu", "Shadows"), pMainFrame);
	{
		float fBorderSize = 15;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		/////////////////////////////
		// Shadows Active
		mpChBShadows = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "Shadows"), pGroup);
		SetUpInput(NULL, mpChBShadows, false, kTranslate("OptionsMenu","ShadowsTip"));

		//vPosInGroup.x += mpChBShadows->GetSize().x + 15;
		vPosInGroup.x += fItemSep;

		/////////////////////////////
		// Shadow Quality
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "ShadowQuality"), pGroup);
		mpCBShadowQuality = mpGuiSet->CreateWidgetComboBox(cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(100,25), _W(""), pLabel);
		SetUpInput(pLabel, mpCBShadowQuality, true, kTranslate("OptionsMenu","ShadowQualityTip"));

		//vPosInGroup.x += mpCBShadowQuality->GetSize().x + 15;
		vPosInGroup.x += fItemSep;

		/////////////////////////////
		// Shadow Resolution
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu", "ShadowRes"), pGroup);	
		mpCBShadowRes = mpGuiSet->CreateWidgetComboBox(cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(100,25), _W(""), pLabel);
		SetUpInput(pLabel, mpCBShadowRes, true, kTranslate("OptionsMenu","ShadowResTip"));


		// Set up values
		tWStringVec vOptionStrings;
		vOptionStrings.push_back(kTranslate("OptionsMenu","Low"));
		vOptionStrings.push_back(kTranslate("OptionsMenu","Medium"));
		vOptionStrings.push_back(kTranslate("OptionsMenu","High"));

		mpCBShadowQuality->ClearItems();
		mpCBShadowRes->ClearItems();
		mpCBParallaxQuality->ClearItems();
		for(int i=0;i<(int)vOptionStrings.size();++i)
		{
			mpCBShadowQuality->AddItem(vOptionStrings[i]);
			mpCBShadowRes->AddItem(vOptionStrings[i]);
		}

		mpCBParallaxQuality->AddItem(kTranslate("Launcher","Off"));
		mpCBParallaxQuality->AddItem(kTranslate("Launcher","On"));//Skipping medium since high and medium is really the same!
	}

	vPos.y += pGroup->GetSize().y + 10;

	////////////////////////////
	// Post Effects
	pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, kTranslate("OptionsMenu","PostEffects"), pMainFrame);
	{
		float fBorderSize = 15;
		float fInputSep = 10;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);
		float fMaxWidth = 0;

		// Bloom
		mpChBBloom = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu","Bloom"), pGroup);
		SetUpInput(NULL, mpChBBloom, false, kTranslate("OptionsMenu","BloomTip"));

		if(fMaxWidth < mpChBBloom->GetSize().x)
			fMaxWidth = mpChBBloom->GetSize().x;

		vPosInGroup.y += mpChBBloom->GetSize().y + fInputSep;

		// ImageTrail
		mpChBImageTrail = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu","ImageTrail"), pGroup);
		SetUpInput(NULL, mpChBImageTrail, false, kTranslate("OptionsMenu","ImageTrailTip"));

		if(fMaxWidth < mpChBImageTrail->GetSize().x)
			fMaxWidth = mpChBImageTrail->GetSize().x;

		vPosInGroup.y = fBorderSize;
		//vPosInGroup.x += fMaxWidth + fInputSep;
		//fMaxWidth = 0;

		vPosInGroup.x += fItemSep;

		// Sepia
		mpChBSepia = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu","Sepia"), pGroup);
		SetUpInput(NULL, mpChBSepia, false, kTranslate("OptionsMenu","SepiaTip"));

		if(fMaxWidth < mpChBBloom->GetSize().x)
			fMaxWidth = mpChBBloom->GetSize().x;

		vPosInGroup.y += mpChBSepia->GetSize().y + fInputSep;

		// RadialBlur
		mpChBRadialBlur = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu","RadialBlur"), pGroup);
		SetUpInput(NULL, mpChBRadialBlur, false, kTranslate("OptionsMenu","RadialBlurTip"));

		if(fMaxWidth < mpChBRadialBlur->GetSize().x)
			fMaxWidth = mpChBRadialBlur->GetSize().x;

		vPosInGroup.y = fBorderSize;
		//vPosInGroup.x += fMaxWidth + fInputSep;
		vPosInGroup.x += fItemSep;

		// Insanity
		mpChBColorGrading = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu","ColorGrading"), pGroup);
		SetUpInput(NULL, mpChBColorGrading, false, kTranslate("OptionsMenu","ColorGradingTip"));
	}

	vPos.y += pGroup->GetSize().y + 10;
	////////////////////////////
	// SSAO Group
	pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, kTranslate("OptionsMenu", "SSAO"), pMainFrame);
	{
		float fBorderSize = 15;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		///////////////////////////
		// SSAO Active
		mpChBSSAO = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu","SSAO"), pGroup);
		SetUpInput(NULL, mpChBSSAO, true, kTranslate("OptionsMenu","SSAOTip"));

		//vPosInGroup.x += mpChBSSAO->GetSize().x + 20;
		vPosInGroup.x += fItemSep;

		///////////////////////////
		// SSAO Samples
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu","SSAOSamples"), pGroup);
		mpCBSSAOSamples = mpGuiSet->CreateWidgetComboBox(cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(60,25), _W(""), pLabel);
		SetUpInput(pLabel, mpCBSSAOSamples, true, kTranslate("OptionsMenu","SSAOSamplesTip"));

		for(int i=0;i<4;++i)
		{
			int lSamples = GetSSAOSamplesFromIndex(i);
			mpCBSSAOSamples->AddItem(cString::ToStringW(lSamples));
		}

		//vPosInGroup.x += mpCBSSAOSamples->GetSize().x + 20;
		vPosInGroup.x += fItemSep;

		///////////////////////////
		// SSAO Resolution
		pLabel = mpGuiSet->CreateWidgetLabel(vPosInGroup, -1, kTranslate("OptionsMenu","SSAOResolution"), pGroup);
		mpCBSSAOResolution = mpGuiSet->CreateWidgetComboBox(cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(80,25), _W(""), pLabel);
		SetUpInput(pLabel, mpCBSSAOResolution, true, kTranslate("OptionsMenu","SSAOResolutionTip"));

		mpCBSSAOResolution->AddItem(kTranslate("OptionsMenu", "Medium"));
		mpCBSSAOResolution->AddItem(kTranslate("OptionsMenu", "High"));
	}

	vPos.y += pGroup->GetSize().y + 10;

	////////////////////////////
	// Water Group
	//pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, _W("Water"), pMainFrame);
	//{
	//	float fBorderSize = 15;
	//	cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);
	//}

	//vPos.x = fBorderSize;
	//vPos.y += pGroup->GetSize().y + 10;

	////////////////////////////
	// Misc
	pGroup = mpGuiSet->CreateWidgetGroup(vPos, vGroupSize, kTranslate("KeyConfig","Misc"), pMainFrame);
	{
		float fBorderSize = 15;
		cVector3f vPosInGroup = cVector3f(fBorderSize, fBorderSize, 0.1f);

		// Enabled
		mpChEdgeSmooth = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu","FullscreenSmooth"), pGroup);
		SetUpInput(NULL, mpChEdgeSmooth, true, kTranslate("OptionsMenu","EdgeSmoothTip"));

		vPosInGroup.y += mpChEdgeSmooth->GetSize().y + 10;

		mpChBRefraction = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu", "Refraction"), pGroup);
		SetUpInput(NULL, mpChBRefraction, true, kTranslate("OptionsMenu", "RefractionTip"));

		vPosInGroup.x += fItemSep;
		vPosInGroup.y = fBorderSize;

		///////////////////////////
		// World Reflection Active
		mpChBWorldReflection = mpGuiSet->CreateWidgetCheckBox(vPosInGroup, 0, kTranslate("OptionsMenu","WorldReflection") + _W(" (") + kTranslate("OptionsMenu", "Water")+_W(")"), pGroup);
		SetUpInput(NULL, mpChBWorldReflection, false, kTranslate("OptionsMenu","WorldReflectionTip"));
	}


	//////////////
	// Setup gamepad navigation
	// mpCBTextureFilter; mpCBAnisotropy; mpCBParallaxQuality;

	// mpChBShadows; mpCBShadowQuality; mpCBShadowRes;

	// mpChBBloom; mpChBSepia; mpChBInsanity;
	// mpChBImageTrail; mpChBRadialBlur;

	// mpChBSSAO; mpCBSSAOSamples; mpCBSSAOResolution;
	
	// mpChEdgeSmooth;  mpChBWorldReflection;
	// mpChBRefraction;

	{
		mpCBTextureFilter->SetFocusNavigation(eUIArrow_Right, mpCBAnisotropy);
		mpCBAnisotropy->SetFocusNavigation(eUIArrow_Right, mpCBParallaxQuality);

		mpCBAnisotropy->SetFocusNavigation(eUIArrow_Left, mpCBTextureFilter);
		mpCBParallaxQuality->SetFocusNavigation(eUIArrow_Left, mpCBAnisotropy);

		mpCBTextureFilter->SetFocusNavigation(eUIArrow_Down, mpChBShadows);
		mpCBAnisotropy->SetFocusNavigation(eUIArrow_Down, mpCBShadowQuality);
		mpCBParallaxQuality->SetFocusNavigation(eUIArrow_Down, mpCBShadowRes);
	}

	{
		mpChBShadows->SetFocusNavigation(eUIArrow_Up, mpCBTextureFilter);
		mpCBShadowQuality->SetFocusNavigation(eUIArrow_Up, mpCBAnisotropy);
		mpCBShadowRes->SetFocusNavigation(eUIArrow_Up, mpCBParallaxQuality);

		mpChBShadows->SetFocusNavigation(eUIArrow_Right, mpCBShadowQuality);
		mpCBShadowQuality->SetFocusNavigation(eUIArrow_Right, mpCBShadowRes);

		mpCBShadowQuality->SetFocusNavigation(eUIArrow_Left, mpChBShadows);
		mpCBShadowRes->SetFocusNavigation(eUIArrow_Left, mpCBShadowQuality);

		mpChBShadows->SetFocusNavigation(eUIArrow_Down, mpChBBloom);
		mpCBShadowQuality->SetFocusNavigation(eUIArrow_Down, mpChBSepia);
		mpCBShadowRes->SetFocusNavigation(eUIArrow_Down, mpChBSepia);
	}

	{
		mpChBBloom->SetFocusNavigation(eUIArrow_Up, mpChBShadows);
		mpChBSepia->SetFocusNavigation(eUIArrow_Up, mpCBShadowQuality);
		mpChBColorGrading->SetFocusNavigation(eUIArrow_Up, mpCBShadowRes);

		mpChBBloom->SetFocusNavigation(eUIArrow_Right, mpChBSepia);
		mpChBSepia->SetFocusNavigation(eUIArrow_Right, mpChBColorGrading);

		mpChBSepia->SetFocusNavigation(eUIArrow_Left, mpChBBloom);
		mpChBColorGrading->SetFocusNavigation(eUIArrow_Left, mpChBSepia);

		mpChBBloom->SetFocusNavigation(eUIArrow_Down, mpChBImageTrail);
		mpChBSepia->SetFocusNavigation(eUIArrow_Down, mpChBRadialBlur);
		mpChBColorGrading->SetFocusNavigation(eUIArrow_Down, mpChBRadialBlur);

		mpChBImageTrail->SetFocusNavigation(eUIArrow_Up, mpChBBloom);
		mpChBRadialBlur->SetFocusNavigation(eUIArrow_Up, mpChBSepia);

		mpChBImageTrail->SetFocusNavigation(eUIArrow_Right, mpChBRadialBlur);
		mpChBRadialBlur->SetFocusNavigation(eUIArrow_Left, mpChBImageTrail);

		mpChBImageTrail->SetFocusNavigation(eUIArrow_Down, mpChBSSAO);
		mpChBRadialBlur->SetFocusNavigation(eUIArrow_Down, mpCBSSAOSamples);
	}

	{
		mpChBSSAO->SetFocusNavigation(eUIArrow_Up, mpChBImageTrail);
		mpCBSSAOSamples->SetFocusNavigation(eUIArrow_Up, mpChBRadialBlur);
		mpCBSSAOResolution->SetFocusNavigation(eUIArrow_Up, mpChBRadialBlur);

		mpChBSSAO->SetFocusNavigation(eUIArrow_Right, mpCBSSAOSamples);
		mpCBSSAOSamples->SetFocusNavigation(eUIArrow_Right, mpCBSSAOResolution);

		mpCBSSAOSamples->SetFocusNavigation(eUIArrow_Left, mpChBSSAO);
		mpCBSSAOResolution->SetFocusNavigation(eUIArrow_Left, mpCBSSAOSamples);

		mpChBSSAO->SetFocusNavigation(eUIArrow_Down, mpChEdgeSmooth);
		mpCBSSAOSamples->SetFocusNavigation(eUIArrow_Down, mpChBWorldReflection);
		mpCBSSAOResolution->SetFocusNavigation(eUIArrow_Down, mpChBWorldReflection);
	}

	{
		mpChEdgeSmooth->SetFocusNavigation(eUIArrow_Up, mpChBSSAO);
		mpChBWorldReflection->SetFocusNavigation(eUIArrow_Up, mpCBSSAOSamples);

		mpChEdgeSmooth->SetFocusNavigation(eUIArrow_Right, mpChBWorldReflection);
		mpChBWorldReflection->SetFocusNavigation(eUIArrow_Left, mpChEdgeSmooth);

		mpChEdgeSmooth->SetFocusNavigation(eUIArrow_Down, mpChBRefraction);
		mpChBWorldReflection->SetFocusNavigation(eUIArrow_Down, mpChBRefraction);

		mpChBRefraction->SetFocusNavigation(eUIArrow_Up, mpChEdgeSmooth);
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddInputOptions(cWidgetTab* apTab)
{
	float fBorderSize = 15;
	cVector3f vPos(fBorderSize, 6 + fBorderSize + 10, 0.1f);

	/////////////////////////////
	// Invert Mouse
    mpChBInvertMouse = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "InvertMouse"), apTab);
	SetUpInput(NULL, mpChBInvertMouse, false, kTranslate("OptionsMenu","InvertMouseTip"));

	vPos.y += mpChBInvertMouse->GetSize().y + 15;

	/////////////////////////////
	// Smooth Mouse
	mpChBSmoothMouse = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "SmoothMouse"), apTab);
	SetUpInput(NULL, mpChBSmoothMouse, false, kTranslate("OptionsMenu","SmoothMouseTip"));

	vPos.y += mpChBSmoothMouse->GetSize().y + 15;

	/////////////////////////////
	// Mouse Sensitivity
	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "MouseSensitivity"), apTab);
	mpSMouseSensitivity = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(100,20), 0, pLabel);
	//mpSMouseSensitivity->AddCallback(eGuiMessage_SliderMove, this, kGuiCallback(MouseSensitivitySlider_OnMove));
	SetUpInput(pLabel, mpSMouseSensitivity, false, kTranslate("OptionsMenu", "MouseSensitivityTip"));
	SetUpSlider(mpSMouseSensitivity, mfMouseSensitivityMin, mfMouseSensitivityMax, mfMouseSensitivityStep, kGuiCallback(MouseSensitivitySlider_OnMove), &mpLMouseSensitivity);

	//mpLMouseSensitivity = mpGuiSet->CreateWidgetLabel(cVector3f(mpSMouseSensitivity->GetSize().x*0.5f,2,1), -1, _W(""), mpSMouseSensitivity);
	//mpLMouseSensitivity->SetTextAlign(eFontAlign_Center);

	vPos.y += mpSMouseSensitivity->GetLocalPosition().y + mpSMouseSensitivity->GetSize().y + 15;

#ifdef USE_GAMEPAD
	//////////////////////////////////////////////////
	// Gamepad stuff
	mpChBGamepadInvertLook = NULL;
	mpLGamepadLookSensitivity = NULL;
	mpSGamepadLookSensitivity = NULL;

	/////////////////////////////
	// Invert Gamepad look
	mpChBGamepadInvertLook = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("OptionsMenu", "InvertGamepadLook"), apTab);
	SetUpInput(NULL, mpChBGamepadInvertLook, false, kTranslate("OptionsMenu","InvertGamepadLookTip"));

	vPos.y += mpChBGamepadInvertLook->GetSize().y + 15;

	/////////////////////////////
	// Gamepad Sensitivity
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "GamepadLookSensitivity"), apTab);
	mpSGamepadLookSensitivity = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(100,20), 0, pLabel);
	//mpSGamepadLookSensitivity->AddCallback(eGuiMessage_SliderMove, this, kGuiCallback(MouseSensitivitySlider_OnMove));
	SetUpInput(pLabel, mpSGamepadLookSensitivity, false, kTranslate("OptionsMenu", "GamepadLookSensitivityTip")); // AMFP-2026: stock passed the mouse slider
	SetUpSlider(mpSGamepadLookSensitivity, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax, mfGamepadLookSensitivityStep, kGuiCallback(GamepadLookSensitivitySlider_OnMove), &mpLGamepadLookSensitivity);

	vPos.y += mpSGamepadLookSensitivity->GetLocalPosition().y + mpSGamepadLookSensitivity->GetSize().y + 15;

	//mpLMouseSensitivity = mpGuiSet->CreateWidgetLabel(cVector3f(mpSMouseSensitivity->GetSize().x*0.5f,2,1), -1, _W(""), mpSMouseSensitivity);
	//mpLMouseSensitivity->SetTextAlign(eFontAlign_Center);
#endif

	//////////////////////////////
	// Key Config Button
	mpBKeyConfig = mpGuiSet->CreateWidgetButton(vPos, cVector2f(0,25), kTranslate("OptionsMenu","KeyConfigButton"), apTab);
	float fButtonWidth = mpBKeyConfig->GetDefaultFontType()->GetLength(mpBKeyConfig->GetDefaultFontSize(), mpBKeyConfig->GetText().c_str());
	mpBKeyConfig->SetSize(cVector2f(fButtonWidth+20, mpBKeyConfig->GetSize().y));
	SetUpInput(NULL, mpBKeyConfig, false, kTranslate("OptionsMenu", "KeyConfigButtonTip"));
	mpBKeyConfig->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(PressKeyConfig));



	//////////////////////////////////////////////////////////////////////////////////
	// Set up navigation

	apTab->SetUserData(mpBKeyConfig);
	apTab->GetTabLabel()->SetUserData(mpChBInvertMouse);

	// Down
	mpChBInvertMouse->SetFocusNavigation(eUIArrow_Down, mpChBSmoothMouse);
	mpChBSmoothMouse->SetFocusNavigation(eUIArrow_Down, mpSMouseSensitivity);
	mpSMouseSensitivity->SetFocusNavigation(eUIArrow_Down, mpBKeyConfig);	
#ifdef USE_GAMEPAD
	mpSMouseSensitivity->SetFocusNavigation(eUIArrow_Down, mpChBGamepadInvertLook);	
	mpChBGamepadInvertLook->SetFocusNavigation(eUIArrow_Down, mpSGamepadLookSensitivity);
	mpSGamepadLookSensitivity->SetFocusNavigation(eUIArrow_Down, mpBKeyConfig);
#endif
	mpBKeyConfig->SetFocusNavigation(eUIArrow_Down, mpBOK);
	
	// Up
	mpChBSmoothMouse->SetFocusNavigation(eUIArrow_Up, mpChBInvertMouse);
	mpSMouseSensitivity->SetFocusNavigation(eUIArrow_Up, mpChBSmoothMouse);
	mpBKeyConfig->SetFocusNavigation(eUIArrow_Up, mpSMouseSensitivity);
#ifdef USE_GAMEPAD
	mpChBGamepadInvertLook->SetFocusNavigation(eUIArrow_Up, mpSMouseSensitivity);
	mpSGamepadLookSensitivity->SetFocusNavigation(eUIArrow_Up, mpChBGamepadInvertLook);
	mpBKeyConfig->SetFocusNavigation(eUIArrow_Up, mpSGamepadLookSensitivity);
#endif

	AddPadOptions(apTab); // AMFP-2026
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddPadOptions(cWidgetTab* apTab)
{
	// AMFP-2026: second column: layout, look acceleration, vertical look speed, dead zone.
	mpCBPadLayout = NULL; mpChBPadLookAccel = NULL; mpSPadLookY = NULL; mpLPadLookY = NULL; mpSPadDeadZone = NULL; mpLPadDeadZone = NULL;
#ifdef USE_GAMEPAD
	cVector3f vPos(300, 6 + 15 + 10, 0.1f);

	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("AMFP2026", "PadLayout"), apTab);
	mpCBPadLayout = mpGuiSet->CreateWidgetComboBox(cVector3f(0, pLabel->GetSize().y + 5, 0), cVector2f(160, 25), _W(""), pLabel);
	mpCBPadLayout->AddItem(kTranslate("AMFP2026", "PadLayoutClassic"));
	mpCBPadLayout->AddItem(kTranslate("AMFP2026", "PadLayoutModern"));
	SetUpInput(pLabel, mpCBPadLayout, false, kTranslate("AMFP2026", "PadLayoutTip"));
	vPos.y += pLabel->GetSize().y + 5 + mpCBPadLayout->GetSize().y + 15;

	mpChBPadLookAccel = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("AMFP2026", "PadLookAccel"), apTab);
	SetUpInput(NULL, mpChBPadLookAccel, false, kTranslate("AMFP2026", "PadLookAccelTip"));
	vPos.y += mpChBPadLookAccel->GetSize().y + 15;

	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("AMFP2026", "PadLookY"), apTab);
	mpSPadLookY = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0, pLabel->GetSize().y + 5, 0), cVector2f(100, 20), 0, pLabel);
	SetUpInput(pLabel, mpSPadLookY, false, kTranslate("AMFP2026", "PadLookYTip"));
	SetUpSlider(mpSPadLookY, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax, mfGamepadLookSensitivityStep, kGuiCallback(PadSlider_OnMove), &mpLPadLookY);
	vPos.y += mpSPadLookY->GetLocalPosition().y + mpSPadLookY->GetSize().y + 15;

	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("AMFP2026", "PadDeadZone"), apTab);
	mpSPadDeadZone = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, cVector3f(0, pLabel->GetSize().y + 5, 0), cVector2f(100, 20), 0, pLabel);
	SetUpInput(pLabel, mpSPadDeadZone, false, kTranslate("AMFP2026", "PadDeadZoneTip"));
	SetUpSlider(mpSPadDeadZone, 0.05f, 0.4f, 0.01f, kGuiCallback(PadSlider_OnMove), &mpLPadDeadZone);

	// Navigation: down the column; right from the left column's rows, left back.
	mpCBPadLayout->SetFocusNavigation(eUIArrow_Down, mpChBPadLookAccel);
	mpChBPadLookAccel->SetFocusNavigation(eUIArrow_Down, mpSPadLookY);
	mpSPadLookY->SetFocusNavigation(eUIArrow_Down, mpSPadDeadZone);
	mpSPadDeadZone->SetFocusNavigation(eUIArrow_Down, mpBOK);
	mpSPadDeadZone->SetFocusNavigation(eUIArrow_Up, mpSPadLookY);
	mpSPadLookY->SetFocusNavigation(eUIArrow_Up, mpChBPadLookAccel);
	mpChBPadLookAccel->SetFocusNavigation(eUIArrow_Up, mpCBPadLayout);
	mpChBInvertMouse->SetFocusNavigation(eUIArrow_Right, mpCBPadLayout);
	mpChBSmoothMouse->SetFocusNavigation(eUIArrow_Right, mpChBPadLookAccel);
	mpChBGamepadInvertLook->SetFocusNavigation(eUIArrow_Right, mpChBPadLookAccel);
	mpBKeyConfig->SetFocusNavigation(eUIArrow_Right, mpSPadDeadZone);
	mpCBPadLayout->SetFocusNavigation(eUIArrow_Left, mpChBInvertMouse);
	mpChBPadLookAccel->SetFocusNavigation(eUIArrow_Left, mpChBGamepadInvertLook);
#endif
}

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PadSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mpSPadLookY && mpLPadLookY) SetSliderLabelString(mpLPadLookY, GetSliderValue(mpSPadLookY, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax), mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax);
	if(mpSPadDeadZone && mpLPadDeadZone) SetSliderLabelString(mpLPadDeadZone, GetSliderValue(mpSPadDeadZone, 0.05f, 0.4f), 0.05f, 0.4f);
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PadSlider_OnMove);

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::AddSoundOptions(cWidgetTab* apTab)
{
	float fBorderSize = 15;
	cVector3f vPos(fBorderSize, 6 + fBorderSize + 10, 0.1f);

	/////////////////////////////
	// Sound Device selector
	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "SoundDevice"), apTab);
	vPos.y += pLabel->GetSize().y + 5;

	mpCBSndDevice = mpGuiSet->CreateWidgetComboBox(vPos, cVector2f(400, 25), _W(""), apTab);
	SetUpInput(pLabel, mpCBSndDevice, true, kTranslate("OptionsMenu", "SoundDeviceTip"));

	vPos.y += mpCBSndDevice->GetSize().y + 15;

	/////////////////////////////
	// Sound Master Volume
	pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("OptionsMenu", "Volume"), apTab);
	mpSVolume = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, vPos + cVector3f(0,pLabel->GetSize().y+5,0), cVector2f(100,20), 0, apTab);
	//mpSVolume->AddCallback(eGuiMessage_SliderMove, this, kGuiCallback(SoundSlider_OnMove));
	SetUpInput(pLabel, mpSVolume, false, kTranslate("OptionsMenu", "VolumeTip"));
	SetUpSlider(mpSVolume, mfVolumeMin, mfVolumeMax, mfVolumeStep, kGuiCallback(SoundSlider_OnMove), &mpLVolume);

	//mpLVolume = mpGuiSet->CreateWidgetLabel(cVector3f(mpSVolume->GetSize().x*0.5f,2,1), -1, _W(""), mpSVolume);
	//mpLVolume->SetTextAlign(eFontAlign_Center);

	mpCBSndDevice->SetFocusNavigation(eUIArrow_Down, mpSVolume);

	mpSVolume->SetFocusNavigation(eUIArrow_Up, mpCBSndDevice);
	mpSVolume->SetFocusNavigation(eUIArrow_Down, mpBOK);
	
	apTab->SetUserData(mpSVolume);
	apTab->GetTabLabel()->SetUserData(mpCBSndDevice);

	PopulateSoundDevices();
}

//-----------------------------------------------------------------------

// AMFP-2026: comfort values in the options' value dumps (initial / current)
static void AddComfortVars(cResourceVarsObject& aObj, const cLuxComfortValues& v)
{
	aObj.AddVarFloat("ComfortHeadBob", v.mfHeadBob);
	aObj.AddVarFloat("ComfortRoll", v.mfRoll);
	aObj.AddVarFloat("ComfortShake", v.mfShake);
	aObj.AddVarFloat("ComfortBlur", v.mfBlur);
	aObj.AddVarFloat("ComfortZoom", v.mfZoom);
	aObj.AddVarFloat("ComfortHeadSpin", v.mfHeadSpin);
	aObj.AddVarFloat("ComfortTurnSpeed", v.mfTurnSpeed);
	aObj.AddVarFloat("ComfortLanternSway", v.mfLanternSway);
	aObj.AddVarFloat("ComfortArmLag", v.mfArmLag);
	aObj.AddVarFloat("ComfortFov", v.mfFov);
	aObj.AddVarBool("ComfortCentreDot", v.mbCentreDot);
	aObj.AddVarBool("ComfortEdgeCue", v.mbEdgeCue);
	aObj.AddVarBool("ComfortSteadyView", v.mbSteadyView);
}

static void GetComfortVars(cResourceVarsObject& aObj, cLuxComfortValues& v)
{
	v.mfHeadBob = aObj.GetVarFloat("ComfortHeadBob");
	v.mfRoll = aObj.GetVarFloat("ComfortRoll");
	v.mfShake = aObj.GetVarFloat("ComfortShake");
	v.mfBlur = aObj.GetVarFloat("ComfortBlur");
	v.mfZoom = aObj.GetVarFloat("ComfortZoom");
	v.mfHeadSpin = aObj.GetVarFloat("ComfortHeadSpin");
	v.mfTurnSpeed = aObj.GetVarFloat("ComfortTurnSpeed");
	v.mfLanternSway = aObj.GetVarFloat("ComfortLanternSway");
	v.mfArmLag = aObj.GetVarFloat("ComfortArmLag");
	v.mfFov = aObj.GetVarFloat("ComfortFov");
	v.mbCentreDot = aObj.GetVarBool("ComfortCentreDot");
	v.mbEdgeCue = aObj.GetVarBool("ComfortEdgeCue");
	v.mbSteadyView = aObj.GetVarBool("ComfortSteadyView");
	v = LuxComfortSanitize(v);
}

//-----------------------------------------------------------------------

// Slider rows: 0-4 left column, 5-9 right column. Multipliers 0..1 (shown as %), FOV in degrees.
static const char* const gvComfortSliderKeys[10] = { "ComfortHeadBob", "ComfortRoll", "ComfortShake", "ComfortBlur", "ComfortZoom",
	"ComfortHeadSpin", "ComfortTurnSpeed", "ComfortLanternSway", "ComfortArmLag", "ComfortFov" };
static const char* const gvComfortCheckKeys[3] = { "ComfortCentreDot", "ComfortEdgeCue", "ComfortSteadyView" };

static float* ComfortSliderField(cLuxComfortValues& v, int i)
{
	float* vFields[10] = { &v.mfHeadBob, &v.mfRoll, &v.mfShake, &v.mfBlur, &v.mfZoom,
						   &v.mfHeadSpin, &v.mfTurnSpeed, &v.mfLanternSway, &v.mfArmLag, &v.mfFov };
	return vFields[i];
}
static bool* ComfortCheckField(cLuxComfortValues& v, int i)
{
	bool* vFields[3] = { &v.mbCentreDot, &v.mbEdgeCue, &v.mbSteadyView };
	return vFields[i];
}
static float ComfortSliderMin(int i) { return i == 9 ? kLuxFovMin : 0.0f; }
static float ComfortSliderMax(int i) { return i == 9 ? kLuxFovMax : 1.0f; }
static float ComfortSliderStep(int i) { return i == 9 ? 1.0f : 0.05f; }

void cLuxMainMenu_Options::AddComfortOptions(cWidgetTab* apTab)
{
	// AMFP-2026: Comfort tab (PLAN.md "Comfort pass"): a profile, the values behind it, extras.
	float fBorderSize = 15;
	cVector3f vPos(fBorderSize, 6 + fBorderSize + 4, 0.1f);

	cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(vPos, -1, kTranslate("AMFP2026", "ComfortProfile"), apTab);
	mpCBComfortProfile = mpGuiSet->CreateWidgetComboBox(vPos + cVector3f(pLabel->GetSize().x + 5, -2, 0), cVector2f(150, 25), _W(""), apTab);
	mpCBComfortProfile->AddItem(kTranslate("AMFP2026", "ComfortOriginal"));
	mpCBComfortProfile->AddItem(kTranslate("AMFP2026", "ComfortReduced"));
	mpCBComfortProfile->AddItem(kTranslate("AMFP2026", "ComfortComfort"));
	mpCBComfortProfile->AddItem(kTranslate("AMFP2026", "ComfortCustom"));
	mpCBComfortProfile->AddCallback(eGuiMessage_SelectionChange, this, kGuiCallback(ComfortProfile_OnChange));
	SetUpInput(pLabel, mpCBComfortProfile, false, kTranslate("AMFP2026", "ComfortProfileTip"));
	vPos.y += mpCBComfortProfile->GetSize().y + 14;

	const float fRowHeight = 30, fSliderX = 150, fColumnX = 290;
	for(int i = 0; i < 10; ++i)
	{
		cVector3f vRow = vPos + cVector3f(i < 5 ? 0 : fColumnX, (float)(i % 5) * fRowHeight, 0);
		pLabel = mpGuiSet->CreateWidgetLabel(vRow, -1, kTranslate("AMFP2026", gvComfortSliderKeys[i]), apTab);
		mpSComfort[i] = mpGuiSet->CreateWidgetSlider(eWidgetSliderOrientation_Horizontal, vRow + cVector3f(fSliderX - 10, 0, 0), cVector2f(110, 20), 0, apTab);
		SetUpSlider(mpSComfort[i], ComfortSliderMin(i), ComfortSliderMax(i), ComfortSliderStep(i), kGuiCallback(ComfortWidget_OnChange), &mpLComfort[i]);
		SetUpInput(pLabel, mpSComfort[i], false, kTranslate("AMFP2026", tString(gvComfortSliderKeys[i]) + "Tip"));
	}
	vPos.y += 5 * fRowHeight + 4;

	for(int i = 0; i < 3; ++i)
	{
		mpChBComfort[i] = mpGuiSet->CreateWidgetCheckBox(vPos, 0, kTranslate("AMFP2026", gvComfortCheckKeys[i]), apTab);
		mpChBComfort[i]->AddCallback(eGuiMessage_CheckChange, this, kGuiCallback(ComfortWidget_OnChange));
		SetUpInput(NULL, mpChBComfort[i], false, kTranslate("AMFP2026", tString(gvComfortCheckKeys[i]) + "Tip"));
		vPos.y += mpChBComfort[i]->GetSize().y + 8;
	}

	// Navigation: one chain, top to bottom, left column then right (left / right move sliders).
	iWidget* vOrder[14] = { mpCBComfortProfile, mpSComfort[0], mpSComfort[1], mpSComfort[2], mpSComfort[3], mpSComfort[4],
							mpSComfort[5], mpSComfort[6], mpSComfort[7], mpSComfort[8], mpSComfort[9],
							mpChBComfort[0], mpChBComfort[1], mpChBComfort[2] };
	for(int i = 0; i < 14; ++i)
	{
		vOrder[i]->SetFocusNavigation(eUIArrow_Down, i + 1 < 14 ? vOrder[i + 1] : (iWidget*)mpBOK);
		if(i > 0) vOrder[i]->SetFocusNavigation(eUIArrow_Up, vOrder[i - 1]);
	}
	apTab->GetTabLabel()->SetUserData(mpCBComfortProfile);
	RefreshComfortWidgets();
}

void cLuxMainMenu_Options::SetComfortValueLabel(int i)
{
	if(mpLComfort[i] == NULL) return;
	float fValue = *ComfortSliderField(mComfortEdit, i);
	if(i == 9) mpLComfort[i]->SetText(cString::ToStringW((float)cMath::RoundToInt(fValue), 0, true));
	else mpLComfort[i]->SetText(cString::ToStringW((float)cMath::RoundToInt(fValue * 100.0f), 0, true) + _W("%"));
}

void cLuxMainMenu_Options::RefreshComfortWidgets()
{
	if(mpCBComfortProfile == NULL) return;
	mbRefreshingComfort = true;
	for(int i = 0; i < 10; ++i)
	{
		SetSliderValue(mpSComfort[i], *ComfortSliderField(mComfortEdit, i), false, ComfortSliderMin(i), ComfortSliderMax(i));
		SetComfortValueLabel(i);
	}
	for(int i = 0; i < 3; ++i) mpChBComfort[i]->SetChecked(*ComfortCheckField(mComfortEdit, i), false);
	mpCBComfortProfile->SetSelectedItem(LuxComfortDetect(mComfortEdit), false, false);
	mbRefreshingComfort = false;
}

void cLuxMainMenu_Options::ReadComfortWidgets()
{
	for(int i = 0; i < 10; ++i)
	{
		float fValue = GetSliderValue(mpSComfort[i], ComfortSliderMin(i), ComfortSliderMax(i));
		*ComfortSliderField(mComfortEdit, i) = i == 9 ? (float)cMath::RoundToInt(fValue) : (float)cMath::RoundToInt(fValue * 20.0f) / 20.0f;
		SetComfortValueLabel(i);
	}
	for(int i = 0; i < 3; ++i) *ComfortCheckField(mComfortEdit, i) = mpChBComfort[i]->IsChecked();
}

bool cLuxMainMenu_Options::ComfortProfile_OnChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbSettingInitialValues || mbRefreshingComfort) return true;
	int lProfile = mpCBComfortProfile->GetSelectedItem();
	if(lProfile >= 0 && lProfile < eLuxComfort_Custom) mComfortEdit = LuxComfortProfile(lProfile);
	RefreshComfortWidgets();   // Custom: the values stay, the box shows what they are
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, ComfortProfile_OnChange);

bool cLuxMainMenu_Options::ComfortWidget_OnChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbSettingInitialValues || mbRefreshingComfort || mpCBComfortProfile == NULL) return true;
	ReadComfortWidgets();
	mbRefreshingComfort = true;
	mpCBComfortProfile->SetSelectedItem(LuxComfortDetect(mComfortEdit), false, false);
	mbRefreshingComfort = false;
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, ComfortWidget_OnChange);

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetInputValues(cResourceVarsObject& aObj)
{
	mbSettingInitialValues = true;
	////////////////////////////////
	// Game options
	{
		// Show hints
		mpChBShowSubtitles->SetChecked(aObj.GetVarBool("ShowSubtitles"),false);
		mpChBShowHints->SetChecked(aObj.GetVarBool("ShowHints"), false);
//		mpChBShowDeathHints->SetChecked(aObj.GetVarBool("ShowDeathHints"), false);

		mpChBShowCrosshair->SetChecked(aObj.GetVarBool("ShowCrosshair"), false);

		mpCBFocusIconStyle->SetSelectedItem(aObj.GetVarInt("FocusIconStyle"), false, false);
		if(mpCBFocusIconStyle->GetSelectedItem()==-1)
			mpCBFocusIconStyle->SetSelectedItem(0, false, true);
		GetComfortVars(aObj, mComfortEdit);
		RefreshComfortWidgets();
		mpChBShowControlsHud->SetChecked(aObj.GetVarBool("ShowControlsHud"), false);
		mpChBJournalToast->SetChecked(aObj.GetVarBool("JournalToast"), false);
		mpCBGuidance->SetSelectedItem(aObj.GetVarInt("Guidance"), false, false);
		mpCBAutoSave->SetSelectedItem(aObj.GetVarInt("AutoSave"), false, false);
		mpChBQuickTransitions->SetChecked(aObj.GetVarBool("QuickTransitions"), false);
		mpCBHudTextSize->SetSelectedItem(aObj.GetVarInt("HudTextSize"), false, false);
		mpChBFixGuiAspect->SetChecked(aObj.GetVarBool("FixGuiAspect"), false);
		mpChBFixMouseScale->SetChecked(aObj.GetVarBool("FixMouseScale"), false);
		mpChBReadableLoadingText->SetChecked(aObj.GetVarBool("ReadableLoadingText"), false);
		mpChBSmoothShadows->SetChecked(aObj.GetVarBool("SmoothShadows"), false);
		mpChBHDShadows->SetChecked(aObj.GetVarBool("HDShadows"), false);
		SetSliderValue(mpSFogAmount, aObj.GetVarFloat("FogAmount", 1.0f), false, 0, 1);
		SetSliderValue(mpSFogColor, aObj.GetVarFloat("FogColor", 1.0f), false, 0, 1);
		UpdateFogLabels();

		// Language
		{
			tString sLang = aObj.GetVarString("Language", gpBase->msDefaultGameLanguage);
			int lLangIndex=0;
			for(int i=0;i<(int)mvLangFiles.size();++i)
			{
				if(sLang==cString::To8Char(mvLangFiles[i]))
				{
					lLangIndex = i;
					break;
				}
			}
			mpCBLanguage->SetSelectedItem(lLangIndex, false, false);
		}
	}
#ifndef USE_ONLIVE
	////////////////////////////////
	// Graphics options
	{
		
		/////////////////////////
		// Resolution
		{
			int lCurrentMode = -1;
			bool bGenerateCallback=false;
			tVideoModeVec vVidModes;
			cPlatform::GetAvailableVideoModes(vVidModes, 32);

			cVector2f vCurrentResf = aObj.GetVarVector2f("Resolution");
			cVideoMode vCurrentRes = cVideoMode(aObj.GetVarInt("Display"), cVector2l((int)vCurrentResf.x, (int)vCurrentResf.y), -1, -1);

			// AMFP-2026: unit-tested de-duplication (LuxVideoModeList.h)
			LuxDedupVideoModes(vVidModes);

			mpCBResolution->ClearItems();
			for(size_t i=0;i<vVidModes.size();++i)
			{
				const cVideoMode& mode = vVidModes[i];
                tWString sRes;
                if (mode.isFullScreenDesktop())
                {
                    sRes = kTranslate("OptionsMenu", "FullScreenDesktop") + _W(" ") + cPlatform::GetDisplayName(mode.mlDisplay);
                }
                else
                {
					sRes = cString::ToStringW(mode.mvScreenSize.x) + _W("x") + cString::ToStringW(mode.mvScreenSize.y);
            	}
// Since the same resolution on display 0 will have the same text as display 1, this won't work 
//				if(mpCBResolution->HasItem(sRes))
//					continue;

				mpCBResolution->AddItem(sRes);
				mvScreenSizes.push_back(mode);

				if(mode==vCurrentRes)
					lCurrentMode = mpCBResolution->GetItemNum()-1;
			}
			if(lCurrentMode==-1)
			{
				tWString sRes = cString::ToStringW(vCurrentRes.mvScreenSize.x) + _W("x") + cString::ToStringW(vCurrentRes.mvScreenSize.y) + _W(" (Custom)");

				mpCBResolution->AddItem(sRes);
				mvScreenSizes.push_back(vCurrentRes);
				lCurrentMode = mpCBResolution->GetItemNum()-1;

				//lCurrentMode=0;
				//bGenerateCallback = true;
			}
			mpCBResolution->SetSelectedItem(lCurrentMode, true, false);
		}

		/////////////////////////
		// Fullscreen & vsync
		mpChBFullScreen->SetChecked(aObj.GetVarBool("FullScreen"), false);
		mpChBVSync->SetChecked(aObj.GetVarBool("VSync"), false);
		mpChBAdaptiveVSync->SetChecked(aObj.GetVarBool("AdaptiveVsync"), false);

		/////////////////////////
		// Texture quality and filtering
		{
			/////////////////////////////////
			// Texture Quality
			mpCBTextureSizeLevel->SetSelectedItem((mpCBTextureSizeLevel->GetItemNum()-1) - aObj.GetVarInt("TextureQuality"), true, false);
		
			/////////////////////////////////
			// Texture filtering
			tWStringVec vTexFilterStrings;
			vTexFilterStrings.push_back(kTranslate("OptionsMenu","Nearest"));
			vTexFilterStrings.push_back(kTranslate("OptionsMenu","Bilinear"));
			vTexFilterStrings.push_back(kTranslate("OptionsMenu","Trilinear"));

			mpCBTextureFilter->ClearItems();
			for(int i=0;i<(int)vTexFilterStrings.size();++i)
				mpCBTextureFilter->AddItem(vTexFilterStrings[i]);

			mpCBTextureFilter->SetSelectedItem(aObj.GetVarInt("TextureFilter"), true, false);

			/////////////////////////////////
			// Anisotropy
            mpCBAnisotropy->ClearItems();
			mpCBAnisotropy->AddItem(kTranslate("OptionsMenu","Off"));
			int lAnisoPow=2;
			for(int i=0; i<4; ++i)
			{
				cWidgetItem *pItem = mpCBAnisotropy->AddItem(cString::ToStringW(lAnisoPow)+_W("X"));
				lAnisoPow *= 2;
			}
			mpCBAnisotropy->SetSelectedItem(GetIndexFromAnisotropy(aObj.GetVarFloat("TextureAnisotropy")));
		}

		/////////////////////////
		// Smoothing
		{
			//Enabled
			mpChEdgeSmooth->SetChecked(aObj.GetVarBool("EdgeSmooth"), false);
		}

		/////////////////////////
		// Shadows & Parallax
		{
			mpChBShadows->SetChecked(aObj.GetVarBool("ShadowsActive"), false);

			tWStringVec vOptionStrings;
			vOptionStrings.push_back(kTranslate("OptionsMenu","Low"));
			vOptionStrings.push_back(kTranslate("OptionsMenu","Medium"));
			vOptionStrings.push_back(kTranslate("OptionsMenu","High"));

			mpCBShadowQuality->ClearItems();
			mpCBShadowRes->ClearItems();
			mpCBParallaxQuality->ClearItems();
			for(int i=0;i<(int)vOptionStrings.size();++i)
			{
				mpCBShadowQuality->AddItem(vOptionStrings[i]);
				mpCBShadowRes->AddItem(vOptionStrings[i]);
			}
			
			mpCBShadowQuality->SetSelectedItem(aObj.GetVarInt("ShadowQuality"), true, false);
			mpCBShadowRes->SetSelectedItem(aObj.GetVarInt("ShadowResolution"), true, false);

			mpCBParallaxQuality->AddItem(kTranslate("Launcher","Off"));
			mpCBParallaxQuality->AddItem(kTranslate("Launcher","On"));//Skipping medium since high and medium is really the same!
			
			int lParallax = aObj.GetVarBool("ParallaxEnabled")? 1 : 0;
			mpCBParallaxQuality->SetSelectedItem(lParallax, true, false);
		}

		/////////////////////////
		// Water
		{
			mpChBWorldReflection->SetChecked(aObj.GetVarBool("WorldReflection"), false); 
			mpChBRefraction->SetChecked(aObj.GetVarBool("Refraction"), false); 
		}

		/////////////////////////
		// SSAO
		{
			
			/////////////////////////////
			// Active
			mpChBSSAO->SetChecked(aObj.GetVarBool("SSAOActive"), false);

			/////////////////////////////
			// Samples
			int lCurrentSamples = aObj.GetVarInt("SSAONumOfSamples");
			mpCBSSAOSamples->SetSelectedItem(GetIndexFromSSAOSamples(lCurrentSamples), true, false);
			/*
			for(int i=0;i<(int)mpCBSSAOSamples->GetItemNum();++i)
			{
				cWidgetItem* pItem = mpCBSSAOSamples->GetItem(i);
				int lSamples = cString::ToInt(cString::To8Char(pItem->GetText()).c_str(), 0);
				if(lCurrentSamples == lSamples)
				{
					lCurrentSamplesIdx = i;
					break;
				}
			}
			*/

			/////////////////////////////
			// Resolution
			mpCBSSAOResolution->SetSelectedItem(aObj.GetVarInt("SSAOResolution"));
		}

		/////////////////
		// PostEffects
		{
			cLuxMapHandler* pMapHdlr = gpBase->mpMapHandler;
			cLuxPostEffectHandler *pPostEffects = gpBase->mpPostEffectHandler;
			// Bloom
			mpChBBloom->SetChecked(aObj.GetVarBool("BloomActive"), false);
			// ImageTrail
			mpChBImageTrail->SetChecked(aObj.GetVarBool("ImageTrailActive"), false); 
			// Sepia
			mpChBSepia->SetChecked(aObj.GetVarBool("SepiaActive"), false); 
			// RadialBlur
			mpChBRadialBlur->SetChecked(aObj.GetVarBool("RadialBlurActive"), false); 
			//Insanity
			mpChBColorGrading->SetChecked(aObj.GetVarBool("ColorGradingActive"), false); 
		}

		// Gamma
		float fGamma = aObj.GetVarFloat("Gamma");
		SetSliderValue(mpSGamma, fGamma, false, mfGammaMin, mfGammaMax);
		SetGammaLabelString(fGamma);
	}
#endif
	////////////////////////////////
	// Input
	mpChBInvertMouse->SetChecked(aObj.GetVarBool("InvertMouse"), false); 
	mpChBSmoothMouse->SetChecked(aObj.GetVarBool("SmoothMouse"), false); 

	float fSensitivity = aObj.GetVarFloat("MouseSensitivity");
	SetSliderValue(mpSMouseSensitivity, fSensitivity, false, mfMouseSensitivityMin, mfMouseSensitivityMax);
	SetSensitivityLabelString(fSensitivity);

#ifdef USE_GAMEPAD
	mpChBGamepadInvertLook->SetChecked(aObj.GetVarBool("GamepadInvertLook"), false);

	fSensitivity = aObj.GetVarFloat("GamepadLookSensitivity");
	SetSliderValue(mpSGamepadLookSensitivity, fSensitivity, false, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax);
	SetGamepadLookSensitivityLabelString(fSensitivity);
	if(mpCBPadLayout) // AMFP-2026
	{
		mpCBPadLayout->SetSelectedItem(aObj.GetVarInt("GamepadLayout"), false, false);
		mpChBPadLookAccel->SetChecked(aObj.GetVarBool("GamepadLookAccel"), false);
		SetSliderValue(mpSPadLookY, aObj.GetVarFloat("GamepadLookSensitivityY"), false, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax);
		SetSliderValue(mpSPadDeadZone, aObj.GetVarFloat("GamepadDeadZone"), false, 0.05f, 0.4f);
		PadSlider_OnMove(NULL, cGuiMessageData());
	}
#endif

	////////////////////////////////
	// Sound
#ifndef USE_ONLIVE
	float fVolume = aObj.GetVarFloat("SoundVolume");
	SetSliderValue(mpSVolume, fVolume, false, mfVolumeMin, mfVolumeMax);
	SetVolumeLabelString(fVolume);

	int lSndDev = aObj.GetVarInt("SoundDeviceID");
	int lSndDevIdx = -1;
	for(size_t i=0;i<mvSoundDevices.size();++i)
	{
		if(lSndDev==mvSoundDevices[i]->GetID())
		{
			lSndDevIdx = i;
			break;
		}
	}
	

	if(lSndDevIdx==-1)
        mpCBSndDevice->SetSelectedItem(mpCBSndDevice->GetItemNum()-1, true, false);
	else
		mpCBSndDevice->SetSelectedItem(lSndDevIdx, true, false);
#endif

	mbSettingInitialValues = false;
	UpdatePresetBox(); // AMFP-2026
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetUpInput(cWidgetLabel* apLabel, iWidget* apInput, bool abNeedsRestart, const tWString& asMessage)
{
	cLuxOption_ExtData* pData = AddOptionData(abNeedsRestart, asMessage);
	if(apLabel)
	{
		apLabel->SetUserData(pData);
		apLabel->AddCallback(eGuiMessage_MouseMove, this, kGuiCallback(Option_OnMouseOver));
		apLabel->AddCallback(eGuiMessage_GetUINavFocus, this, kGuiCallback(Option_OnMouseOver));
	}
	apInput->SetUserData(pData);
	apInput->AddCallback(eGuiMessage_MouseMove, this, kGuiCallback(Option_OnMouseOver));
	apInput->AddCallback(eGuiMessage_GetUINavFocus, this, kGuiCallback(Option_OnMouseOver));

	eGuiMessage message = eGuiMessage_LastEnum;
	switch(apInput->GetType())
	{
	case eWidgetType_CheckBox:
		message = eGuiMessage_CheckChange;
		break;
	case eWidgetType_ComboBox:
		message = eGuiMessage_SelectionChange;
		break;
	case eWidgetType_Slider:
		message = eGuiMessage_SliderMove;
		break;
	case eWidgetType_Button:
		message = eGuiMessage_ButtonPressed;
		break;
	}
	if(message!=eGuiMessage_LastEnum)
		apInput->AddCallback(message, this, kGuiCallback(Option_OnChangeValue));
}

//-----------------------------------------------------------------------

cLuxOption_ExtData* cLuxMainMenu_Options::AddOptionData(bool abNeedsRestart, const tWString& asMessage)
{
	mvOptionData.push_back(hplNew(cLuxOption_ExtData,(abNeedsRestart, asMessage)));
	return mvOptionData.back();
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetCurrentTipWidget(iWidget* apWidget)
{
	if(mpCurrentTipWidget==apWidget)
	{
		mbTipFadeRestart = true;
		return;
	}

	mbTipWidgetUpdated = true;
	mpCurrentTipWidget = apWidget;
}

//-----------------------------------------------------------------------


void cLuxMainMenu_Options::ApplyChanges()
{
	// Reset initial values on next enter
	mInitialValues.AddVarBool("InitialValuesSet", false);


	cLuxConfigHandler* pCfgHdr = gpBase->mpConfigHandler;
	///////////////////////////
	// Game
	{
		pCfgHdr->msLangFile = cString::To8Char(mvLangFiles[mpCBLanguage->GetSelectedItem()]);
		gpBase->mpMessageHandler->SetShowSubtitles(mpChBShowSubtitles->IsChecked());
		gpBase->mpHintHandler->SetActive(mpChBShowHints->IsChecked());
//		gpBase->mpPlayer->GetHelperDeath()->SetShowHint(mpChBShowDeathHints->IsChecked());

		gpBase->mpPlayer->SetShowCrosshair(mpChBShowCrosshair->IsChecked());

		gpBase->mpPlayer->SetFocusIconStyle((eLuxFocusIconStyle)mpCBFocusIconStyle->GetSelectedItem());
		gpBase->mpPlayer->SetComfort(mComfortEdit);
		gpBase->mpPlayer->SetShowControlsHud(mpChBShowControlsHud->IsChecked());
		gpBase->mpPlayer->SetShowJournalToast(mpChBJournalToast->IsChecked());
		gpBase->mpPlayer->SetGuidance(mpCBGuidance->GetSelectedItem());
		gpBase->mpSaveHandler->SetAutoSaveLevel(mpCBAutoSave->GetSelectedItem());
		gpBase->mpLoadScreenHandler->SetQuickTransitions(mpChBQuickTransitions->IsChecked());
		gpBase->mpPlayer->SetHudTextSize(mpCBHudTextSize->GetSelectedItem());
		cLuxConfigHandler *pCfg = gpBase->mpConfigHandler;
		pCfg->mbFixGuiAspect = mpChBFixGuiAspect->IsChecked();
		pCfg->mbFixMouseScale = mpChBFixMouseScale->IsChecked();
		pCfg->mbReadableLoadingText = mpChBReadableLoadingText->IsChecked();
		pCfg->mbSmoothShadows = mpChBSmoothShadows->IsChecked();
		pCfg->mbHDShadows = mpChBHDShadows->IsChecked();
		pCfg->mfFogAmount = GetSliderValue(mpSFogAmount, 0, 1);
		pCfg->mfFogColor = GetSliderValue(mpSFogColor, 0, 1);
		cWorld::SetFogAmount(pCfg->mfFogAmount);
		cWorld::SetFogSaturation(pCfg->mfFogColor);
	}

	
	///////////////////////////
	// Graphics
	{
		cGraphics* pGfx = gpBase->mpEngine->GetGraphics();
		cRenderSettings* pRenderSettings = gpBase->mpMapHandler->GetViewport()->GetRenderSettings();
		cMaterialManager* pMatMgr = gpBase->mpEngine->GetResources()->GetMaterialManager();

        const cVideoMode vidMode = mvScreenSizes[mpCBResolution->GetSelectedItem()];
		pCfgHdr->mvScreenSize = vidMode.mvScreenSize;
        pCfgHdr->mlDisplay = vidMode.mlDisplay;
		pCfgHdr->mbFullscreen = mpChBFullScreen->IsChecked();
		pCfgHdr->mbVSync = mpChBVSync->IsChecked();
		pCfgHdr->mbAdaptiveVSync = mpChBAdaptiveVSync->IsChecked();
		pGfx->GetLowLevel()->SetVsyncActive(pCfgHdr->mbVSync, pCfgHdr->mbAdaptiveVSync);
		pGfx->GetLowLevel()->SetGammaCorrection(GetGamma());

		// Parallax
		//int lParallax = (int)mpCBParallaxQuality->GetSelectedItem() - 1;
		//pCfgHdr->mlParallaxQuality = lParallax < 0  ? 0 : lParallax;
		//pCfgHdr->mbParallaxEnabled = lParallax <0 ? false : true;
		pCfgHdr->mbParallaxEnabled = (mpCBParallaxQuality->GetSelectedItem()==1);


		// Texture
		pCfgHdr->mlTextureQuality = (mpCBTextureSizeLevel->GetItemNum()-1) - mpCBTextureSizeLevel->GetSelectedItem();
		pCfgHdr->mlTextureFilter = mpCBTextureFilter->GetSelectedItem();
		pCfgHdr->mfTextureAnisotropy = GetAnisotropyFromIndex(mpCBAnisotropy->GetSelectedItem());

		pMatMgr->SetTextureAnisotropy(pCfgHdr->mfTextureAnisotropy);
		pMatMgr->SetTextureFilter((eTextureFilter)pCfgHdr->mlTextureFilter);
		
		// Shadows
		pCfgHdr->mbShadowsActive = mpChBShadows->IsChecked();
		pCfgHdr->mlShadowQuality = mpCBShadowQuality->GetSelectedItem();
		pCfgHdr->mlShadowRes = mpCBShadowRes->GetSelectedItem();

		// Water
		pCfgHdr->mbWorldReflection = mpChBWorldReflection->IsChecked();
		pCfgHdr->mbRefraction = mpChBRefraction->IsChecked();

		//Update the viewport stuff
		gpBase->mpMapHandler->UpdateViewportRenderProperties();

		/////////////////////////
		// Smoothing
		{
			//Enabled
			pCfgHdr->mbEdgeSmooth = mpChEdgeSmooth->IsChecked();
		}

		/////////////////////
		// PostEffects
		{
			cLuxMapHandler* pMapHdlr = gpBase->mpMapHandler;
			cLuxPostEffectHandler *pPostEffects = gpBase->mpPostEffectHandler;

			// Bloom
			pMapHdlr->GetPostEffect_Bloom()->SetDisabled(mpChBBloom->IsChecked()==false);
			// ImageTrail
			pMapHdlr->GetPostEffect_ImageTrail()->SetDisabled(mpChBImageTrail->IsChecked()==false);
			// Sepia
			pMapHdlr->GetPostEffect_Sepia()->SetDisabled(mpChBSepia->IsChecked()==false);
			// RadialBlur
			pMapHdlr->GetPostEffect_RadialBlur()->SetDisabled(mpChBRadialBlur->IsChecked()==false);
			//Insanity
			pMapHdlr->GetPostEffect_ColorGrading()->SetDisabled(mpChBColorGrading->IsChecked()==false);
		}

		// SSAO
		pCfgHdr->mbSSAOActive = mpChBSSAO->IsChecked();
		pCfgHdr->mlSSAOSamples = GetSSAOSamplesFromIndex(mpCBSSAOSamples->GetSelectedItem());
		pCfgHdr->mlSSAOResolution = mpCBSSAOResolution->GetSelectedItem();
	}
	

	//////////////////////////////
	// Input
	gpBase->mpInputHandler->SetInvertMouse(mpChBInvertMouse->IsChecked());
	gpBase->mpInputHandler->SetSmoothMouse(mpChBSmoothMouse->IsChecked());

	gpBase->mpInputHandler->SetMouseSensitivity(GetSensitivity());

#ifdef USE_GAMEPAD
	gpBase->mpInputHandler->SetGamepadLookSensitivity(GetGamepadLookSensitivity());
	gpBase->mpInputHandler->SetInvertGamepadLook(mpChBGamepadInvertLook->IsChecked());
	if(mpCBPadLayout) // AMFP-2026
	{
		gpBase->mpInputHandler->SetPadLayout(mpCBPadLayout->GetSelectedItem());
		gpBase->mpInputHandler->SetPadLookAccel(mpChBPadLookAccel->IsChecked());
		gpBase->mpInputHandler->SetGamepadLookSensitivityY(GetSliderValue(mpSPadLookY, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax));
		gpBase->mpInputHandler->SetPadDeadZone(GetSliderValue(mpSPadDeadZone, 0.05f, 0.4f));
	}
#endif

	/*
	/////////////////////////////
    // Sound
	gpBase->mpEngine->GetSound()->GetLowLevel()->SetVolume(GetVolume());
	cWidgetItem* pItem = mpCBSndDevice->GetItem(mpCBSndDevice->GetSelectedItem());
	if(pItem)
	{
		iSoundDeviceIdentifier* pSndDev = (iSoundDeviceIdentifier*)pItem->GetUserData();
		gpBase->mpConfigHandler->mlSoundDevID = pSndDev->GetID();
	}
	*/

	//////////////////////////////////////////////////////////////
	//--- REMOVED - Language is now loaded only at startup
	//if(gpBase->LoadLanguage(cString::To8Char(mvLangFiles[mpCBLanguage->GetSelectedItem()])))
	//	gpBase->mpMainMenu->RecreateGui();
}


//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetGammaLabelString(float afX)
{
	SetSliderLabelString(mpLGamma, afX, mfGammaMin, mfGammaMax);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetSensitivityLabelString(float afX)
{
	SetSliderLabelString(mpLMouseSensitivity, afX, mfMouseSensitivityMin, mfMouseSensitivityMax);
}

//-----------------------------------------------------------------------

#ifdef USE_GAMEPAD
void cLuxMainMenu_Options::SetGamepadLookSensitivityLabelString(float afX)
{
	SetSliderLabelString(mpLGamepadLookSensitivity, afX, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax);
}
#endif

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetVolumeLabelString(float afX)
{
	SetSliderLabelString(mpLVolume, afX*10.0f, mfVolumeMin*10.0f, mfVolumeMax*10.0f);
}

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::ChangeLanguage(iWidget* apWidget, const cGuiMessageData& aData)
{
	///////////////////////////////////////////////////////
	// --- REMOVED - Language is now loaded only at startup

	//mInitialValues.AddVarBool("SettingLanguage", true);

	//DumpCurrentValues(mCurrentValues);

	//gpBase->LoadLanguage(cString::To8Char(mvLangFiles[mpCBLanguage->GetSelectedItem()]));
	//gpBase->mpMainMenu->RecreateGui();

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, ChangeLanguage);

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::PopulateLanguageList()
{
	mpCBLanguage->ClearItems();
	mvLangFiles.clear();

	tWStringList lstLangs;
	tWString sPath = cString::To16Char(gpBase->msGameLanguageFolder);
	cPlatform::FindFilesInDir(lstLangs, sPath, _W("*.lang"));

	tWStringListIt it = lstLangs.begin();
	for(;it!=lstLangs.end();++it)
	{
		tWString sLang = *it;

		tWString sLangEntry = cString::ToLowerCaseW(cString::SubW(sLang, 0, 
																	cString::GetLastStringPosW(sLang, _W("."))));

		// AMFP-2026: a language with no name in the Languages lists (a translation mod installed
		// by unzipping) showed as a blank item; show its file name instead.
		tWString sName = kTranslate("Languages", cString::To8Char(sLangEntry));
		mpCBLanguage->AddItem(sName != _W("") ? sName : sLangEntry);
		mvLangFiles.push_back(sLang);
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::PopulateSoundDevices()
{
	iLowLevelSound* pLowLevelSound = gpBase->mpEngine->GetSound()->GetLowLevel();
	iSoundDeviceIdentifier* pCurSndDev = pLowLevelSound->GetCurrentSoundDevice();

	mpCBSndDevice->ClearItems();
	mvSoundDevices.clear();

	mvSoundDevices = pLowLevelSound->GetFilteredSoundDevices();
	if(mvSoundDevices.empty())
	{
		cWidgetItem* pItem = mpCBSndDevice->AddItem(pCurSndDev->GetName());
		pItem->SetUserData(pCurSndDev);
	}
	else
	{
		bool bCurrentDevFound = false;
		for(int i=0;i<(int)mvSoundDevices.size();++i)
		{
			iSoundDeviceIdentifier* pSndDev = mvSoundDevices[i];
			if(bCurrentDevFound==false && pSndDev==pCurSndDev)
				bCurrentDevFound = true;
			
			cWidgetItem* pItem = mpCBSndDevice->AddItem(pSndDev->GetName());
			pItem->SetUserData(pSndDev);
		}
		if(bCurrentDevFound==false)
		{
			cWidgetItem* pItem = mpCBSndDevice->AddItem("(Unsupported) " + pCurSndDev->GetName());
			pItem->SetUserData(pCurSndDev);
		}
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetUpSlider(cWidgetSlider* apSlider, float afMinValue, float afMaxValue, float afStepValue, tGuiCallbackFunc apCallback, cWidgetLabel** apValueDisplay)
{
	int lMaxValue = cMath::RoundToInt((afMaxValue-afMinValue)/afStepValue);
	apSlider->SetMaxValue(lMaxValue);
	apSlider->SetBarValueSize(cMath::RoundToInt(0.25f*(float)lMaxValue));

	if(apCallback)
	{
		apSlider->AddCallback(eGuiMessage_SliderMove, this, apCallback);
	}

	if(apValueDisplay)
	{
		cWidgetLabel* pLabel = mpGuiSet->CreateWidgetLabel(cVector3f(apSlider->GetSize().x*0.5f,2,1), -1, _W(""), apSlider);
		pLabel->SetTextAlign(eFontAlign_Center);

		*apValueDisplay = pLabel;
	}
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetSliderValue(cWidgetSlider* apSlider, float afValue, bool abGenCallback, float afMinValue, float afMaxValue)
{
	afValue = cMath::Clamp(afValue, afMinValue, afMaxValue);

	float fMaxSliderValue = (float) apSlider->GetMaxValue();
	float fRange = afMaxValue-afMinValue;

	int lValue = cMath::RoundToInt((afValue-afMinValue)*fMaxSliderValue/fRange);
	
	apSlider->SetValue(lValue, abGenCallback);
}

//-----------------------------------------------------------------------

float cLuxMainMenu_Options::GetSliderValue(cWidgetSlider* apSlider, float afMinValue, float afMaxValue)
{
	float fSliderRelValue = ((float)apSlider->GetValue())/(float)apSlider->GetMaxValue();
	float fRange = afMaxValue-afMinValue;

	return afMinValue + fRange*fSliderRelValue;
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetSliderLabelString(cWidgetLabel* apLabel, float afValue,
												float afMinValue, float afMaxValue,
												const tWString& asMin, const tWString& asMax)
{
	tWString sText;

	if(afValue<=afMinValue)
	{
		if(asMin.empty())
			afValue = afMinValue;
		else
			sText = asMin;
	}
	else if(afValue>=afMaxValue)
	{
		if(asMax.empty())
			afValue = afMaxValue;
		else
			sText = asMax;
	}
	
	if(sText.empty())
		sText = cString::ToStringW(afValue, 3, true);

	apLabel->SetText(sText);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::DumpInitialValues(cResourceVarsObject &aObj)
{
	////////////////////////////////
	// Game options
	{
		// Show hints
		aObj.AddVarBool("ShowHints", gpBase->mpHintHandler->IsActive());
		aObj.AddVarBool("ShowDeathHints", gpBase->mpPlayer->GetHelperDeath()->ShowHint());
		aObj.AddVarBool("ShowSubtitles", gpBase->mpMessageHandler->ShowSubtitles());

		aObj.AddVarBool("ShowCrosshair", gpBase->mpPlayer->GetShowCrosshair());
		aObj.AddVarInt("FocusIconStyle", gpBase->mpPlayer->GetFocusIconStyle());
		AddComfortVars(aObj, gpBase->mpPlayer->GetComfort());
		aObj.AddVarBool("ShowControlsHud", gpBase->mpPlayer->GetShowControlsHud());
		aObj.AddVarBool("JournalToast", gpBase->mpPlayer->GetShowJournalToast());
		aObj.AddVarInt("Guidance", gpBase->mpPlayer->GetGuidance());
		aObj.AddVarInt("AutoSave", gpBase->mpSaveHandler->GetAutoSaveLevel());
		aObj.AddVarBool("QuickTransitions", gpBase->mpLoadScreenHandler->GetQuickTransitions());
		aObj.AddVarInt("HudTextSize", gpBase->mpPlayer->GetHudTextSize());
		aObj.AddVarBool("FixGuiAspect", gpBase->mpConfigHandler->mbFixGuiAspect);
		aObj.AddVarBool("FixMouseScale", gpBase->mpConfigHandler->mbFixMouseScale);
		aObj.AddVarBool("ReadableLoadingText", gpBase->mpConfigHandler->mbReadableLoadingText);
		aObj.AddVarBool("SmoothShadows", gpBase->mpConfigHandler->mbSmoothShadows);
		aObj.AddVarBool("HDShadows", gpBase->mpConfigHandler->mbHDShadows);
		aObj.AddVarFloat("FogAmount", gpBase->mpConfigHandler->mfFogAmount);
		aObj.AddVarFloat("FogColor", gpBase->mpConfigHandler->mfFogColor);

		// Language
		aObj.AddVarString("Language", gpBase->mpConfigHandler->msLangFile);
	}
	////////////////////////////////
	// Graphics options
	{
		/////////////////////////
		// Resolution
		const cVector2l& vResolution = gpBase->mpConfigHandler->mvScreenSize;
		cVector2f vResolutionf = cVector2f((float)vResolution.x, (float)vResolution.y);
		aObj.AddVarVector2f("Resolution", vResolutionf);
        aObj.AddVarInt("Display", gpBase->mpConfigHandler->mlDisplay);

		/////////////////////////
		// Fullscreen & vsync
		aObj.AddVarBool("FullScreen", gpBase->mpConfigHandler->mbFullscreen);
		aObj.AddVarBool("VSync", gpBase->mpConfigHandler->mbVSync);
		aObj.AddVarBool("AdaptiveVsync", gpBase->mpConfigHandler->mbAdaptiveVSync);
		
		/////////////////////////
		// Texture quality and filtering
		aObj.AddVarInt("TextureQuality", gpBase->mpConfigHandler->mlTextureQuality);
		aObj.AddVarInt("TextureFilter", gpBase->mpConfigHandler->mlTextureFilter);
		aObj.AddVarFloat("TextureAnisotropy", gpBase->mpConfigHandler->mfTextureAnisotropy);

		/////////////////////////
		// Smoothing
		aObj.AddVarBool("EdgeSmooth", gpBase->mpConfigHandler->mbEdgeSmooth);
		
		/////////////////////////
		// Shadows & Parallax
		aObj.AddVarBool("ShadowsActive", gpBase->mpConfigHandler->mbShadowsActive);
		aObj.AddVarInt("ShadowQuality", gpBase->mpConfigHandler->mlShadowQuality);
		aObj.AddVarInt("ShadowResolution", gpBase->mpConfigHandler->mlShadowRes);
		aObj.AddVarBool("ParallaxEnabled", gpBase->mpConfigHandler->mbParallaxEnabled);
		aObj.AddVarInt("ParallaxQuality", gpBase->mpConfigHandler->mlParallaxQuality);

		/////////////////////////
		// Water
		aObj.AddVarBool("WorldReflection", gpBase->mpConfigHandler->mbWorldReflection);
		aObj.AddVarBool("Refraction", gpBase->mpConfigHandler->mbRefraction);
		
		/////////////////////////
		// SSAO
		aObj.AddVarBool("SSAOActive", gpBase->mpConfigHandler->mbSSAOActive);
		aObj.AddVarInt("SSAONumOfSamples", gpBase->mpConfigHandler->mlSSAOSamples);
		aObj.AddVarInt("SSAOResolution", gpBase->mpConfigHandler->mlSSAOResolution);

		/////////////////
		// PostEffects
		cLuxMapHandler* pMapHdlr = gpBase->mpMapHandler;
		cLuxPostEffectHandler *pPostEffects = gpBase->mpPostEffectHandler;
		aObj.AddVarBool("BloomActive", pMapHdlr->GetPostEffect_Bloom()->IsDisabled()==false);
		aObj.AddVarBool("ImageTrailActive", pMapHdlr->GetPostEffect_ImageTrail()->IsDisabled()==false);
		aObj.AddVarBool("SepiaActive", pMapHdlr->GetPostEffect_Sepia()->IsDisabled()==false);
		aObj.AddVarBool("RadialBlurActive", pMapHdlr->GetPostEffect_RadialBlur()->IsDisabled()==false);
		aObj.AddVarBool("ColorGradingActive", pMapHdlr->GetPostEffect_ColorGrading()->IsDisabled()==false);


		///////////////////
		// Gamma
		aObj.AddVarFloat("Gamma", gpBase->mpEngine->GetGraphics()->GetLowLevel()->GetGammaCorrection());
	}

	////////////////////////////////
	// Input
	aObj.AddVarBool("InvertMouse", gpBase->mpInputHandler->GetInvertMouse());
	aObj.AddVarBool("SmoothMouse", gpBase->mpInputHandler->GetSmoothMouse());
	aObj.AddVarFloat("MouseSensitivity", gpBase->mpInputHandler->GetMouseSensitivity());

#ifdef USE_GAMEPAD
	aObj.AddVarBool("GamepadInvertLook", gpBase->mpInputHandler->GetInvertGamepadLook());
	aObj.AddVarFloat("GamepadLookSensitivity", gpBase->mpInputHandler->GetGamepadLookSensitivity());
	aObj.AddVarInt("GamepadLayout", gpBase->mpInputHandler->GetPadLayout());
	aObj.AddVarBool("GamepadLookAccel", gpBase->mpInputHandler->GetPadLookAccel());
	aObj.AddVarFloat("GamepadLookSensitivityY", gpBase->mpInputHandler->GetGamepadLookSensitivityY());
	aObj.AddVarFloat("GamepadDeadZone", gpBase->mpInputHandler->GetPadDeadZone());
#endif

	////////////////////////////////
	// Sound
	aObj.AddVarFloat("SoundVolume", gpBase->mpEngine->GetSound()->GetLowLevel()->GetVolume());
	aObj.AddVarInt("SoundDeviceID", gpBase->mpConfigHandler->mlSoundDevID);
}

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::DumpCurrentValues(cResourceVarsObject &aObj)
{
	////////////////////////////////
	// Game options
	{
		aObj.AddVarBool("ShowHints",		mpChBShowHints->IsChecked());
//		aObj.AddVarBool("ShowDeathHints",	mpChBShowDeathHints->IsChecked());
		aObj.AddVarBool("ShowSubtitles",	mpChBShowSubtitles->IsChecked());

		aObj.AddVarBool("ShowCrosshair",	mpChBShowCrosshair->IsChecked());
		aObj.AddVarInt("FocusIconStyle",	mpCBFocusIconStyle->GetSelectedItem());
		AddComfortVars(aObj, mComfortEdit);
		aObj.AddVarBool("ShowControlsHud",	mpChBShowControlsHud->IsChecked());
		aObj.AddVarBool("JournalToast",	mpChBJournalToast->IsChecked());
		aObj.AddVarInt("Guidance",	mpCBGuidance->GetSelectedItem());
		aObj.AddVarInt("AutoSave",	mpCBAutoSave->GetSelectedItem());
		aObj.AddVarBool("QuickTransitions",	mpChBQuickTransitions->IsChecked());
		aObj.AddVarInt("HudTextSize",	mpCBHudTextSize->GetSelectedItem());
		aObj.AddVarBool("FixGuiAspect",	mpChBFixGuiAspect->IsChecked());
		aObj.AddVarBool("FixMouseScale",	mpChBFixMouseScale->IsChecked());
		aObj.AddVarBool("ReadableLoadingText",	mpChBReadableLoadingText->IsChecked());
		aObj.AddVarBool("SmoothShadows",	mpChBSmoothShadows->IsChecked());
		aObj.AddVarBool("HDShadows",	mpChBHDShadows->IsChecked());
		aObj.AddVarFloat("FogAmount",	GetSliderValue(mpSFogAmount, 0, 1));
		aObj.AddVarFloat("FogColor",	GetSliderValue(mpSFogColor, 0, 1));

		aObj.AddVarString("Language",		cString::To8Char(mvLangFiles[mpCBLanguage->GetSelectedItem()]));
	}

	////////////////////////////////
	// Graphics options
	{
		/////////////////////////
		// Resolution
		const cVideoMode& vResolution = mvScreenSizes[mpCBResolution->GetSelectedItem()];
		cVector2f vResolutionf = cVector2f((float)vResolution.mvScreenSize.x, (float)vResolution.mvScreenSize.y);
		aObj.AddVarVector2f("Resolution", vResolutionf);
        aObj.AddVarInt("Display", vResolution.mlDisplay); 

		/////////////////////////
		// Fullscreen & vsync
		aObj.AddVarBool("FullScreen",	mpChBFullScreen->IsChecked());
		aObj.AddVarBool("VSync",		mpChBVSync->IsChecked());
		
		/////////////////////////
		// Texture quality and filtering
		aObj.AddVarInt("TextureQuality", (mpCBTextureSizeLevel->GetItemNum()-1) - mpCBTextureSizeLevel->GetSelectedItem());
		aObj.AddVarInt("TextureFilter", mpCBTextureFilter->GetSelectedItem());
		aObj.AddVarFloat("TextureAnisotropy", GetAnisotropyFromIndex(mpCBAnisotropy->GetSelectedItem()));

		/////////////////////////
		// Smoothing
		aObj.AddVarBool("EdgeSmooth", mpChEdgeSmooth->IsChecked());
		
		/////////////////////////
		// Shadows & Parallax
		aObj.AddVarBool("ShadowsActive", mpChBShadows->IsChecked());
		aObj.AddVarInt("ShadowQuality",  mpCBShadowQuality->GetSelectedItem());
		aObj.AddVarInt("ShadowResolution", mpCBShadowRes->GetSelectedItem());
		aObj.AddVarBool("ParallaxEnabled", mpCBParallaxQuality->GetSelectedItem()==1);
		//aObj.AddVarInt("ParallaxQuality",  mpCBParallaxQuality->GetSelectedItem()-1);

		/////////////////////////
		// Water
		aObj.AddVarBool("WorldReflection", mpChBWorldReflection->IsChecked());
		aObj.AddVarBool("Refraction", mpChBRefraction->IsChecked());
		
		/////////////////////////
		// SSAO
		aObj.AddVarBool("SSAOActive", mpChBSSAO->IsChecked());
		aObj.AddVarInt("SSAONumOfSamples", GetSSAOSamplesFromIndex(mpCBSSAOSamples->GetSelectedItem()));
		aObj.AddVarInt("SSAOResolution", mpCBSSAOResolution->GetSelectedItem());

		/////////////////
		// PostEffects
		aObj.AddVarBool("BloomActive", mpChBBloom->IsChecked());
		aObj.AddVarBool("ImageTrailActive", mpChBImageTrail->IsChecked());
		aObj.AddVarBool("SepiaActive", mpChBSepia->IsChecked());
		aObj.AddVarBool("RadialBlurActive", mpChBRadialBlur->IsChecked());
		aObj.AddVarBool("ColorGradingActive", mpChBColorGrading->IsChecked());

		///////////////////
		// Gamma
		aObj.AddVarFloat("Gamma", GetGamma());
	}

	////////////////////////////////
	// Input
	aObj.AddVarBool("InvertMouse", mpChBInvertMouse->IsChecked());
	aObj.AddVarBool("SmoothMouse", mpChBSmoothMouse->IsChecked());
	aObj.AddVarFloat("MouseSensitivity", GetSensitivity());

#ifdef USE_GAMEPAD
	aObj.AddVarBool("GamepadInvertLook", mpChBGamepadInvertLook->IsChecked());
	aObj.AddVarFloat("GamepadLookSensitivity", GetGamepadLookSensitivity());
	if(mpCBPadLayout)
	{
		aObj.AddVarInt("GamepadLayout", mpCBPadLayout->GetSelectedItem());
		aObj.AddVarBool("GamepadLookAccel", mpChBPadLookAccel->IsChecked());
		aObj.AddVarFloat("GamepadLookSensitivityY", GetSliderValue(mpSPadLookY, mfGamepadLookSensitivityMin, mfGamepadLookSensitivityMax));
		aObj.AddVarFloat("GamepadDeadZone", GetSliderValue(mpSPadDeadZone, 0.05f, 0.4f));
	}
#endif

	////////////////////////////////
	// Sound
	aObj.AddVarFloat("SoundVolume", GetVolume());
	cWidgetItem* pItem = mpCBSndDevice->GetItem(mpCBSndDevice->GetSelectedItem());
	int lDevID=-1;
	if(pItem)
	{
		iSoundDeviceIdentifier* pSndDev = (iSoundDeviceIdentifier*)pItem->GetUserData();
		lDevID = pSndDev->GetID();
	}

	aObj.AddVarInt("SoundDeviceID", lDevID);			
}


//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// CALLBACKS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::Window_OnUpdate(iWidget* apWidget, const cGuiMessageData& aData)
{
	///////////////////////////////////////////////////
	// If there is a popup active, dont update tips
	mGlyphOK.Update(gpBase->mpInputHandler->IsGamepadMode()); // AMFP-2026
	mGlyphCancel.Update(gpBase->mpInputHandler->IsGamepadMode());

	if(mpGuiSet->PopUpIsActive())
		return true;

	////////////////////////////////////////////////////
	// Update Tip label fade
	cColor labelCol = mpLTip->GetDefaultFontColor();
	if(mbTipFadeRestart)
	{
		if(mbTipTextReset)
		{
			mbTipTextReset = false;
			mpLTip->SetScrollOffset(0);
		}
		labelCol = labelCol + cColor(0, aData.mfVal*3);
		if(labelCol.a>=1.0f)
		{
			labelCol.a = 1.0f;
			mbTipFadeRestart = false;
		}
		mpLTip->SetDefaultFontColor(labelCol);
	}
	else
	{
		if(labelCol.a>0.0f)
		{
			mpLTip->SetDefaultFontColor(labelCol-cColor(0, aData.mfVal*0.8f));
		}
		else if(mbTipTextReset==false)
		{
			mbTipTextReset = true;
		}
	}
    
	///////////////////////////////////////////////////
	// Update Tip label text
	
	if(mbTipWidgetUpdated)
	{
		mbTipWidgetUpdated = false;

		if(mpCurrentTipWidget && mpCurrentTipWidget->GetUserData())
		{
			cLuxOption_ExtData* pData = (cLuxOption_ExtData*)mpCurrentTipWidget->GetUserData();
			tWString sRestart = pData->mbNeedsRestart? _W(" (") + kTranslate("OptionsMenu", "ReqRestart") + _W(")"): _W("");

			mpLTip->SetText(pData->msMessage + sRestart);
		}
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, Window_OnUpdate);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::Option_OnMouseOver(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(apWidget->GetUserData()==NULL)
		return true;

    SetCurrentTipWidget(apWidget);

	/////////////
	// Make sure the focused widget is visible
	if(aData.mMessage == eGuiMessage_GetUINavFocus)
	{
		iWidget* pParent = apWidget->GetParent();

		if(pParent)
		{
			iWidget* pParent2 = pParent->GetParent();
			cWidgetFrame* pFrame = dynamic_cast<cWidgetFrame*>(pParent2);

			if(pFrame == NULL
			&& pParent2 != NULL)
			{
				pFrame = dynamic_cast<cWidgetFrame*>(pParent2->GetParent());
			}

			if(pFrame)
			{
				cVector3f vFramePos = pFrame->GetGlobalPosition();
				cVector3f vWidgedPos = apWidget->GetGlobalPosition();
				cVector3f vScrollAmount = pFrame->GetScrollAmount();
				cVector3f vScrollPos = vWidgedPos + vScrollAmount - vFramePos;
				vScrollPos.y -= 150;
				pFrame->ScrollToPosition(cVector2f(vScrollPos.x, vScrollPos.y));
			}
		}
	}
	else
	{
		mpGuiSet->SetFocusedWidget(apWidget);
	}

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, Option_OnMouseOver);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::Option_OnChangeValue(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mbSettingInitialValues)
		return true;

	if(apWidget->GetUserData())
	{
		cLuxOption_ExtData* pData = (cLuxOption_ExtData*)apWidget->GetUserData();
		if(pData->mbNeedsRestart)
			gpBase->mpConfigHandler->SetGameNeedsRestart();
	}
	if(mbApplyingPreset == false && apWidget != mpCBPreset) UpdatePresetBox(); // AMFP-2026
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, Option_OnChangeValue);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::GammaSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fGamma = GetGamma();
	SetGammaLabelString(fGamma);

	gpBase->mpEngine->GetGraphics()->GetLowLevel()->SetGammaCorrection(fGamma);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, GammaSlider_OnMove);

//-----------------------------------------------------------------------

// AMFP-2026: fog sliders show percentages and change the fog at once (Cancel restores it).
void cLuxMainMenu_Options::UpdateFogLabels()
{
	cWidgetSlider* vSliders[] = { mpSFogAmount, mpSFogColor };
	cWidgetLabel* vLabels[] = { mpLFogAmount, mpLFogColor };
	for(int i = 0; i < 2; ++i)
	{
		if(vSliders[i] == NULL || vLabels[i] == NULL) continue;
		vLabels[i]->SetText(cString::ToStringW(cMath::RoundToInt(GetSliderValue(vSliders[i], 0, 1) * 100.0f)) + _W(" %"));
	}
}

bool cLuxMainMenu_Options::FogSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(mpSFogAmount == NULL || mpSFogColor == NULL) return true;
	cWorld::SetFogAmount(GetSliderValue(mpSFogAmount, 0, 1));
	cWorld::SetFogSaturation(GetSliderValue(mpSFogColor, 0, 1));
	UpdateFogLabels();
	if(mbSettingInitialValues == false && mbApplyingPreset == false) UpdatePresetBox();
	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, FogSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::MouseSensitivitySlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSensitivity = GetSensitivity();
	SetSensitivityLabelString(fSensitivity);

	gpBase->mpInputHandler->SetMouseSensitivity(fSensitivity);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, MouseSensitivitySlider_OnMove);

//-----------------------------------------------------------------------

#ifdef USE_GAMEPAD
bool cLuxMainMenu_Options::GamepadLookSensitivitySlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSensitivity = GetGamepadLookSensitivity();
	SetGamepadLookSensitivityLabelString(fSensitivity);

	gpBase->mpInputHandler->SetGamepadLookSensitivity(fSensitivity);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, GamepadLookSensitivitySlider_OnMove);
#endif

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::SoundSlider_OnMove(iWidget* apWidget, const cGuiMessageData& aData)
{
	float fSndVol = GetVolume();
	SetVolumeLabelString(fSndVol);

	cSound *pSound = gpBase->mpEngine->GetSound();

	pSound->GetLowLevel()->SetVolume(fSndVol);
	pSound->GetSoundHandler()->PlayGui("ui_use_sanity.ogg", false, 1);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, SoundSlider_OnMove);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PressToggleShowGfxOptions(iWidget* apWidget, const cGuiMessageData& aData)
{
	bool bBasicVisible = mpDBasicGfxOptions->IsVisible();
	tWString sText[] = { kTranslate("OptionsMenu", "BasicOptions"), kTranslate("OptionsMenu", "AdvancedOptions") };

	mpDBasicGfxOptions->SetVisible(bBasicVisible==false);
	mpDBasicGfxOptions->SetEnabled(bBasicVisible==false);

	mpDAdvancedGfxOptions->SetVisible(bBasicVisible);
	mpDAdvancedGfxOptions->SetEnabled(bBasicVisible);

	cWidgetTab* pTab = mpTabGraphics;

	if(bBasicVisible)
	{
		mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Up, mpChBRefraction);

		pTab->GetTabLabel()->SetUserData(mpBToggleShowGfxOptions);
	}
	else
	{
		mpBToggleShowGfxOptions->SetFocusNavigation(eUIArrow_Up, mpSGamma);

		pTab->GetTabLabel()->SetUserData(mpCBResolution);
	}

	apWidget->SetText(sText[bBasicVisible==false]);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PressToggleShowGfxOptions);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PressKeyConfig(iWidget* apWidget, const cGuiMessageData& aData)
{
	mbKeyConfigOpen = true;
	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_KeyConfig);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PressKeyConfig);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PressOK(iWidget* apWidget, const cGuiMessageData& aData)
{
	ApplyChanges();
	gpBase->SaveConfig();
	//If some major stuff (that needs restart) have been changed. Then say so!
	if(gpBase->mpConfigHandler->ShowRestartWarning(mpGuiSet, this, kGuiCallback(MessageBoxCallback))==false)
		gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PressOK);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::PressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	//Cancel any changes made.

	/////////////////////////////////////////////////////////////
	// --- REMOVED - Language is now loaded only at startup
	//if(gpBase->msCurrentLanguage!=mInitialValues.GetVarString("Language"))
	//{
	//	gpBase->LoadLanguage(mInitialValues.GetVarString("Language"));
	//	gpBase->mpMainMenu->RecreateGui();
	//}
	gpBase->mpEngine->GetGraphics()->GetLowLevel()->SetGammaCorrection(mInitialValues.GetVarFloat("Gamma"));
	gpBase->mpInputHandler->SetMouseSensitivity(mInitialValues.GetVarFloat("MouseSensitivity"));
#ifdef USE_GAMEPAD
	gpBase->mpInputHandler->SetGamepadLookSensitivity(mInitialValues.GetVarFloat("GamepadLookSensitivity"));
#endif
	gpBase->mpEngine->GetSound()->GetLowLevel()->SetVolume(mInitialValues.GetVarFloat("SoundVolume"));
	cWorld::SetFogAmount(mInitialValues.GetVarFloat("FogAmount", 1.0f)); // AMFP-2026: undo the live fog preview
	cWorld::SetFogSaturation(mInitialValues.GetVarFloat("FogColor", 1.0f));

	MessageBoxCallback(apWidget, aData);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, PressCancel);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::UIPressOK(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal != eUIButton_Clear || mpGuiSet->PopUpIsActive()) return false;
	return PressOK(apWidget, aData);
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, UIPressOK);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::UIPressCancel(iWidget* apWidget, const cGuiMessageData& aData)
{
	if(aData.mlVal == eUIButton_Secondary)
	{
		return PressCancel(apWidget, aData);
	}

	return false;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, UIPressCancel);


//-----------------------------------------------------------------------

void cLuxMainMenu_Options::OnSetActive(bool abX)
{
	// If the key config menu is open, dont touch anything. Else, set up initial values.
	if(abX)
	{
		SetTabNavigation(mpTabGame->GetParentTabFrame()->GetTabOnTop(), true);

		if(mbKeyConfigOpen==false)
		{
			if(mInitialValues.GetVarBool("SettingLanguage", false))
			{
				SetInputValues(mCurrentValues);
				mInitialValues.AddVarBool("SettingLanguage", false);
			}
			else
			{
				if(mInitialValues.GetVarBool("InitialValuesSet")==false)
					DumpInitialValues(mInitialValues);

				SetInputValues(mInitialValues);
				mInitialValues.AddVarBool("InitialValuesSet", true);
			}
		}
		else
			mbKeyConfigOpen = false;
	}

#ifdef USE_GAMEPAD
	if(mpShoulderHint[0])
	{
		mpShoulderHint[0]->SetVisible(gpBase->mpInputHandler->IsGamepadMode());
		mpShoulderHint[1]->SetVisible(gpBase->mpInputHandler->IsGamepadMode());
	}
#endif
}

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::MessageBoxCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	gpBase->mpMainMenu->SetWindowActive(eLuxMainMenuWindow_LastEnum);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, MessageBoxCallback);

//-----------------------------------------------------------------------

bool cLuxMainMenu_Options::TabFrame_OnPageChange(iWidget* apWidget, const cGuiMessageData& aData)
{
	cWidgetTabFrame* pTabFrame = static_cast<cWidgetTabFrame*>(apWidget);
	cWidgetTab* pTab = pTabFrame->GetTab(aData.mlVal);
	
	SetTabNavigation(pTab, true);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cLuxMainMenu_Options, TabFrame_OnPageChange);

//-----------------------------------------------------------------------

void cLuxMainMenu_Options::SetTabNavigation(cWidgetTab* apTab, bool abSetFocus)
{
	iWidget* pFirstWidget = static_cast<iWidget*>(apTab->GetTabLabel()->GetUserData());
	iWidget* pLastWidget = static_cast<iWidget*>(apTab->GetUserData());

	mpGuiSet->SetDefaultFocusNavWidget(pFirstWidget);
	if(abSetFocus)
		mpGuiSet->SetFocusedWidget(pFirstWidget);
	
	mpBOK->SetFocusNavigation(eUIArrow_Up, pLastWidget);
	mpBCancel->SetFocusNavigation(eUIArrow_Up, pLastWidget);
}

//-----------------------------------------------------------------------
