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

#include "LuxLoadScreenHandler.h"
#include "LuxConfigHandler.h"

#include "LuxHelpFuncs.h"
#include "LuxInputHandler.h"
#if USE_SDL2
#include <SDL2/SDL.h> // AMFP-2026: SDL_PumpEvents during long loads
#endif

//-----------------------------------------------------------------------

//-----------------------------------------------------------------------

// AMFP-2026: the stock label is dark brown at half alpha on light parchment (contrast
// ~1.9:1) or plain white on a light menu image (~1.6:1). On the parchment screens draw solid
// dark ink (~8.6:1); on the black loading-only screen a light fill inside a thin dark outline
// (the user's picks). [Text] ReadableLoadingText="false" restores the stock look.
// AMFP-2026: the engine calls this during map loads (cResources::SetLoadTickCallback)
static void LuxLoadTick(int alStage, int alDone, int alTotal)
{
	if(gpBase && gpBase->mpLoadScreenHandler) gpBase->mpLoadScreenHandler->OnLoadTick(alStage, alDone, alTotal);
}

static tWString LoadTimesFile() { return gpBase->msMapCachePath + _W("load_times.cfg"); }

static void DrawLoadingLabel(cGuiSet *apSet, const tWString& asText, iFontData *apFont, const cVector3f& avPos,
							 const cVector2f& avSize, const cColor& aStockColor, bool abOnParchment)
{
	if(gpBase->mpConfigHandler->mbReadableLoadingText == false)
	{
		apSet->DrawFont(asText, apFont, avPos, avSize, aStockColor, eFontAlign_Center);
		return;
	}
	float fAlpha = aStockColor.a > 0 ? cMath::Min(aStockColor.a * 2.0f, 1.0f) : 0;
	// 25 % larger than stock and a thin outline, so CJK strokes don't crowd together.
	cVector2f vSize = avSize * 1.25f;
	if(abOnParchment)
	{
		apSet->DrawFont(asText, apFont, avPos, vSize, cColor(0.23f, 0.13f, 0.06f, fAlpha), eFontAlign_Center);
		return;
	}
	float fO = cMath::Max(vSize.y * 0.035f, 0.6f);
	cColor outline(0.10f, 0.06f, 0.03f, fAlpha * 0.95f);
	for(int x = -1; x <= 1; ++x)
		for(int y = -1; y <= 1; ++y)
			if(x != 0 || y != 0)
				apSet->DrawFont(asText, apFont, avPos + cVector3f(x * fO, y * fO, -0.01f), vSize, outline, eFontAlign_Center);
	apSet->DrawFont(asText, apFont, avPos, vSize, cColor(0.96f, 0.93f, 0.86f, fAlpha), eFontAlign_Center);
}

/** AMFP-2026: one row of the tip text while the picture fades. The stock brown text kept its
 * colour while the parchment behind it faded to black, so half-way the two had the same
 * brightness and the text vanished, then came back on black: the move up looked broken
 * (worst where a heading lies over a picture's ink, e.g. "In Lily's Honour, a Banquet").
 * With Readable loading text the text turns light and gains a dark outline as the picture
 * fades (afFade 0 = picture fully shown, stock look; 1 = gone), so it never loses contrast. */
static void DrawTipRow(cGuiSet *apSet, const tWString& asText, iFontData *apFont, const cVector3f& avPos,
					   const cVector2f& avSize, const cColor& aStockColor, float afFade)
{
	if(gpBase->mpConfigHandler->mbReadableLoadingText == false || afFade <= 0)
	{
		apSet->DrawFont(asText, apFont, avPos, avSize, aStockColor);
		return;
	}
	float f = cMath::Min(afFade, 1.0f);
	float fO = cMath::Max(avSize.y * 0.04f, 0.6f);
	cColor outline(0.08f, 0.05f, 0.03f, aStockColor.a * f * 0.9f);
	for(int x = -1; x <= 1; ++x)
		for(int y = -1; y <= 1; ++y)
			if(x != 0 || y != 0)
				apSet->DrawFont(asText, apFont, avPos + cVector3f(x * fO, y * fO, -0.01f), avSize, outline);
	cColor light(0.93f, 0.86f, 0.74f, aStockColor.a);
	apSet->DrawFont(asText, apFont, avPos, avSize, cColor(aStockColor.r + (light.r - aStockColor.r) * f,
		aStockColor.g + (light.g - aStockColor.g) * f, aStockColor.b + (light.b - aStockColor.b) * f, aStockColor.a));
}

//////////////////////////////////////////////////////////////////////////
// CONSTRUCTORS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

cLuxLoadScreenHandler::cLuxLoadScreenHandler() : iLuxUpdateable("LuxLoadScreenHandler")
{
	///////////////////////////////
	//Get Engine
	mpGui = gpBase->mpEngine->GetGui();
	mpScene = gpBase->mpEngine->GetScene();
	mbShowPercent = false; mbProgressMenuScreen = false; mlLastProgressDraw = 0; mpMenuLoadImage = NULL; // AMFP-2026
	mbQuickTransitions = true; mbLoadDone = false; mbFastFade = false; mlSteadyFrames = 0; mfSteadyWait = 0; mbDevReleased = false;
	mpGraphics = gpBase->mpEngine->GetGraphics();

	///////////////////////////////
	//Setup GUI stuff
	mpGuiSkin = mpGui->CreateSkin("gui_main_menu.skin");
	mpGuiSet = mpGui->CreateSet("LoadScreen",mpGuiSkin);

	mvGuiSetCenterSize = cVector2f(800, 600);
	LuxCalcGuiSetScreenOffset(mvGuiSetCenterSize, mvGuiSetSize, mvGuiSetOffset);
	mvGuiSetStartPos = cVector3f(-mvGuiSetOffset.x,-mvGuiSetOffset.y,0);

	mpGuiSet->SetVirtualSize(mvGuiSetSize, -1000,1000, mvGuiSetOffset);
	mpGuiSet->SetActive(false);

	///////////////////////////////
	//Create Viewport
	mpViewport = mpScene->CreateViewport();
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);

	mpViewport->AddGuiSet(mpGuiSet);

	///////////////////////////////
	//Load graphics
	mpWhiteGfx = mpGui->CreateGfxFilledRect(cColor(1,1), eGuiMaterial_Alpha);
	mpCurrentImage = NULL;

	///////////////////////////////
	//Load config
	cConfigFile *pMenuCfg = gpBase->mpMenuCfg;

	mpFontDefault = NULL;

	mvLoadingFontSize = gpBase->mpMenuCfg->GetVector2f("LoadScreen","LoadingFontSize", 0);
	mLoadingFontColor = gpBase->mpMenuCfg->GetColor("LoadScreen","LoadingFontColor", cColor(1,0,0,1));
	mvTextFontSize = gpBase->mpMenuCfg->GetVector2f("LoadScreen","TextFontSize", 0);
	mTextFontColor = gpBase->mpMenuCfg->GetColor("LoadScreen","TextFontColor", cColor(1,1));
	mfLoadingY = gpBase->mpMenuCfg->GetFloat("LoadScreen","LoadingY", 0);
	mfTextWithImageY = gpBase->mpMenuCfg->GetFloat("LoadScreen","TextWithImageY", 0);
	mfTextAloneY = gpBase->mpMenuCfg->GetFloat("LoadScreen","TextAloneY", 0);
	mfImageY = gpBase->mpMenuCfg->GetFloat("LoadScreen","ImageY", 0);
	mfTextMaxWidth = gpBase->mpMenuCfg->GetFloat("LoadScreen","TextMaxWidth", 0);

	mfFadeOutTime = gpBase->mpMenuCfg->GetFloat("LoadScreen","FadeOutTime", 0);
	mfTextDurationMul = gpBase->mpMenuCfg->GetFloat("LoadScreen","TextDurationMul", 0);
}

//-----------------------------------------------------------------------

cLuxLoadScreenHandler::~cLuxLoadScreenHandler()
{
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::LoadFonts()
{
	tString sFontFile = gpBase->mpMenuCfg->GetString("LoadScreen","DefaultFont","");
	mpFontDefault = LoadFont(sFontFile);
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::OnStart()
{
	
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::Reset()
{
	msLoadTextCat = "";
	msLoadTextEntry = "";
	msLoadTextImage = "";
	mlTextRandomNum = 0;
	mlPrevTextNumBitFlags = 0;

	mfLoadingAlpha = 1.0f;
	mfAlpha =0;
	mfExtraTime=0;
	mState = eLuxLoadScreenState_LastEnum;

	msCurrentGameScreenTextEntry = "";

	msGameScreenEndSound = "";

	msCurrentGameScreenImage = "";

	if(mpCurrentImage)
	{
		mpGui->DestroyGfx(mpCurrentImage);
		mpCurrentImage = NULL;
		msCurrentImage = "";
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::Update(float afTimeStep)
{
	switch(mState)
	{
	case eLuxLoadScreenState_Game: UpdateGameState(afTimeStep); break;
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::OnEnterContainer(const tString& asOldContainer)
{
	gpBase->mpInputHandler->ChangeState(eLuxInputState_LoadScreen);

	mpViewport->SetActive(true);
	mpViewport->SetVisible(true);
	mpGuiSet->SetActive(true);
}

void cLuxLoadScreenHandler::OnLeaveContainer(const tString& asNewContainer)
{
	mpViewport->SetActive(false);
	mpViewport->SetVisible(false);
	mpGuiSet->SetActive(false);
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::OnDraw(float afFrameTime)
{
	switch(mState)
	{
	case eLuxLoadScreenState_Game: DrawGameState(afFrameTime); break;
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::GameScreenLoadDone(const tString& asEndSound ,float afLoadTime)
{
	/////////////////////////////
	// Init variables
	mfAlpha =1;
	mfExtraTime = 0;
	mfLoadingAlpha = 1.0f;
	mState = eLuxLoadScreenState_Game;
	mbLoadDone = true; // AMFP-2026
	mbFastFade = false;
	mlSteadyFrames = 0;
	mfSteadyWait = 0;
	mbDevReleased = false;
	msGameScreenEndSound = asEndSound;

	/////////////////////////////
	// Calculate extra time
	if(msCurrentGameScreenTextEntry!="")
	{
		tWString sLoadText = kTranslate(msLoadTextCat, msCurrentGameScreenTextEntry);
		float fTimeWanted = gpBase->mpHelpFuncs->GetStringDuration(sLoadText)*mfTextDurationMul;
		if(fTimeWanted > afLoadTime)
		{
			// AMFP-2026: the picture fade counts as reading time (3 s, or 1 s with Quick transitions)
			mfExtraTime = cMath::Max(1.0f, fTimeWanted - afLoadTime - (mbQuickTransitions ? 1.0f : 3.0f));
		}

		//Log("TimeTaken: %f TimeWanted: %f\n", afLoadTime,fTimeWanted);
	}
	else
	{
		mfExtraTime = 1.0f;
	}

	/////////////////////////////
	// Change State
	gpBase->mpEngine->GetUpdater()->SetContainer("LoadScreen");

}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::SetupLoadText(const tString& asCat, const tString& asEntry, int alRandomNum, const tString& asImage)
{
	if(msLoadTextCat == asCat && msLoadTextEntry==asEntry && msLoadTextImage == asImage && mlTextRandomNum == alRandomNum)
	{
		return;
	}

	msLoadTextCat = asCat;
	msLoadTextEntry = asEntry;
	msLoadTextImage = asImage;
	mlTextRandomNum = alRandomNum;
	mlPrevTextNumBitFlags = 0;
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawGameScreen()
{
	msCurrentGameScreenTextEntry = GetGameScreenTextEntry();
	msCurrentGameScreenImage = msLoadTextImage;

	mfLoadingAlpha = 1.0f;
	DrawGameScreen(gpBase->mpHelpFuncs->GetSet());

	gpBase->mpHelpFuncs->DrawSetToScreen();

}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawMenuScreen()
{
	tWString sLoading = LoadingText();

	cGuiSet *pSet = gpBase->mpHelpFuncs->GetSet();

	//////////////////////
	//Load Image (AMFP-2026: kept while the percentage redraws)
	cGuiGfxElement *pImage = mpMenuLoadImage ? mpMenuLoadImage : mpGui->CreateGfxTexture("menu_loading_screen.jpg", eGuiMaterial_Alpha, eTextureType_Rect);

	//////////////////////
	//Draw Image
	cVector2f vImageSize = pImage->GetImageSize();
	pSet->DrawGfx(pImage, cVector3f(400,300,0)- cVector3f(vImageSize.x/2.0f, vImageSize.y/2.0f, 0));
	
	//////////////////////
	//Draw Text
	cVector2f vSize(20);
	cVector3f vPos(400, 530,1);
	DrawLoadingLabel(pSet, sLoading, mpFontDefault, vPos, vSize, cColor(1,1), true);

	gpBase->mpHelpFuncs->DrawSetToScreen();

	//////////////////////
	//Destroy Image
	if(mbShowPercent && mbProgressMenuScreen) mpMenuLoadImage = pImage;
	else if(pImage != mpMenuLoadImage) mpGui->DestroyGfx(pImage);
}

//-----------------------------------------------------------------------

tWString cLuxLoadScreenHandler::LoadingText()
{
	tWString s = kTranslate("General", "Loading");
	if(mbShowPercent == false) return s;
	int lPct = mLoadProgress.Percent(cPlatform::GetApplicationTime());
	// "Loading (42%)...": the percentage goes before the translation's own trailing dots
	size_t lEnd = s.size();
	while(lEnd > 0 && (s[lEnd-1] == L'.' || s[lEnd-1] == 0x2026 || s[lEnd-1] == 0x3002 || s[lEnd-1] == L' ')) --lEnd;
	return s.substr(0, lEnd) + _W(" (") + cString::ToStringW((float)lPct, 0, true) + _W("%)") + s.substr(lEnd);
}

void cLuxLoadScreenHandler::BeginLoadProgress(const tString& asMapFile, bool abMenuScreen)
{
	msProgressMap = cString::SetFileExt(cString::GetFileName(asMapFile), "");
	float vExpected[eLuxLoadPhase_LastEnum];
	bool bKnown = false;
	cConfigFile cfg(LoadTimesFile());
	if(cfg.Load())
		for(int i = 0; i < eLuxLoadPhase_LastEnum; ++i)
		{
			vExpected[i] = cfg.GetFloat("Map_" + msProgressMap, "Phase" + cString::ToString(i), 0);
			bKnown = bKnown || vExpected[i] > 0;
		}
	mLoadProgress.Begin(bKnown ? vExpected : NULL, cPlatform::GetApplicationTime());
	mbShowPercent = true;
	mbProgressMenuScreen = abMenuScreen;
	mlLastProgressDraw = cPlatform::GetApplicationTime();
	cResources::SetLoadTickCallback(LuxLoadTick);
}

void cLuxLoadScreenHandler::SetLoadPhase(int alPhase)
{
	if(mLoadProgress.IsActive() == false) return;
	mLoadProgress.SetPhase(alPhase, cPlatform::GetApplicationTime());
	OnLoadTick(0, 0, 0);
}

void cLuxLoadScreenHandler::EndLoadProgress()
{
	if(mLoadProgress.IsActive() == false) return;
	cResources::SetLoadTickCallback(NULL);
	float vTaken[eLuxLoadPhase_LastEnum];
	mLoadProgress.Finish(cPlatform::GetApplicationTime(), vTaken);
	// Remember this map's phase times for the next estimate.
	cConfigFile cfg(LoadTimesFile());
	cfg.Load();
	for(int i = 0; i < eLuxLoadPhase_LastEnum; ++i)
		cfg.SetFloat("Map_" + msProgressMap, "Phase" + cString::ToString(i), vTaken[i]);
	cfg.Save();
	if(mpMenuLoadImage) { mpGui->DestroyGfx(mpMenuLoadImage); mpMenuLoadImage = NULL; }
	if(mbProgressMenuScreen) mbShowPercent = false;   // the game screen keeps 100% while it fades
}

void cLuxLoadScreenHandler::OnLoadTick(int alStage, int alDone, int alTotal)
{
	if(mLoadProgress.IsActive() == false) return;
	unsigned long lNow = cPlatform::GetApplicationTime();
	if(alStage == 1) { mLoadProgress.SetPhase(eLuxLoadPhase_Static, lNow); mLoadProgress.SetCount(alDone, alTotal); }
	else if(alStage == 2) { mLoadProgress.SetPhase(eLuxLoadPhase_Entities, lNow); mLoadProgress.SetCount(alDone, alTotal); }
	if(lNow - mlLastProgressDraw < 100) return;
	mlLastProgressDraw = lNow;
#if USE_SDL2
	SDL_PumpEvents(); // keeps Windows from calling a long load "Not responding"
#endif
	if(gpBase->mpConfigHandler->mbDevBridge) // dev runs: the shown value, for tools/dev checks
		Log("AMFP-2026: loading %d%% (phase %d)\n", mLoadProgress.Percent(lNow), mLoadProgress.GetPhase());
	if(mbProgressMenuScreen) DrawMenuScreen();
	else
	{
		mfLoadingAlpha = 1.0f;
		DrawGameScreen(gpBase->mpHelpFuncs->GetSet());
		gpBase->mpHelpFuncs->DrawSetToScreen();
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawBlankScreen()
{

}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::LoadUserConfig()
{
	mbQuickTransitions = gpBase->mpUserConfig->GetBool("Game", "QuickTransitions", true); // AMFP-2026
}

void cLuxLoadScreenHandler::SaveUserConfig()
{
	gpBase->mpUserConfig->SetBool("Game", "QuickTransitions", mbQuickTransitions);
}

void cLuxLoadScreenHandler::AnyKeyPressed()
{
	mbDevReleased = true; // AMFP-2026: [Dev] HoldLoadScreen
	// AMFP-2026: Quick transitions: the load is done, the player has read enough; go on.
	// Speed the fade up instead of cutting it: the text's height follows the fade, so setting it
	// to 0 made the text jump up in one step.
	if(mbQuickTransitions && mState == eLuxLoadScreenState_Game && mbLoadDone)
	{
		mbFastFade = true;
		mfExtraTime = 0;
	}
}

void cLuxLoadScreenHandler::ExitPressed()
{
	if(mState == eLuxLoadScreenState_Game)
	{
		mfExtraTime =0;
	}
	//Exit();
}

//-----------------------------------------------------------------------

//////////////////////////////////////////////////////////////////////////
// PRIVATE METHODS
//////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::Exit()
{
	mbShowPercent = false; // AMFP-2026
	mbLoadDone = false;
	mbFastFade = false;
	if(mpCurrentImage)
	{
		mpGui->DestroyGfx(mpCurrentImage);
		mpCurrentImage = NULL;
		msCurrentImage = "";
	}

	gpBase->mpEngine->GetUpdater()->SetContainer("Default");
	gpBase->mpInputHandler->ChangeState(eLuxInputState_Game);

	if(mState == eLuxLoadScreenState_Game)
	{
		gpBase->mpHelpFuncs->PlayGuiSoundData(msGameScreenEndSound, eSoundEntryType_Gui);
	}
}

//-----------------------------------------------------------------------

tString cLuxLoadScreenHandler::GetGameScreenTextEntry()
{
	if(msLoadTextCat == "" || msLoadTextEntry == "") return "";
	
	tString sEntry = msLoadTextEntry;
	if(mlTextRandomNum > 1)
	{
		int lNum = -1;
		int lIdx = cMath::RandRectl(0, mlTextRandomNum-1);
		// AMFP-2026: dev runs ([Dev] Bridge) always take the first tip, so screenshots and tours
		// see the same loading screen every time.
		if(gpBase->mpConfigHandler && gpBase->mpConfigHandler->mbDevBridge) { mlPrevTextNumBitFlags = 0; lIdx = 0; }
		for(int i=0; i<mlTextRandomNum; ++i)
		{
			if((cMath::GetFlagBit(lIdx) & mlPrevTextNumBitFlags)==0)
			{
				lNum = lIdx;
				break;
			}
			++lIdx; 
			if(lIdx >= mlTextRandomNum) lIdx =0;
		}

		//All area taken, just take random.
		if(lNum <0)
		{
			mlPrevTextNumBitFlags =0;
			lNum = cMath::RandRectl(0, mlTextRandomNum-1);
		}

		mlPrevTextNumBitFlags |= cMath::GetFlagBit(lNum);

		if(lNum <10)	sEntry += '0'+cString::ToString(lNum+1);
		else			sEntry += cString::ToString(lNum+1);
	}
	return sEntry;
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::LoadCurrentImage(const tString &asImage)
{
	if(mpCurrentImage && msCurrentImage == asImage) return;

	msCurrentImage = asImage;
	mpCurrentImage = mpGui->CreateGfxTexture(asImage, eGuiMaterial_Alpha, eTextureType_Rect);
}

//-----------------------------------------------------------------------


void cLuxLoadScreenHandler::UpdateGameState(float afTimeStep)
{
	////////////////////////////
	// LoadAlpha
	if(mfLoadingAlpha >0)
	{
		// AMFP-2026: [Dev] HoldLoadScreen: stay on the loaded, unfaded screen until a key, so a
		// capture sees the same frame in every run however fast the map loaded.
		if(gpBase->mpConfigHandler->mbDevHoldLoadScreen && mbDevReleased == false) return;
		// AMFP-2026: Quick transitions fade the picture in 1 s instead of 3 (reading time is kept below)
		// The first frames after a load are uneven (the whole load time as one step, then the
		// map's first GPU uploads; heavy maps hitch for a while), and the text's move up followed
		// them in steps. Hold until three frames in a row are under 50 ms, then fade; a frame
		// advances it by 1/30 s at most.
		if(mfSteadyWait < 2.0f && mlSteadyFrames < 3)
		{
			mfSteadyWait += cMath::Min(afTimeStep, 0.5f);
			if(afTimeStep > 0.05f) mlSteadyFrames = 0; else ++mlSteadyFrames;
			return;
		}
		float fStep = cMath::Min(afTimeStep, 1.0f / 30.0f);
		mfLoadingAlpha -= fStep*(mbFastFade ? 4.0f : (mbQuickTransitions ? 1.0f : 0.33f));
		if(mfLoadingAlpha<0)mfLoadingAlpha =0;
		return;
	}

	////////////////////////////
	// Update extra time
	if(mfExtraTime > 0)
	{
		mfExtraTime -= afTimeStep;
		return;
	}
	
	////////////////////////////
	// Alpha
    mfAlpha -= afTimeStep * (1.0f/mfFadeOutTime);
	if(mfAlpha<0)
	{
		mfAlpha =0;
		Exit();
	}
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawGameState(float afFrameTime)
{
	mpGuiSet->DrawGfx(mpWhiteGfx, cVector3f(mvGuiSetStartPos.x,mvGuiSetStartPos.y,-1), mvGuiSetSize, cColor(0, 1));

	DrawGameScreen(mpGuiSet);

	mpGuiSet->DrawGfx(mpWhiteGfx, cVector3f(mvGuiSetStartPos.x,mvGuiSetStartPos.y,40), mvGuiSetSize, cColor(0, 1.0f-mfAlpha));
}

//-----------------------------------------------------------------------

void cLuxLoadScreenHandler::DrawGameScreen(cGuiSet *apSet)
{
	//////////////////////
	//Load Image
	LoadCurrentImage(msCurrentGameScreenImage);

	//////////////////////
	//Draw Image
	if(mpCurrentImage)
	{
		cVector3f vPos(0,mfImageY, 0.5f);
		vPos.x = 400 - mpCurrentImage->GetImageSize().x/2.0f;

		apSet->DrawGfx(mpCurrentImage, vPos,-1, cColor(1,1,1,mfLoadingAlpha));
	}

	//////////////////////
	//Draw Text
	if(msCurrentGameScreenTextEntry != "")
	{
		///////////////////
		//Text
		tWStringVec vTextRows;
		mpFontDefault->GetWordWrapRows(mfTextMaxWidth, mvTextFontSize.y, mvTextFontSize, kTranslate(msLoadTextCat, msCurrentGameScreenTextEntry),&vTextRows);

		float fT = cMath::SmoothCurve(mfLoadingAlpha);
		float fY = mfTextWithImageY*fT + mfTextAloneY*(1.0f-fT);
		cVector3f vTextPos(400-mfTextMaxWidth/2,fY,1);
		for(size_t i=0; i<vTextRows.size(); ++i)
		{
			DrawTipRow(apSet, vTextRows[i], mpFontDefault, vTextPos, mvTextFontSize, mTextFontColor, 1.0f - fT); // AMFP-2026
			vTextPos.y += mvTextFontSize.y+2;
		}

		///////////////////
		//Loading
		tWString sLoading = LoadingText(); // AMFP-2026: with the percentage
		tWString sContinue = kTranslate("Game", "DeathPress");
		cVector3f vPos(400, mfLoadingY,1);
		
		float fLoadAlpha = cMath::Max(0.0f, mfLoadingAlpha);
		// AMFP-2026: Quick transitions: "Loading" fades out first, then the prompt fades in (no overlap)
		bool bPrompt = mbQuickTransitions && mbLoadDone && mState == eLuxLoadScreenState_Game;
		if(bPrompt) fLoadAlpha = cMath::Max(0.0f, 2.0f * mfLoadingAlpha - 1.0f);

		DrawLoadingLabel(apSet, sLoading, mpFontDefault, vPos, mvLoadingFontSize, cColor(mLoadingFontColor.r,mLoadingFontColor.g,mLoadingFontColor.b,mLoadingFontColor.a * fLoadAlpha), true);
		// AMFP-2026: Quick transitions: once loaded, any key continues (fades in as "Loading" fades)
		if(bPrompt)
			DrawLoadingLabel(apSet, kTranslate("AMFP2026", "LoadContinue"), mpFontDefault, vPos, mvLoadingFontSize,
				cColor(mLoadingFontColor.r,mLoadingFontColor.g,mLoadingFontColor.b,mLoadingFontColor.a * cMath::Min(1.0f, cMath::Max(0.0f, 1.0f - 2.0f * mfLoadingAlpha))), false); // light: the picture has faded to black
		//apSet->DrawFont(sContinue, mpFontDefault, vPos, mvLoadingFontSize, cColor(mLoadingFontColor.r,mLoadingFontColor.g,mLoadingFontColor.b,mLoadingFontColor.a * fContinueAlpha), eFontAlign_Center);
	}
	//////////////////////
	//Draw loading only
	else
	{
		tWString sLoading = LoadingText(); // AMFP-2026: with the percentage
		cVector3f vPos(400, 300-mvLoadingFontSize.y/2,1);

		DrawLoadingLabel(apSet, sLoading, mpFontDefault, vPos, mvLoadingFontSize, mLoadingFontColor, false);
	}
}

//-----------------------------------------------------------------------
