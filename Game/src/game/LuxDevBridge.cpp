/*
 * AMFP-2026: dev-only command bridge, see LuxDevBridge.h.
 */
#include "LuxDevBridge.h"
#include "LuxDevBridgeParse.h"
#include "LuxFsPath.h"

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
static float gvDevAxis[6] = { 0, 0, 0, 0, 0, 0 }; // held stick / trigger values, re-sent every frame
static bool gvDevAxisHeld[6] = { false, false, false, false, false, false };

// Pushes a real SDL controller event, so input goes through the same path as a physical pad.
// SDL instance the bridge talks to: the dev virtual pad when there is one, else the first real pad.
static bool DevPadInstance(SDL_JoystickID& aId)
{
	if(iGamepad::mbDevVirtual) { aId = iGamepad::kDevVirtualInstance; return true; }
	for(int i = 0; i < SDL_NumJoysticks(); ++i)
		if(SDL_IsGameController(i))
		{
			SDL_GameController *pCtrl = SDL_GameControllerOpen(i);
			if(pCtrl) { aId = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pCtrl)); return true; }
		}
	return false;
}

// Pushes a real SDL controller event, so input goes through the same path as a physical pad.
static bool DevPushPadButton(int alButton, bool abDown)
{
	SDL_JoystickID id;
	if(DevPadInstance(id) == false) return false;
	SDL_Event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = abDown ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP;
	ev.cbutton.which = id;
	ev.cbutton.button = (Uint8)alButton;
	ev.cbutton.state = abDown ? SDL_PRESSED : SDL_RELEASED;
	ev.cbutton.timestamp = SDL_GetTicks();
	SDL_PushEvent(&ev);
	return true;
}

// Pushes an SDL axis motion (lx ly rx ry lt rt, value -1..1); it stays until set back to 0.
static bool DevPushPadAxis(int alAxis, float afValue)
{
	SDL_JoystickID id;
	if(DevPadInstance(id) == false) return false;
	SDL_Event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = SDL_CONTROLLERAXISMOTION;
	ev.caxis.which = id;
	ev.caxis.axis = (Uint8)alAxis;
	float fV = afValue < -1 ? -1 : (afValue > 1 ? 1 : afValue);
	ev.caxis.value = (Sint16)(fV * 32767.0f);
	ev.caxis.timestamp = SDL_GetTicks();
	SDL_PushEvent(&ev);
	return true;
}

static int DevPadAxisFromName(const std::string& asName)
{
	static const char* vNames[] = { "lx", "ly", "rx", "ry", "lt", "rt" };
	for(int i = 0; i < 6; ++i)
		if(asName == vNames[i]) return i; // same order as SDL_GameControllerAxis
	return -1;
}

static int DevPadButtonFromName(const std::string& asName)
{
	static const char* vNames[] = { "a", "b", "x", "y", "back", "guide", "start", "ls", "rs", "lb", "rb", "up", "down", "left", "right" };
	for(int i = 0; i < (int)(sizeof(vNames) / sizeof(vNames[0])); ++i)
		if(asName == vNames[i]) return i; // same order as SDL_GameControllerButton
	return -1;
}

// The engine's (Windows-remapped) axis values as the game reads them, comma separated.
static std::string DevPadAxes()
{
	iGamepad *pPad = gpBase->mpInputHandler->GetGamepad();
	if(pPad == NULL) return "-";
	std::ostringstream os;
	for(int i = 0; i < 6; ++i) os << (i ? "," : "") << pPad->GetAxisValue((eGamepadAxis)i);
	return os.str();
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
		   << " yaw=" << (pPlayer && pPlayer->GetCamera() ? pPlayer->GetCamera()->GetYaw() : 0.0f)
		   << " pitch=" << (pPlayer && pPlayer->GetCamera() ? pPlayer->GetCamera()->GetPitch() : 0.0f)
		   << " move_mul=" << (pPlayer ? pPlayer->GetScriptMoveSpeedMul() : -1.0f)
		   << " skip_prompt=" << (int)gpBase->mpInputHandler->GetStorySkip()->IsPromptVisible()
		   << " skipping=" << (int)gpBase->mpInputHandler->GetStorySkip()->IsSkipping()
		   << " pad_mode=" << (int)gpBase->mpInputHandler->IsGamepadMode()
		   << " pad_axes=" << DevPadAxes()
		   << " pad_layout=" << gpBase->mpInputHandler->GetPadLayout()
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

	if(aCmd.msName == "axis") // "axis rx 1" ... "axis rx 0"
	{
		std::istringstream is(aCmd.msArgs);
		std::string sName; float fValue = 0;
		if(!(is >> sName >> fValue)) return "error usage: axis <lx|ly|rx|ry|lt|rt> <value>";
		int lAxis = DevPadAxisFromName(sName);
		if(lAxis < 0) return "error unknown axis";
		if(DevPushPadAxis(lAxis, fValue) == false) return "error no gamepad connected";
		// A real pad's stick noise would overwrite a one-off event, so hold it until set back to 0.
		gvDevAxis[lAxis] = fValue;
		gvDevAxisHeld[lAxis] = fValue != 0;
		return "ok";
	}

	if(aCmd.msName == "keys") // gamepad inputs per action, e.g. Interact=GamepadAxis.Axis_2.Negative
	{
		static const char* vActions[] = { "Interact", "Attack", "Run", "Lean", "Jump", "Crouch", "Lantern",
										  "Journal", "QuestLog", "RecentText", "Rotate", "Forward" };
		std::ostringstream os;
		for(int i = 0; i < (int)(sizeof(vActions) / sizeof(vActions[0])); ++i)
		{
			cAction *pAction = gpBase->mpEngine->GetInput()->GetAction(vActions[i]);
			os << (i ? " " : "") << vActions[i] << "=";
			bool bAny = false;
			for(int j = 0; pAction && j < pAction->GetSubActionNum(); ++j)
			{
				iSubAction *pSub = pAction->GetSubAction(j);
				if(pSub->GetInputType().compare(0, 7, "Gamepad") != 0) continue;
				std::string sIn = pSub->GetInputType() + "." + pSub->GetInputName();
				for(size_t k = 0; k < sIn.size(); ++k) if(sIn[k] == ' ') sIn[k] = '_';
				os << (bAny ? "|" : "") << sIn;
				bAny = true;
			}
			if(!bAny) os << "-";
		}
		return os.str();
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
	for(int i = 0; i < 6; ++i) if(gvDevAxisHeld[i]) DevPushPadAxis(i, gvDevAxis[i]);
	if(++glDevBridgeFrame % 6 != 0) return; // ~10 polls per second
	for(size_t i = 0; i < gvDevPadRelease.size(); ++i) DevPushPadButton(gvDevPadRelease[i], false);
	gvDevPadRelease.clear();

	tWString sIn = gpBase->msBaseSavePath + _W("dev_bridge_in.txt");
	if(cPlatform::FileExists(sIn) == false) return;

	std::string sContent;
	{
		std::ifstream fIn(LUX_FS_PATH(sIn), std::ios::binary);
		if(!fIn) return;
		sContent.assign(std::istreambuf_iterator<char>(fIn), std::istreambuf_iterator<char>());
	}
	LuxRemoveFile(sIn);

	tWString sOut = gpBase->msBaseSavePath + _W("dev_bridge_out.txt");
	std::ofstream fOut(LUX_FS_PATH(sOut), std::ios::binary | std::ios::app);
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
