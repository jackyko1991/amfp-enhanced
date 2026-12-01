// Unit tests for the software gamma fallback (SoftwareGamma.h). pixi run test-cpp
#include "../../HPL2/core/include/impl/SoftwareGamma.h"
#include <cmath>
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

int main()
{
	// Same curve as SDL's gamma ramp: value ^ (1 / gamma).
	Expect("gamma 1 is identity", Near(SoftwareGammaApply(0.25f, 1.0f), 0.25f));
	Expect("gamma 2 brightens", Near(SoftwareGammaApply(0.25f, 2.0f), 0.5f));
	Expect("gamma 0.5 darkens", Near(SoftwareGammaApply(0.5f, 0.5f), 0.25f));
	Expect("black and white stay", SoftwareGammaApply(0, 1.5f) == 0 && SoftwareGammaApply(1, 1.5f) == 1);
	Expect("brighter with more gamma", SoftwareGammaApply(0.3f, 1.4f) > SoftwareGammaApply(0.3f, 1.2f));

	// Bad values are clamped, never divide by zero.
	Expect("zero clamped", Near(SoftwareGammaExponent(0), 10.0f));
	Expect("NaN clamped", Near(SoftwareGammaExponent(std::nanf("")), 10.0f));
	Expect("huge clamped", Near(SoftwareGammaExponent(1000), 0.1f));

	// Only when the hardware ramp failed, and gamma is not 1.
	Expect("hardware works: no pass", !SoftwareGammaNeeded(true, 1.5f));
	Expect("gamma 1: no pass", !SoftwareGammaNeeded(false, 1.0f) && !SoftwareGammaNeeded(false, 1.0005f));
	Expect("no hardware, gamma set: pass", SoftwareGammaNeeded(false, 1.2f) && SoftwareGammaNeeded(false, 0.8f));

	if(gFailures == 0) std::printf("test_software_gamma: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
