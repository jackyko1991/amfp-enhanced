/*
 * AMFP-2026: gamma (Options > Gamma) when the display cannot do it. The game sets gamma with
 * SDL_SetWindowBrightness, a hardware gamma ramp. SDL3 (under sdl2-compat on macOS, and on
 * Wayland) has no gamma ramps, so the call fails and the slider did nothing. Then the last thing
 * drawn each frame is a full-screen pass with the same curve SDL's ramp used:
 * out = in ^ (1 / gamma). Gamma 1 costs nothing. Pure, unit tested in tests/cpp/test_software_gamma.cpp.
 */
#ifndef HPL_SOFTWARE_GAMMA_H
#define HPL_SOFTWARE_GAMMA_H

#include <cmath>

/** The exponent applied to each colour channel (SDL_CalculateGammaRamp: 1 / gamma). */
inline float SoftwareGammaExponent(float afGamma)
{
	if(!(afGamma > 0.1f)) afGamma = 0.1f; // also catches NaN
	if(afGamma > 10.0f) afGamma = 10.0f;
	return 1.0f / afGamma;
}

/** Draw the pass this frame: hardware gamma failed and gamma is not (about) 1. */
inline bool SoftwareGammaNeeded(bool abHardwareGammaWorks, float afGamma)
{
	return !abHardwareGammaWorks && std::fabs(afGamma - 1.0f) > 0.001f;
}

/** One channel through the curve, 0..1 (what the shader does; for tests and references). */
inline float SoftwareGammaApply(float afValue, float afGamma)
{
	if(afValue <= 0) return 0;
	if(afValue >= 1) return 1;
	return std::pow(afValue, SoftwareGammaExponent(afGamma));
}

// GLSL 1.10 (OpenGL 2.x compatibility contexts, including macOS 2.1): a full-screen quad given
// in clip space, sampling the copied back buffer.
static const char* const kSoftwareGammaVS =
	"void main() { gl_TexCoord[0] = gl_MultiTexCoord0; gl_Position = gl_Vertex; }\n";
static const char* const kSoftwareGammaFS =
	"uniform sampler2D tex; uniform float exponent;\n"
	"void main() { vec3 c = texture2D(tex, gl_TexCoord[0].st).rgb;\n"
	"  gl_FragColor = vec4(pow(max(c, vec3(0.0)), vec3(exponent)), 1.0); }\n";

#endif
