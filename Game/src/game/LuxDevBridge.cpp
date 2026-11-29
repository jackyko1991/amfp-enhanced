/*
 * AMFP-2026: dev-only command bridge, see LuxDevBridge.h.
 */
#include "LuxDevBridge.h"
#include "LuxDevBridgeParse.h"

#include "LuxBase.h"
#include "LuxConfigHandler.h"
#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxPlayer.h"
#include "LuxEntity.h"
#include "LuxEffectHandler.h"
#include "LuxInputHandler.h"
#include "LuxMainMenu.h"

#include <cstdio>
#include <cstring>
#include <vector>
#include <SDL2/SDL.h>
#include <fstream>
#include <iterator>
#include <sstream>

static int glDevBridgeFrame = 0;
static std::vector<int> gvDevPadRelease; // buttons to release on the next poll

// Pushes a real SDL controller event, so input goes through the same path as a physical pad.
static bool DevPushPadButton(int alButton, bool abDown)
{
	SDL_GameController *pCtrl = NULL;
	for(int i = 0; i < SDL_NumJoysticks() && pCtrl == NULL; ++i)
		if(SDL_IsGameController(i)) pCtrl = SDL_GameControllerOpen(i);
	if(pCtrl == NULL) return false;
	SDL_Event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = abDown ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP;
	ev.cbutton.which = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pCtrl));
	ev.cbutton.button = (Uint8)alButton;
	ev.cbutton.state = abDown ? SDL_PRESSED : SDL_RELEASED;
	ev.cbutton.timestamp = SDL_GetTicks();
	SDL_PushEvent(&ev);
	return true;
}

static int DevPadButtonFromName(const std::string& asName)
{
	static const char* vNames[] = { "a", "b", "x", "y", "back", "guide", "start", "ls", "rs", "lb", "rb", "up", "down", "left", "right" };
	for(int i = 0; i < (int)(sizeof(vNames) / sizeof(vNames[0])); ++i)
		if(asName == vNames[i]) return i; // same order as SDL_GameControllerButton
	return -1;
}

// Text of the focused main-menu widget, spaces as '_' so `state` stays key=value tokens.
static std::string DevFocusName()
{
	iWidget *pFocus = gpBase->mpMainMenu->GetSet()->GetFocusedWidget();
	if(pFocus == NULL || pFocus->GetText().empty()) return "-";
	std::string s = cString::To8Char(pFocus->GetText());
	for(size_t i = 0; i < s.size(); ++i) if(s[i] == ' ') s[i] = '_';
	return s;
}

static std::string DevBridgeRun(const cLuxDevCommand& aCmd)
{
	if(aCmd.msName == "ping") return "pong";

	if(aCmd.msName == "script")
	{
		cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
		if(pMap == NULL) return "error no map";
		pMap->RunScript(aCmd.msArgs);
		return "ok";
	}

	if(aCmd.msName == "screenshot")
	{
		if(aCmd.msArgs.empty()) return "error no path";
		cEngine *pEngine = gpBase->mpEngine;
		cBitmap *pBmp = pEngine->GetGraphics()->GetLowLevel()->CopyFrameBufferToBitmap();
		bool bOk = pEngine->GetResources()->GetBitmapLoaderHandler()->SaveBitmap(pBmp, cString::To16Char(aCmd.msArgs), 0);
		hplDelete(pBmp);
		return bOk ? "ok" : "error save failed";
	}

	if(aCmd.msName == "state")
	{
		cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
		cLuxPlayer *pPlayer = gpBase->mpPlayer;
		iLuxEntity *pFocus = pPlayer ? pPlayer->GetEntityInFocus() : NULL;
		cVector3f vPos = pPlayer && pPlayer->GetCharacterBody() ? pPlayer->GetCharacterBody()->GetPosition() : cVector3f(0);
		std::ostringstream os;
		os << "map=" << (pMap ? pMap->GetFileName() : std::string("-"))
		   << " active=" << (pPlayer && pPlayer->IsActive() ? 1 : 0)
		   << " state=" << (pPlayer ? (int)pPlayer->GetCurrentState() : -1)
		   << " focus=" << (pFocus ? pFocus->GetName() : std::string("-"))
		   << " pos=" << vPos.x << "," << vPos.y << "," << vPos.z
		   << " move_mul=" << (pPlayer ? pPlayer->GetScriptMoveSpeedMul() : -1.0f)
		   << " skip_prompt=" << (int)gpBase->mpInputHandler->GetStorySkip()->IsPromptVisible()
		   << " skipping=" << (int)gpBase->mpInputHandler->GetStorySkip()->IsSkipping()
		   << " pad_mode=" << (int)gpBase->mpInputHandler->IsGamepadMode()
		   << " screen=" << gpBase->mpEngine->GetUpdater()->GetCurrentContainerName()
		   << " input=" << (int)gpBase->mpInputHandler->GetState()
		   << " window=" << gpBase->mpMainMenu->GetCurrentWindowId()
		   << " popup=" << (int)gpBase->mpMainMenu->GetSet()->HasPopUp()
		   << " ui_focus=" << DevFocusName()
		   << " " << gpBase->mpEffectHandler->GetPlayVoice()->DebugState();
		return os.str();
	}

	if(aCmd.msName == "pad")
	{
		int lButton = DevPadButtonFromName(aCmd.msArgs);
		if(lButton < 0) return "error unknown button";
		if(DevPushPadButton(lButton, true) == false) return "error no gamepad connected";
		gvDevPadRelease.push_back(lButton);
		return "ok";
	}

	if(aCmd.msName == "perf")
	{
		std::ostringstream os;
		os << "fps=" << gpBase->mpEngine->GetFPS() << " frame_ms=" << gpBase->mpEngine->GetAvgFrameTimeInMS();
		return os.str();
	}

	if(aCmd.msName == "press" && aCmd.msArgs == "exit")
	{
		gpBase->mpInputHandler->DevPressExit(); // same path as Esc, handled next update
		return "ok";
	}

	if(aCmd.msName == "quit")
	{
		gpBase->mpEngine->Exit();
		return "ok";
	}

	return "error unknown command";
}

void LuxDevBridgeUpdate()
{
	if(gpBase == NULL || gpBase->mpConfigHandler == NULL || gpBase->mpConfigHandler->mbDevBridge == false) return;
	if(++glDevBridgeFrame % 6 != 0) return; // ~10 polls per second
	for(size_t i = 0; i < gvDevPadRelease.size(); ++i) DevPushPadButton(gvDevPadRelease[i], false);
	gvDevPadRelease.clear();

	tWString sIn = gpBase->msBaseSavePath + _W("dev_bridge_in.txt");
	if(cPlatform::FileExists(sIn) == false) return;

	std::string sContent;
	{
		std::ifstream fIn(sIn.c_str(), std::ios::binary);
		if(!fIn) return;
		sContent.assign(std::istreambuf_iterator<char>(fIn), std::istreambuf_iterator<char>());
	}
	_wremove(sIn.c_str());

	std::ofstream fOut((gpBase->msBaseSavePath + _W("dev_bridge_out.txt")).c_str(), std::ios::binary | std::ios::app);
	std::istringstream lines(sContent);
	std::string sLine;
	while(std::getline(lines, sLine))
	{
		cLuxDevCommand cmd;
		if(LuxParseDevCommand(sLine, cmd) == false) continue;
		std::string sResult = DevBridgeRun(cmd);
		Log("DevBridge %d %s -> %s\n", cmd.mlId, cmd.msName.c_str(), sResult.c_str());
		fOut << cmd.mlId << " " << sResult << "\n";
		fOut.flush();
	}
}
