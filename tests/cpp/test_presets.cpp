// Unit tests for the Original / Modern presets. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxPresets.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	cLuxPresetValues o = LuxPresetValues(eLuxPreset_Original);
	cLuxPresetValues m = LuxPresetValues(eLuxPreset_Modern);

	// Original = stock behaviour and stock graphics defaults.
	Expect("original fixes off", !o.mbFixGuiAspect && !o.mbFixMouseScale && !o.mbReadableLoadingText
		&& !o.mbSmoothShadows && !o.mbHDShadows && !o.mbControlsHud);
	Expect("original stock motion", o.mlComfort == eLuxComfort_Original && o.mbSmoothMouse);
	Expect("original stock graphics", o.mlTextureFilter == 1 && o.mfAnisotropy == 1.0f && o.mlShadowQuality == 1
		&& o.mlParallaxQuality == 0 && o.mlSSAOSamples == 8);

	// Modern = every fix on, scripted camera effects Reduced (user decision), comfort on.
	Expect("modern fixes on", m.mbFixGuiAspect && m.mbFixMouseScale && m.mbReadableLoadingText
		&& m.mbSmoothShadows && m.mbHDShadows && m.mbControlsHud);
	Expect("fog: Original as authored, Modern thinned and neutral", o.mfFogAmount == 1.0f && o.mfFogColor == 1.0f
		&& m.mfFogAmount == kLuxModernFogAmount && m.mfFogColor == 0.0f);
	Expect("modern motion: comfort (default)", m.mlComfort == eLuxComfort_Comfort && !m.mbSmoothMouse);
	Expect("modern graphics", m.mlTextureFilter == 2 && m.mfAnisotropy == 16.0f && m.mlShadowQuality == 2
		&& m.mlParallaxQuality == 1 && m.mlSSAOSamples == 16);

	// The box shows whichever preset the current values match, else Custom.
	Expect("detect original", LuxDetectPreset(o) == eLuxPreset_Original);
	Expect("detect modern", LuxDetectPreset(m) == eLuxPreset_Modern);
	cLuxPresetValues c = m; c.mlComfort = eLuxComfort_Reduced;
	Expect("one change makes custom", LuxDetectPreset(c) == eLuxPreset_Custom);
	c = m; c.mbControlsHud = false;
	Expect("hud off makes custom", LuxDetectPreset(c) == eLuxPreset_Custom);
	c.mbControlsHud = true;
	Expect("changing it back is modern again", LuxDetectPreset(c) == eLuxPreset_Modern);

	// A GPU whose anisotropy tops out below 16x still counts as Modern at its maximum.
	c = m; c.mfAnisotropy = 8.0f;
	Expect("aniso capped by gpu", LuxDetectPreset(c, 8.0f) == eLuxPreset_Modern);
	Expect("aniso below gpu max is custom", LuxDetectPreset(c, 16.0f) == eLuxPreset_Custom);

	// Hint / note pop-up and gamepad look acceleration follow the preset too.
	Expect("original no toast, linear look", !o.mbJournalToast && !o.mbPadLookAccel);
	Expect("modern toast and accel", m.mbJournalToast && m.mbPadLookAccel);
	c = m; c.mbJournalToast = false;
	Expect("toast off makes custom", LuxDetectPreset(c) == eLuxPreset_Custom);
	c = m; c.mbPadLookAccel = false;
	Expect("accel off makes custom", LuxDetectPreset(c) == eLuxPreset_Custom);

	// Guidance: Off under Original; Normal under Modern (nudge, colour only when stuck).
	Expect("original no guidance", o.mlGuidance == eLuxGuidance_Off);
	Expect("modern guidance normal", m.mlGuidance == eLuxGuidance_Normal);
	Expect("autosave: off under original, every 10 min under modern", o.mlAutoSave == eLuxAutoSave_Off && m.mlAutoSave == eLuxAutoSave_Every10);
	Expect("quick transitions under modern only", m.mbQuickTransitions && !o.mbQuickTransitions);
	c = m; c.mlAutoSave = eLuxAutoSave_Every5;
	Expect("autosave change makes custom", LuxDetectPreset(c) == eLuxPreset_Custom);
	c = m; c.mlGuidance = eLuxGuidance_Full;
	Expect("guidance change makes custom", LuxDetectPreset(c) == eLuxPreset_Custom);

	// HUD text size: Normal (as shipped) under Original, Large under Modern; scale factors.
	Expect("hud text sizes", o.mlHudTextSize == eLuxHudText_Normal && m.mlHudTextSize == eLuxHudText_Large);
	Expect("scales", LuxHudTextScale(eLuxHudText_Normal) == 1.0f && LuxHudTextScale(eLuxHudText_Large) == 1.2f
		&& LuxHudTextScale(eLuxHudText_Larger) == 1.4f && LuxHudTextScale(99) == 1.0f && LuxHudTextScale(-1) == 1.0f);
	c = m; c.mlHudTextSize = eLuxHudText_Larger;
	Expect("text size change makes custom", LuxDetectPreset(c) == eLuxPreset_Custom);

	// New players start on Modern.
	Expect("default is modern", kLuxDefaultPreset == eLuxPreset_Modern);

	if(gFailures == 0) std::printf("test_presets: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
