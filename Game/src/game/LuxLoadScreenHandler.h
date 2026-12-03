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

#ifndef LUX_LOAD_SCREEN_HANDLER_H
#define LUX_LOAD_SCREEN_HANDLER_H

//----------------------------------------------

#include "LuxBase.h"
#include "LuxLoadProgress.h" // AMFP-2026

enum eLuxLoadScreenState
{
	eLuxLoadScreenState_Game,
	eLuxLoadScreenState_LastEnum
};

//----------------------------------------

class cLuxLoadScreenHandler : public iLuxUpdateable
{
friend class cLuxLoadScreenHandler_SaveData;
public:
	cLuxLoadScreenHandler();
	~cLuxLoadScreenHandler();

	void LoadFonts();

	void OnStart();
	void Reset();

	void Update(float afTimeStep);

	void OnEnterContainer(const tString& asOldContainer);
	void OnLeaveContainer(const tString& asNewContainer);

	void OnDraw(float afFrameTime);

	/**
	* Called when game loading is done. Must be called after DrawGameScreen has been called!
	*/
	void GameScreenLoadDone(const tString& asEndSound, float afLoadTime);

	void DrawGameScreen();
	void DrawMenuScreen();
	void DrawBlankScreen();

	void ExitPressed();
	/** AMFP-2026: any key / button after a load (Quick transitions): continue now. */
	void AnyKeyPressed();
	bool GetQuickTransitions() const { return mbQuickTransitions; }
	void SetQuickTransitions(bool abX) { mbQuickTransitions = abX; }
	void LoadUserConfig();
	void SaveUserConfig();

	// AMFP-2026: loading percentage (LuxLoadProgress.h). Begin before a map load, phases from the
	// map handler, ticks from the engine (cResources::LoadTick); redraws at most every 100 ms.
	void BeginLoadProgress(const tString& asMapFile, bool abMenuScreen);
	void SetLoadPhase(int alPhase);
	void EndLoadProgress();
	void OnLoadTick(int alStage, int alDone, int alTotal);

	/////////////////////
	//Properties
	/**
	* If alRandomNum > 1, then it will randomize between 1 and alRandom for each LoadScreen giving entry the suffix XX (eg 01). If <=1 then no suffix is added
	*/
	void SetupLoadText(const tString& asCat, const tString& asEntry, int alRandomNum, const tString& asImage);

	const tString& GetLoadTextCat(){ return msLoadTextCat;}
	const tString& GetLoadTextEntry(){ return msLoadTextEntry;}
	const tString& GetLoadTextImage(){ return msLoadTextImage;}
	int GetLoadTextEntryRandomNum(){ return mlTextRandomNum; }

private:
	void Exit();
	tString GetGameScreenTextEntry();
	void LoadCurrentImage(const tString &asImage);

	void UpdateGameState(float afTimeStep);
	void DrawGameState(float afFrameTime);
	void DrawGameScreen(cGuiSet *apSet);
	tWString LoadingText();
	cLuxLoadProgress mLoadProgress;
	bool mbShowPercent;
	bool mbProgressMenuScreen;
	unsigned long mlLastProgressDraw;
	tString msProgressMap;
	cGuiGfxElement *mpMenuLoadImage;
	bool mbQuickTransitions;
	bool mbLoadDone;
	bool mbFastFade; // AMFP-2026: a key once loaded speeds the fade up (no jump)
	bool mbDevReleased; // AMFP-2026: a key released [Dev] HoldLoadScreen
	int mlSteadyFrames; // AMFP-2026: the fade starts once frames are steady again
	float mfSteadyWait;  // AMFP-2026: ... or after 2 s, on a machine that is never that fast

	//////////////////
	// Data
	cGui *mpGui;
	cScene *mpScene;
	cGraphics *mpGraphics;

	cViewport *mpViewport;
	cGuiSkin *mpGuiSkin;
	cGuiSet *mpGuiSet;

	cGuiGfxElement* mpWhiteGfx;

	cVector2f mvScreenSize;
	cVector2f mvGuiSetCenterSize;//Size of the part that is inside a 4:3 ratio!
	cVector2f mvGuiSetSize;
	cVector2f mvGuiSetOffset;
	cVector3f mvGuiSetStartPos;

	iFontData *mpFontDefault;

	cVector2f mvLoadingFontSize;
    cColor mLoadingFontColor;
	cVector2f mvTextFontSize;
    cColor mTextFontColor;
	float mfLoadingY;
	float mfTextWithImageY;
	float mfTextAloneY;
	float mfImageY;
	float mfTextMaxWidth;

	float mfFadeOutTime;
	float mfTextDurationMul;

	//////////////////
	// Variables
	cGuiGfxElement* mpCurrentImage;
	tString msCurrentImage;

	tString msLoadTextCat;
	tString msLoadTextEntry;
	tString msLoadTextImage;
	int mlTextRandomNum;
	int mlPrevTextNumBitFlags;

	tString msGameScreenEndSound;

	float mfLoadingAlpha;
    float mfAlpha;
	float mfExtraTime;
	eLuxLoadScreenState mState;
	tString msCurrentGameScreenTextEntry;
	tString msCurrentGameScreenImage;
};

//----------------------------------------------


#endif // LUX_LOAD_SCREEN_HANDLER_H
