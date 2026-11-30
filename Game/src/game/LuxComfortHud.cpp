// AMFP-2026: comfort HUD (LuxComfort.h, PLAN.md "Comfort pass"), drawn from cLuxPlayer::DrawHud:
// - edge darkening: where Comfort removes or clamps a distortion (roll, blur, smear, shake, zoom
//   pulse, head spin), a soft dark edge stands in for it, so the moment still reads while the
//   centre of the screen stays clear and steady. Eased in and out (UpdateComfortCue).
// - centre dot: a fixed point to rest the eyes on while scripts hide the crosshair.
#include "LuxPlayer.h"
#include "LuxPlayerState.h"

static cGuiGfxElement *gpComfortVignette = NULL;   // our own texture: amfp_enhanced/override/gui
static cGuiGfxElement *gpComfortDot = NULL;        // the game's own default crosshair, drawn faint

void cLuxPlayer::DrawComfortHud()
{
	if(mbActive == false) return;
	cGuiSet *pSet = gpBase->mpGameHudSet;

	// Edge darkening, over the whole HUD area (wide screens included), under the HUD text.
	float fAlpha = mfComfortCue * kLuxEdgeCueMaxAlpha;
	if(fAlpha > 0.003f)
	{
		if(gpComfortVignette == NULL)
			gpComfortVignette = gpBase->mpEngine->GetGui()->CreateGfxImage("amfp_comfort_vignette.tga", eGuiMaterial_Alpha);
		if(gpComfortVignette)
			pSet->DrawGfx(gpComfortVignette, cVector3f(gpBase->mvHudVirtualStartPos.x, gpBase->mvHudVirtualStartPos.y, 0.5f),
						  gpBase->mvHudVirtualSize, cColor(1, fAlpha));
	}

	// Centre dot, only while the normal crosshair is not drawn (scripts, the crosshair option).
	if(mComfort.mbCentreDot && IsDead() == false)
	{
		bool bCrossDrawn = CanDrawCrossHair() && mvStates[mState]->GetCrosshair() != NULL;
		if(gpComfortDot == NULL) gpComfortDot = gpBase->mpEngine->GetGui()->CreateGfxImage("hud_crosshair_default.tga", eGuiMaterial_Alpha);
		cGuiGfxElement *pDot = gpComfortDot;
		if(bCrossDrawn == false && pDot)
		{
			cVector2f vSize = pDot->GetImageSize() * 0.6f;
			cVector2f vPos = (gpBase->mvHudVirtualCenterSize - vSize) / 2.0f;
			pSet->DrawGfx(pDot, cVector3f(vPos.x, vPos.y, 1), vSize, cColor(1, 0.35f));
		}
	}
}
