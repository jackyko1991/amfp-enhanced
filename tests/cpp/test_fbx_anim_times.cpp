// Unit tests for the FBX key-time rules the ufbx loader shares with the original SDK loader.
// pixi run test-cpp
#include "../../HPL2/core/include/resources/FbxAnimTimes.h"
#include <cmath>
#include <cstdio>
#include <vector>

using namespace hpl;

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	// Whole milliseconds, truncated (KTime::GetMilliSeconds), robust to float noise.
	Expect("truncates", FbxTimeToMs(0.0333333) == 33);
	Expect("exact second", FbxTimeToMs(1.0) == 1000);
	Expect("float noise below a second", FbxTimeToMs(0.99999999999) == 1000);
	Expect("zero", FbxTimeToMs(0.0) == 0);
	Expect("key time", std::fabs(FbxKeyTime(0.0333333) - 0.033f) < 1e-6f);

	// Translation, rotation and scale keys merge into one sorted set of sample times.
	std::set<float> times;
	std::vector<double> vT = { 0.0, 0.5, 1.0 };
	std::vector<double> vR = { 0.0, 0.25, 0.5000001 };   // same millisecond as 0.5
	FbxAddKeyTimes(times, vT.begin(), vT.end());
	FbxAddKeyTimes(times, vR.begin(), vR.end());
	Expect("merged and deduplicated", times.size() == 4);
	Expect("sorted", *times.begin() == 0.0f && *times.rbegin() == 1.0f);

	// The take used is the first one at least a millisecond long; its length is its end.
	Expect("empty take skipped", !FbxTakeHasLength(0.0, 0.0004));
	Expect("take with length", FbxTakeHasLength(0.0, 1.5));
	Expect("length from end", std::fabs(FbxAnimLength(2.0416666) - 2.041f) < 1e-6f);

	if(gFailures == 0) std::printf("test_fbx_anim_times: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
