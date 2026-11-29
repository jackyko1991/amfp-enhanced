// Unit tests for splitting a bone matrix into translation / rotation / scale the way the
// Autodesk FBX SDK did (mirrored bones: all three scales negative). pixi run test-cpp
#include "../../HPL2/core/include/resources/FbxDecompose.h"
#include <cmath>
#include <cstdio>

using namespace hpl;

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}
static bool Near(double a, double b) { return std::fabs(a - b) < 1e-9; }

static double Det3(const double r[3][3])
{
	return r[0][0] * (r[1][1] * r[2][2] - r[1][2] * r[2][1]) - r[0][1] * (r[1][0] * r[2][2] - r[1][2] * r[2][0])
		 + r[0][2] * (r[1][0] * r[2][1] - r[1][1] * r[2][0]);
}

int main()
{
	// Plain TRS: rotation 90 degrees about Z, scale (2,3,4), translation (5,6,7).
	{
		double m[3][4] = { { 0, -3, 0, 5 }, { 2, 0, 0, 6 }, { 0, 0, 4, 7 } };
		FbxTrs t = FbxDecomposeSdk(m);
		Expect("translation", Near(t.t[0], 5) && Near(t.t[1], 6) && Near(t.t[2], 7));
		Expect("scale", Near(t.s[0], 2) && Near(t.s[1], 3) && Near(t.s[2], 4));
		Expect("rotation", Near(t.r[0][1], -1) && Near(t.r[1][0], 1) && Near(t.r[2][2], 1));
		Expect("proper rotation", Near(Det3(t.r), 1));
	}
	// Mirrored (one axis negative): the SDK reports all three scales negative and keeps a proper
	// rotation, which differs from "flip one axis" by a 180-degree turn.
	{
		double m[3][4] = { { -1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } };
		FbxTrs t = FbxDecomposeSdk(m);
		Expect("mirror: all scales negative", Near(t.s[0], -1) && Near(t.s[1], -1) && Near(t.s[2], -1));
		Expect("mirror: proper rotation", Near(Det3(t.r), 1));
		Expect("mirror: 180 about x", Near(t.r[0][0], 1) && Near(t.r[1][1], -1) && Near(t.r[2][2], -1));
		// Rebuilt: R * S gives the matrix back.
		bool bBack = true;
		for(int i = 0; i < 3; ++i)
			for(int j = 0; j < 3; ++j)
				bBack = bBack && Near(t.r[i][j] * t.s[j], m[i][j]);
		Expect("mirror: R*S rebuilds the matrix", bBack);
	}
	// Quaternion of the decomposed rotation (w, x, y, z), for keys and rest poses.
	{
		double r[3][3] = { { 1, 0, 0 }, { 0, -1, 0 }, { 0, 0, -1 } };
		double q[4];
		FbxRotationToQuat(r, q);
		Expect("quat of 180 about x", Near(std::fabs(q[1]), 1) && Near(q[0], 0));
		double id[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
		FbxRotationToQuat(id, q);
		Expect("quat of identity", Near(q[0], 1));
	}

	if(gFailures == 0) std::printf("test_fbx_decompose: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
