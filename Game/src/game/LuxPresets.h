/*
 * AMFP-2026: Original / Modern presets for the 2026 options tab. Pure data, unit tested in
 * tests/cpp/test_presets.cpp. The preset box only reflects the current values: picking a preset
 * fills them in, changing any one of them afterwards shows Custom.
 */
#ifndef LUX_PRESETS_H
#define LUX_PRESETS_H

#include <cmath>
#include "LuxComfort.h"
#include "LuxGuidance.h"
#include "LuxAutoSave.h"

enum eLuxPreset
{
	eLuxPreset_Original,
	eLuxPreset_Modern,
	eLuxPreset_Custom,
	eLuxPreset_LastEnum
};

// HUD text size (hints, control prompts, objective line); subtitles keep their own size.
enum eLuxHudText { eLuxHudText_Normal, eLuxHudText_Large, eLuxHudText_Larger, eLuxHudText_LastEnum };

inline float LuxHudTextScale(int alSize)
{
	static const float vScale[eLuxHudText_LastEnum] = { 1.0f, 1.2f, 1.4f };
	return alSize >= 0 && alSize < eLuxHudText_LastEnum ? vScale[alSize] : 1.0f;
}

// New players start on Modern (user decision).
static const int kLuxDefaultPreset = eLuxPreset_Modern;

/** Modern's fog thickness: the cellar keeps 75 % of its brightness, the haze is gone. */
static const float kLuxModernFogAmount = 0.35f;

struct cLuxPresetValues
{
	bool mbFixGuiAspect;
	bool mbFixMouseScale;
	bool mbReadableLoadingText;
	bool mbSmoothShadows;
	bool mbHDShadows;
	bool mbControlsHud;
	bool mbSmoothMouse;
	bool mbJournalToast;  // brief new hint / note rows
	bool mbPadLookAccel;  // gamepad look acceleration
	int mlGuidance;          // eLuxGuidance: objective line, stuck nudge, clue words
	int mlAutoSave;          // eLuxAutoSave: extra autosaves (map change, timed)
	bool mbQuickTransitions; // shorter map-change fades, any key continues after a load
	int mlHudTextSize;       // eLuxHudText
	int mlComfort;          // eLuxComfortProfile (Custom never matches a preset)
	int mlTextureFilter;
	float mfAnisotropy;
	int mlShadowQuality;
	int mlParallaxQuality;
	int mlSSAOSamples;
	float mfFogAmount;  // global fog opacity, 1 = as the map has it (cWorld::SetFogAmount)
	float mfFogColor;   // fog tint kept, 0 = neutral grey of the same brightness
};

inline cLuxPresetValues LuxPresetValues(int alPreset)
{
	cLuxPresetValues v;
	bool bModern = alPreset == eLuxPreset_Modern;
	// Fixes and comfort: all on for Modern, stock for Original.
	v.mbFixGuiAspect = bModern;
	v.mbFixMouseScale = bModern;
	v.mbReadableLoadingText = bModern;
	v.mbSmoothShadows = bModern;
	v.mbHDShadows = bModern;
	v.mbControlsHud = bModern;
	v.mbSmoothMouse = !bModern;  // stock smoothing lags the camera
	v.mbJournalToast = bModern;
	v.mbPadLookAccel = bModern;
	v.mlGuidance = bModern ? eLuxGuidance_Normal : eLuxGuidance_Off;
	v.mlAutoSave = bModern ? eLuxAutoSave_Every10 : eLuxAutoSave_Off;
	v.mbQuickTransitions = bModern;
	v.mlHudTextSize = bModern ? eLuxHudText_Large : eLuxHudText_Normal;
	v.mlComfort = bModern ? eLuxComfort_Comfort : eLuxComfort_Original; // Comfort is the default (user decision)
	// Graphics: stock defaults (LuxConfigHandler fallbacks) vs. the 2026 batch.
	v.mlTextureFilter = bModern ? 2 : 1;           // trilinear : bilinear
	v.mfAnisotropy = bModern ? 16.0f : 1.0f;
	v.mlShadowQuality = bModern ? 2 : 1;           // high : medium
	v.mlParallaxQuality = bModern ? 1 : 0;         // relief : simple
	v.mlSSAOSamples = bModern ? 16 : 8;
	v.mfFogAmount = bModern ? kLuxModernFogAmount : 1.0f;  // Modern: the blue haze thinned and neutral
	v.mfFogColor = bModern ? 0.0f : 1.0f;
	return v;
}

inline bool LuxPresetMatches(const cLuxPresetValues& a, const cLuxPresetValues& p, float afMaxAnisotropy)
{
	float fWantAniso = p.mfAnisotropy < afMaxAnisotropy ? p.mfAnisotropy : afMaxAnisotropy;
	return a.mbFixGuiAspect == p.mbFixGuiAspect && a.mbFixMouseScale == p.mbFixMouseScale
		&& a.mbReadableLoadingText == p.mbReadableLoadingText && a.mbSmoothShadows == p.mbSmoothShadows
		&& a.mbHDShadows == p.mbHDShadows && a.mbControlsHud == p.mbControlsHud
		&& a.mbSmoothMouse == p.mbSmoothMouse
		&& a.mbJournalToast == p.mbJournalToast && a.mbPadLookAccel == p.mbPadLookAccel
		&& a.mlGuidance == p.mlGuidance && a.mlAutoSave == p.mlAutoSave && a.mbQuickTransitions == p.mbQuickTransitions
		&& a.mlHudTextSize == p.mlHudTextSize
		&& a.mlComfort == p.mlComfort && a.mlTextureFilter == p.mlTextureFilter
		&& a.mfAnisotropy == fWantAniso && a.mlShadowQuality == p.mlShadowQuality
		&& a.mlParallaxQuality == p.mlParallaxQuality && a.mlSSAOSamples == p.mlSSAOSamples
		&& std::fabs(a.mfFogAmount - p.mfFogAmount) < 0.01f && std::fabs(a.mfFogColor - p.mfFogColor) < 0.01f;
}

/** afMaxAnisotropy: the highest anisotropy this GPU offers (Modern asks for 16x). */
inline int LuxDetectPreset(const cLuxPresetValues& aV, float afMaxAnisotropy = 16.0f)
{
	if(LuxPresetMatches(aV, LuxPresetValues(eLuxPreset_Modern), afMaxAnisotropy)) return eLuxPreset_Modern;
	if(LuxPresetMatches(aV, LuxPresetValues(eLuxPreset_Original), afMaxAnisotropy)) return eLuxPreset_Original;
	return eLuxPreset_Custom;
}

#endif
