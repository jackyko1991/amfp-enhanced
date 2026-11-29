/*
 * AMFP-2026: shadow map size per resolution setting and light tier, unit tested in
 * tests/cpp/test_shadow_map_sizes.cpp.
 */
#ifndef HPL_SHADOW_MAP_SIZES_H
#define HPL_SHADOW_MAP_SIZES_H

namespace hpl {

/** alSetting: 0 low, 1 medium, 2 high. alTier: 0 low, 1 medium, 2 high importance. */
inline int ShadowMapSize(int alSetting, int alTier, bool abHD)
{
	// Stock table: index = setting + tier (RendererDeferred.cpp).
	static const int vStock[5] = { 128, 256, 256, 512, 1024 };
	int lSetting = alSetting < 0 ? 0 : (alSetting > 2 ? 2 : alSetting);
	int lTier = alTier < 0 ? 0 : (alTier > 2 ? 2 : alTier);
	int lSize = vStock[lSetting + lTier];
	// HD: at the High setting every tier doubles (2048 / 1024 / 512).
	if(abHD && lSetting == 2) lSize *= 2;
	return lSize;
}

}

#endif
