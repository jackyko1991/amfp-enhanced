/*
 * AMFP-2026: the version line on the title menu (bottom right), e.g.
 * "AMFP Enhanced 0.1.0 (773e566)". The version and commit come from AmfpVersion.h, which the
 * build writes from the CMake project version and git (cmake/AmfpVersion.cmake).
 * Pure, unit tested in tests/cpp/test_version_text.cpp.
 */
#ifndef LUX_VERSION_TEXT_H
#define LUX_VERSION_TEXT_H

#include <string>

inline std::string LuxVersionText(const std::string& asVersion, const std::string& asCommit)
{
	std::string s = "AMFP Enhanced " + asVersion;
	if(asCommit.empty()) return s;
	const std::string kDirty = "-dirty";
	bool bDirty = asCommit.size() > kDirty.size() && asCommit.compare(asCommit.size() - kDirty.size(), kDirty.size(), kDirty) == 0;
	std::string sCommit = bDirty ? asCommit.substr(0, asCommit.size() - kDirty.size()) : asCommit;
	return s + " (" + sCommit + (bDirty ? ", modified)" : ")");
}

#endif
