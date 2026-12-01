/*
 * AMFP-2026: dev-only command bridge, see LuxDevBridge.h.
 */
#include "LuxDevBridge.h"
#include "LuxDevBridgeParse.h"
#include "LuxFsPath.h"
#include "impl/MeshLoaderUfbx.h"
#include "impl/MeshLoaderMSH.h"
#include "impl/GamepadSDL2.h"
#include <cmath>
#include <map>

#include "LuxBase.h"
#include "LuxConfigHandler.h"
#include "LuxMapHandler.h"
#include "LuxMap.h"
#include "LuxPlayer.h"
#include "LuxEntity.h"
#include "LuxProp.h"
#include "LuxEffectHandler.h"
#include "LuxInputHandler.h"
#include "LuxMainMenu.h"

#include <cstdio>
#include <cstring>
#include <chrono>
#include <vector>
#include <vector>
#include <SDL2/SDL.h>
#include <fstream>
#include <iterator>
#include <sstream>

static int glDevBridgeFrame = 0;

// "record": a burst of frames captured in the game at frame rate (a screenshot per frame was
// far too slow: each one encoded a PNG), kept in memory at half size and written out as PPM
// files (top row first) plus <prefix>_times.txt when the burst ends.
static int glRecLeft = 0, glRecEvery = 1, glRecCount = 0, glRecW = 0, glRecH = 0;
static std::string gsRecPrefix;
static std::vector<std::vector<unsigned char> > gvRecFrames;
static std::vector<double> gvRecTimes;
static std::chrono::steady_clock::time_point gRecStart;

static void DevRecordFrame()
{
	cBitmap *pBmp = gpBase->mpEngine->GetGraphics()->GetLowLevel()->CopyFrameBufferToBitmap();
	if(pBmp == NULL) { glRecLeft = 0; return; }
	const int lW = pBmp->GetSize().x, lH = pBmp->GetSize().y, lBpp = pBmp->GetBytesPerPixel();
	const unsigned char *pSrc = pBmp->GetData(0, 0)->mpData;
	const int lOW = lW / 2, lOH = lH / 2;
	std::vector<unsigned char> vOut((size_t)lOW * lOH * 3);
	for(int y = 0; y < lOH; ++y)
	{
		// glReadPixels gives the bottom row first: write the top row first
		const unsigned char *r0 = pSrc + (size_t)(lH - 1 - 2 * y) * lW * lBpp;
		const unsigned char *r1 = pSrc + (size_t)(lH - 2 - 2 * y) * lW * lBpp;
		unsigned char *o = &vOut[(size_t)y * lOW * 3];
		for(int x = 0; x < lOW; ++x, o += 3)
			for(int c = 0; c < 3; ++c)
				o[c] = (unsigned char)((r0[2*x*lBpp + c] + r0[(2*x+1)*lBpp + c] + r1[2*x*lBpp + c] + r1[(2*x+1)*lBpp + c] + 2) / 4);
	}
	hplDelete(pBmp);
	glRecW = lOW; glRecH = lOH;
	gvRecFrames.push_back(vOut);
	gvRecTimes.push_back(std::chrono::duration<double>(std::chrono::steady_clock::now() - gRecStart).count());
	if(--glRecLeft > 0) return;
	// done: write everything
	for(size_t i = 0; i < gvRecFrames.size(); ++i)
	{
		char sName[32];
		std::snprintf(sName, sizeof(sName), "_f%03d.ppm", (int)i);
		FILE *f = std::fopen((gsRecPrefix + sName).c_str(), "wb");
		if(f == NULL) continue;
		std::fprintf(f, "P6\n%d %d\n255\n", glRecW, glRecH);
		std::fwrite(&gvRecFrames[i][0], 1, gvRecFrames[i].size(), f);
		std::fclose(f);
	}
	FILE *f = std::fopen((gsRecPrefix + "_times.txt").c_str(), "w");
	if(f) { for(size_t i = 0; i < gvRecTimes.size(); ++i) std::fprintf(f, "%.4f\n", gvRecTimes[i]); std::fclose(f); }
	gvRecFrames.clear();
	gvRecTimes.clear();
}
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
	if(iGamepad::mbDevVirtual) cGamepadSDL2::DevQueueEvent(ev); // straight to the virtual pad
	else SDL_PushEvent(&ev);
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
	if(iGamepad::mbDevVirtual) cGamepadSDL2::DevQueueEvent(ev); // straight to the virtual pad
	else SDL_PushEvent(&ev);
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

// Compares the ufbx loader with the original FBX SDK loader's cached .anm for each FBX path in
// a list file (one path per line, relative to the game folder); writes <list>.out.
static std::string DevFbxCheck(const std::string& asListFile)
{
	std::ifstream fList(asListFile.c_str());
	if(!fList) return "error cannot read list";
	std::ofstream fOut((asListFile + ".out").c_str());
	iLowLevelGraphics *pLowGfx = gpBase->mpEngine->GetGraphics()->GetLowLevel();
	cMeshLoaderMSH loaderMsh(pLowGfx);
	cMeshLoaderUfbx loaderFbx(pLowGfx, &loaderMsh, false);

	int lFiles = 0, lClose = 0;
	std::string sLine;
	while(std::getline(fList, sLine))
	{
		if(!sLine.empty() && sLine[sLine.size() - 1] == '\r') sLine.erase(sLine.size() - 1);
		if(sLine.empty()) continue;
		++lFiles;
		tWString sFbx = cString::To16Char(sLine);
		cAnimation *pNew = loaderFbx.LoadAnimationFromFbx(sFbx);
		cAnimation *pOld = loaderMsh.LoadAnimation(cString::SetFileExtW(sFbx, _W("anm")));
		if(pNew == NULL || pOld == NULL)
		{
			fOut << sLine << " ERROR new=" << (pNew ? 1 : 0) << " old=" << (pOld ? 1 : 0) << "\n";
			if(pNew) hplDelete(pNew);
			if(pOld) hplDelete(pOld);
			continue;
		}
		std::map<std::string, cAnimationTrack*> mapOld;
		for(int i = 0; i < pOld->GetTrackNum(); ++i) mapOld[pOld->GetTrack(i)->GetName()] = pOld->GetTrack(i);
		int lMissing = 0, lKeyCount = 0;
		float fMaxDt = 0, fMaxTrans = 0, fMaxAngle = 0;
		for(int i = 0; i < pNew->GetTrackNum(); ++i)
		{
			cAnimationTrack *pA = pNew->GetTrack(i);
			std::map<std::string, cAnimationTrack*>::iterator it = mapOld.find(pA->GetName());
			if(it == mapOld.end()) { ++lMissing; continue; }
			cAnimationTrack *pB = it->second;
			mapOld.erase(it);
			if(pA->GetKeyFrameNum() != pB->GetKeyFrameNum()) { ++lKeyCount; continue; }
			for(int k = 0; k < pA->GetKeyFrameNum(); ++k)
			{
				cKeyFrame *a = pA->GetKeyFrame(k), *b = pB->GetKeyFrame(k);
				fMaxDt = cMath::Max(fMaxDt, std::fabs(a->time - b->time));
				fMaxTrans = cMath::Max(fMaxTrans, (a->trans - b->trans).Length());
				float fDot = std::fabs(a->rotation.w * b->rotation.w + a->rotation.v.x * b->rotation.v.x +
									   a->rotation.v.y * b->rotation.v.y + a->rotation.v.z * b->rotation.v.z);
				fMaxAngle = cMath::Max(fMaxAngle, 2.0f * std::acos(cMath::Min(fDot, 1.0f)) * 57.29578f);
			}
		}
		lMissing += (int)mapOld.size();
		bool bClose = lMissing == 0 && lKeyCount == 0 && fMaxDt < 0.002f && fMaxTrans < 0.01f && fMaxAngle < 0.5f;
		if(bClose) ++lClose;
		fOut << sLine << (bClose ? " OK" : " DIFF") << " tracks=" << pNew->GetTrackNum() << "/" << pOld->GetTrackNum()
			 << " missing=" << lMissing << " keycount_diff=" << lKeyCount << " max_dt=" << fMaxDt
			 << " max_trans=" << fMaxTrans << " max_angle_deg=" << fMaxAngle
			 << " length=" << pNew->GetLength() << "/" << pOld->GetLength() << "\n";
		hplDelete(pNew);
		hplDelete(pOld);
	}
	std::ostringstream os;
	os << "files=" << lFiles << " close=" << lClose;
	return os.str();
}

// Physics traces for the parity tour (tools/dev/physics_check.py): each logic step, the main body
// of an entity: position, forward and up axes (rotation), linear velocity.
struct cDevTrace { std::string msEntity; int mlStepsLeft; int mlStep; std::ofstream* mpOut; };
static std::vector<cDevTrace> gvDevTraces;

static iPhysicsBody* DevMainBody(const std::string& asName)
{
	cLuxMap *pMap = gpBase->mpMapHandler->GetCurrentMap();
	if(pMap == NULL) return NULL;
	iLuxEntity *pEntity = pMap->GetEntityByName(asName);
	if(pEntity == NULL || pEntity->GetEntityType() != eLuxEntityType_Prop) return NULL;
	iLuxProp *pProp = static_cast<iLuxProp*>(pEntity);
	return pProp->GetBodyNum() > 0 ? pProp->GetMainBody() : NULL;
}

static std::string DevBodyState(iPhysicsBody* apBody)
{
	cMatrixf m = apBody->GetWorldMatrix();
	cVector3f p = m.GetTranslation(), f = m.GetForward(), u = m.GetUp(), v = apBody->GetLinearVelocity();
	std::ostringstream os;
	os << p.x << " " << p.y << " " << p.z << " " << f.x << " " << f.y << " " << f.z << " "
	   << u.x << " " << u.y << " " << u.z << " " << v.x << " " << v.y << " " << v.z;
	return os.str();
}

// Camera traces for the comfort tour (tools/dev/comfort_check.py): each logic step, the
// player camera's yaw, pitch, roll (degrees), vertical FOV (degrees), aspect, position.
struct cDevCamTrace { int mlStepsLeft; int mlStep; std::ofstream* mpOut; };
static std::vector<cDevCamTrace> gvDevCamTraces;

static void DevCamTraceStep()
{
	cCamera *pCam = gpBase->mpPlayer ? gpBase->mpPlayer->GetCamera() : NULL;
	for(size_t i = 0; i < gvDevCamTraces.size(); )
	{
		cDevCamTrace& t = gvDevCamTraces[i];
		if(pCam)
		{
			cVector3f vP = pCam->GetPosition();
			(*t.mpOut) << t.mlStep << " " << cMath::ToDeg(pCam->GetYaw()) << " " << cMath::ToDeg(pCam->GetPitch()) << " "
					   << cMath::ToDeg(pCam->GetRoll()) << " " << cMath::ToDeg(pCam->GetFOV()) << " " << pCam->GetAspect() << " "
					   << vP.x << " " << vP.y << " " << vP.z << "\n";
		}
		++t.mlStep;
		if(--t.mlStepsLeft <= 0) { t.mpOut->close(); delete t.mpOut; gvDevCamTraces.erase(gvDevCamTraces.begin() + i); }
		else ++i;
	}
}

static void DevTraceStep()
{
	DevCamTraceStep();
	for(size_t i = 0; i < gvDevTraces.size(); )
	{
		cDevTrace& t = gvDevTraces[i];
		iPhysicsBody *pBody = DevMainBody(t.msEntity);
		if(pBody) (*t.mpOut) << t.mlStep << " " << DevBodyState(pBody) << "\n";
		++t.mlStep;
		if(--t.mlStepsLeft <= 0 || pBody == NULL)
		{
			t.mpOut->close();
			delete t.mpOut;
			gvDevTraces.erase(gvDevTraces.begin() + i);
		}
		else ++i;
	}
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

	if(aCmd.msName == "textures") // textures <file>: every loaded texture (GL handle, size, path)
	{
		if(aCmd.msArgs.empty()) return "error no path";
		std::ofstream out(aCmd.msArgs.c_str());
		std::map<int, int> handles;
		int lCount = 0;
		cResourceBaseIterator it = gpBase->mpEngine->GetResources()->GetTextureManager()->GetResourceBaseIterator();
		while(it.HasNext())
		{
			iTexture *pTex = static_cast<iTexture*>(it.Next());
			int lHandle = pTex->GetCurrentLowlevelHandle();
			++handles[lHandle];
			++lCount;
			out << lHandle << " " << pTex->GetWidth() << "x" << pTex->GetHeight() << " "
				<< cString::To8Char(pTex->GetFullPath()) << "\n";
		}
		std::ostringstream os;
		os << "textures=" << lCount << " handles=" << handles.size();
		return os.str();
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
		   << " rec=" << glRecLeft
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
		   << " comfort=" << (pPlayer ? LuxComfortDetect(pPlayer->GetComfort()) : -1)
		   << " cue=" << (pPlayer ? pPlayer->GetComfortCue() : 0.0f)
		   << " roll=" << (pPlayer && pPlayer->GetCamera() ? cMath::ToDeg(pPlayer->GetCamera()->GetRoll()) : 0.0f)
		   << " fov=" << (pPlayer && pPlayer->GetCamera() ? cMath::ToDeg(pPlayer->GetCamera()->GetFOV()) : 0.0f)
		   << " " << gpBase->mpEffectHandler->GetPlayVoice()->DebugState();
		return os.str();
	}

	// "place x y z yaw pitch": put the player at a body position (as `state` pos reports it) with
	// a view (radians), the same as reaching a start node. Repeatable spots for screenshots.
	if(aCmd.msName == "place")
	{
		std::istringstream is(aCmd.msArgs);
		float fX, fY, fZ, fYaw, fPitch;
		if(!(is >> fX >> fY >> fZ >> fYaw >> fPitch)) return "error usage: place x y z yaw pitch";
		cLuxPlayer *pPlayer = gpBase->mpPlayer;
		if(pPlayer == NULL || pPlayer->GetCharacterBody() == NULL || pPlayer->GetCamera() == NULL) return "error no player";
		iCharacterBody *pBody = pPlayer->GetCharacterBody();
		pBody->SetPosition(cVector3f(fX, fY, fZ));
		pBody->SetYaw(fYaw);
		pPlayer->GetCamera()->SetYaw(fYaw);
		pPlayer->GetCamera()->SetPitch(fPitch);
		pBody->Update(0.001f);
		return "ok";
	}

	// "record <path prefix> <frames> <every n-th frame>": see DevRecordFrame; `state` rec= counts down.
	if(aCmd.msName == "record")
	{
		std::istringstream is(aCmd.msArgs);
		std::string sPrefix; int lFrames = 0, lEvery = 1;
		if(!(is >> sPrefix >> lFrames >> lEvery) || lFrames < 2 || lFrames > 240 || lEvery < 1)
			return "error usage: record <prefix> <2-240 frames> <every n-th frame>";
		gsRecPrefix = sPrefix; glRecLeft = lFrames; glRecEvery = lEvery; glRecCount = 0;
		gvRecFrames.clear(); gvRecTimes.clear();
		gRecStart = std::chrono::steady_clock::now();
		return "ok";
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

	if(aCmd.msName == "sound") // global volumes (world / gui), every volume slot, sounds playing
	{
		cSoundHandler *pSnd = gpBase->mpEngine->GetSound()->GetSoundHandler();
		std::ostringstream os;
		os << "world=" << pSnd->GetGlobalVolume(eSoundEntryType_World) << " gui=" << pSnd->GetGlobalVolume(eSoundEntryType_Gui)
		   << " master=" << gpBase->mpEngine->GetSound()->GetLowLevel()->GetVolume() << " slots=";
		cMultipleSettingsHandler *pSlots = pSnd->GetGlobalVolumeSettingsHandler();
		for(int i = 0; i <= 40; ++i)
		{
			cMultipleSettingsHandler::cGSEntry *pEntry = pSlots->GetEntry(i, false);
			if(pEntry) os << i << ":" << pEntry->GetVal() << ",";
		}
		os << " entries=" << pSnd->GetEntryList()->size();
		return os.str();
	}

	if(aCmd.msName == "body") // body <entity>: x y z  fx fy fz  ux uy uz  vx vy vz
	{
		iPhysicsBody *pBody = DevMainBody(aCmd.msArgs);
		return pBody ? DevBodyState(pBody) : "error no such prop";
	}

	if(aCmd.msName == "trace") // trace <entity> <steps> <file> [script line run in the same step]
	{
		std::istringstream is(aCmd.msArgs);
		cDevTrace t;
		std::string sFile;
		if(!(is >> t.msEntity >> t.mlStepsLeft >> sFile)) return "error usage: trace <entity> <steps> <file> [script]";
		if(DevMainBody(t.msEntity) == NULL) return "error no such prop";
		t.mlStep = 0;
		t.mpOut = new std::ofstream(sFile.c_str());
		gvDevTraces.push_back(t);
		std::string sScript;
		std::getline(is, sScript);
		if(sScript.find_first_not_of(' ') != std::string::npos && gpBase->mpMapHandler->GetCurrentMap())
			gpBase->mpMapHandler->GetCurrentMap()->RunScript(sScript.substr(sScript.find_first_not_of(' ')));
		return "ok";
	}

	if(aCmd.msName == "camtrace") // camtrace <steps> <file> [script line run in the same step]
	{
		std::istringstream is(aCmd.msArgs);
		cDevCamTrace t;
		std::string sFile;
		if(!(is >> t.mlStepsLeft >> sFile)) return "error usage: camtrace <steps> <file> [script]";
		t.mlStep = 0;
		t.mpOut = new std::ofstream(sFile.c_str());
		gvDevCamTraces.push_back(t);
		std::string sScript;
		std::getline(is, sScript);
		if(sScript.find_first_not_of(' ') != std::string::npos && gpBase->mpMapHandler->GetCurrentMap())
			gpBase->mpMapHandler->GetCurrentMap()->RunScript(sScript.substr(sScript.find_first_not_of(' ')));
		return "ok";
	}

	if(aCmd.msName == "comfort") // comfort original|reduced|comfort: switch the profile (applies at once)
	{
		const char* vNames[] = { "original", "reduced", "comfort" };
		for(int i = 0; i < 3; ++i)
			if(aCmd.msArgs == vNames[i]) { gpBase->mpPlayer->SetComfort(LuxComfortProfile(i)); return "ok"; }
		return "error usage: comfort original|reduced|comfort";
	}

	if(aCmd.msName == "fbxcheck") return DevFbxCheck(aCmd.msArgs); // AMFP-2026: ufbx vs original .anm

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
	DevTraceStep(); // every logic step
	if(glRecLeft > 0 && (glRecCount++ % glRecEvery) == 0) DevRecordFrame();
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
