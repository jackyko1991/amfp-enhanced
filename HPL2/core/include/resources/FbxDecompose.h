/*
 * AMFP-2026: split a bone matrix into translation, rotation and scale the way the Autodesk
 * FBX SDK did (KFbxXMatrix GetT / GetR / GetS), so the ufbx loader reproduces the original
 * loader's rest poses and keys. A mirrored matrix (negative determinant) can be split in two
 * valid ways; the SDK made all three scales negative and kept a proper rotation, whereas
 * ufbx flips one axis, and the two differ by a 180-degree turn on mirrored bones.
 * Pure (column vectors, translation in column 3), unit tested in tests/cpp/test_fbx_decompose.cpp.
 */
#ifndef HPL_FBX_DECOMPOSE_H
#define HPL_FBX_DECOMPOSE_H

#include <cmath>

namespace hpl {

struct FbxTrs
{
	double t[3];
	double r[3][3]; // proper rotation (determinant +1)
	double s[3];
};

inline FbxTrs FbxDecomposeSdk(const double m[3][4])
{
	FbxTrs out;
	for(int i = 0; i < 3; ++i) out.t[i] = m[i][3];

	double det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
			   + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
	double sign = det < 0 ? -1.0 : 1.0;

	for(int c = 0; c < 3; ++c)
	{
		double len = std::sqrt(m[0][c] * m[0][c] + m[1][c] * m[1][c] + m[2][c] * m[2][c]);
		out.s[c] = sign * len;
		for(int r = 0; r < 3; ++r) out.r[r][c] = out.s[c] != 0 ? m[r][c] / out.s[c] : (r == c ? 1.0 : 0.0);
	}
	return out;
}

/** Rotation matrix -> quaternion (w, x, y, z). */
inline void FbxRotationToQuat(const double r[3][3], double q[4])
{
	double trace = r[0][0] + r[1][1] + r[2][2];
	if(trace > 0)
	{
		double s = std::sqrt(trace + 1.0) * 2.0;
		q[0] = 0.25 * s;
		q[1] = (r[2][1] - r[1][2]) / s;
		q[2] = (r[0][2] - r[2][0]) / s;
		q[3] = (r[1][0] - r[0][1]) / s;
	}
	else if(r[0][0] > r[1][1] && r[0][0] > r[2][2])
	{
		double s = std::sqrt(1.0 + r[0][0] - r[1][1] - r[2][2]) * 2.0;
		q[0] = (r[2][1] - r[1][2]) / s;
		q[1] = 0.25 * s;
		q[2] = (r[0][1] + r[1][0]) / s;
		q[3] = (r[0][2] + r[2][0]) / s;
	}
	else if(r[1][1] > r[2][2])
	{
		double s = std::sqrt(1.0 + r[1][1] - r[0][0] - r[2][2]) * 2.0;
		q[0] = (r[0][2] - r[2][0]) / s;
		q[1] = (r[0][1] + r[1][0]) / s;
		q[2] = 0.25 * s;
		q[3] = (r[1][2] + r[2][1]) / s;
	}
	else
	{
		double s = std::sqrt(1.0 + r[2][2] - r[0][0] - r[1][1]) * 2.0;
		q[0] = (r[1][0] - r[0][1]) / s;
		q[1] = (r[0][2] + r[2][0]) / s;
		q[2] = (r[1][2] + r[2][1]) / s;
		q[3] = 0.25 * s;
	}
}

}

#endif
