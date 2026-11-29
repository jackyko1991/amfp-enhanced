/*
 * AMFP-2026: FBX animation key times as the original Autodesk FBX SDK loader saw them.
 * The SDK loader read every key time as whole milliseconds (KTime::GetMilliSeconds truncates),
 * merged the translation / rotation / scale keys of a bone into one sorted set and sampled
 * the bone at each of those times. The ufbx loader (MeshLoaderFBX.cpp) does the same so its
 * output matches the .anm files the original loader cached. Pure, unit tested in
 * tests/cpp/test_fbx_anim_times.cpp.
 */
#ifndef HPL_FBX_ANIM_TIMES_H
#define HPL_FBX_ANIM_TIMES_H

#include <cmath>
#include <set>

namespace hpl {

/** Seconds -> whole milliseconds, truncated like KTime::GetMilliSeconds. A tiny tolerance keeps
 *  times stored as 0.99999999 s on 999 ms's right side (1000). */
inline long long FbxTimeToMs(double afSeconds)
{
	return (long long)std::floor(afSeconds * 1000.0 + 1e-6);
}

/** The time the SDK loader stored for a key: its whole milliseconds, in seconds. */
inline float FbxKeyTime(double afSeconds)
{
	return (float)FbxTimeToMs(afSeconds) / 1000.0f;
}

/** Adds key times (seconds) to the bone's sorted set of sample times. */
template<class tIt>
inline void FbxAddKeyTimes(std::set<float>& aTimes, tIt aBegin, tIt aEnd)
{
	for(tIt it = aBegin; it != aEnd; ++it) aTimes.insert(FbxKeyTime(*it));
}

/** Length the SDK loader gave an animation: the take's end in whole milliseconds, in seconds. */
inline float FbxAnimLength(double afEndSeconds)
{
	return (float)FbxTimeToMs(afEndSeconds) / 1000.0f;
}

/** The SDK loader used the first take whose span is at least one millisecond. */
inline bool FbxTakeHasLength(double afBeginSeconds, double afEndSeconds)
{
	return FbxTimeToMs(afEndSeconds) - FbxTimeToMs(afBeginSeconds) > 0;
}

}

#endif
