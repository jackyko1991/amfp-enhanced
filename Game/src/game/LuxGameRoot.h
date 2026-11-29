/*
 * AMFP-2026: the game folder the Windows exe works from. The 64-bit exe and its DLLs live in
 * <game>/amfp_enhanced/bin, apart from the original game's 32-bit DLLs of the same names.
 * The root launcher (aamfp_enhanced.exe, Steam, shortcuts) starts it with the game folder as
 * working directory; when it is started from bin directly, it switches there itself.
 * Pure (paths as strings), unit tested in tests/cpp/test_game_root.cpp.
 */
#ifndef LUX_GAME_ROOT_H
#define LUX_GAME_ROOT_H

#include <string>

/** The folder of a file path ("C:/a/b/c.exe" -> "C:/a/b"); either slash; "" if none. */
template<class tStr>
inline tStr LuxParentDir(const tStr& asPath)
{
	size_t lPos = asPath.find_last_of(typename tStr::value_type('/')) ;
	size_t lPos2 = asPath.find_last_of(typename tStr::value_type('\\'));
	if(lPos == tStr::npos || (lPos2 != tStr::npos && lPos2 > lPos)) lPos = lPos2;
	return lPos == tStr::npos ? tStr() : asPath.substr(0, lPos);
}

/** Last path component, compared case-insensitively against an ASCII name. */
template<class tStr>
inline bool LuxDirNameIs(const tStr& asDir, const char* asName)
{
	size_t lStart = asDir.find_last_of(typename tStr::value_type('/'));
	size_t lStart2 = asDir.find_last_of(typename tStr::value_type('\\'));
	if(lStart == tStr::npos || (lStart2 != tStr::npos && lStart2 > lStart)) lStart = lStart2;
	lStart = lStart == tStr::npos ? 0 : lStart + 1;
	size_t n = 0;
	for(; asName[n]; ++n)
	{
		if(lStart + n >= asDir.size()) return false;
		typename tStr::value_type c = asDir[lStart + n];
		if(c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
		if(c != (typename tStr::value_type)asName[n]) return false;
	}
	return lStart + n == asDir.size();
}

/** Game folder for an exe at <game>/amfp_enhanced/bin/<exe>; "" when the exe is elsewhere. */
template<class tStr>
inline tStr LuxGameRootFromExe(const tStr& asExePath)
{
	tStr sBin = LuxParentDir(asExePath);
	if(LuxDirNameIs(sBin, "bin") == false) return tStr();
	tStr sEnhanced = LuxParentDir(sBin);
	if(LuxDirNameIs(sEnhanced, "amfp_enhanced") == false) return tStr();
	return LuxParentDir(sEnhanced);
}

#endif
