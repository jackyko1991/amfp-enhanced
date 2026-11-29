// Unit tests for hpl::ShadowMapSize. Build and run: pixi run test-cpp
#include "../../HPL2/core/include/graphics/ShadowMapSizes.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, int got, int expected)
{
	if(got != expected) { std::printf("FAIL %s: got %d expected %d\n", name, got, expected); ++gFailures; }
}

int main()
{
	// Tiers: 0 = low, 1 = medium, 2 = high (light importance); settings: 0 low .. 2 high.
	// Stock table (RendererDeferred.cpp): {128,256,256,512,1024} indexed from 2/1/0 by setting.
	Expect("stock high/high", hpl::ShadowMapSize(2, 2, false), 1024);
	Expect("stock high/medium", hpl::ShadowMapSize(2, 1, false), 512);
	Expect("stock high/low", hpl::ShadowMapSize(2, 0, false), 256);
	Expect("stock medium/high", hpl::ShadowMapSize(1, 2, false), 512);
	Expect("stock low/high", hpl::ShadowMapSize(0, 2, false), 256);
	Expect("stock low/low", hpl::ShadowMapSize(0, 0, false), 128);

	// HD doubles every tier at the High setting only; lower settings stay stock.
	Expect("hd high/high", hpl::ShadowMapSize(2, 2, true), 2048);
	Expect("hd high/medium", hpl::ShadowMapSize(2, 1, true), 1024);
	Expect("hd high/low", hpl::ShadowMapSize(2, 0, true), 512);
	Expect("hd medium/high", hpl::ShadowMapSize(1, 2, true), 512);

	// Out-of-range inputs clamp instead of reading past the table.
	Expect("clamp setting", hpl::ShadowMapSize(9, 2, false), 1024);
	Expect("clamp tier", hpl::ShadowMapSize(2, -3, false), 256);

	if(gFailures == 0) std::printf("test_shadow_map_sizes: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
