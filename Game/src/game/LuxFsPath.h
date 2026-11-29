/*
 * AMFP-2026: file paths for std::fstream / remove on every platform. MSVC takes the engine's
 * wide paths directly; Linux and macOS take UTF-8.
 */
#ifndef LUX_FS_PATH_H
#define LUX_FS_PATH_H

#include "LuxBase.h"
#include <cstdio>

#ifdef WIN32
// Usable as a constructor argument: the wide string is the caller's.
#define LUX_FS_PATH(asWide) (asWide).c_str()
inline int LuxRemoveFile(const tWString& asPath) { return _wremove(asPath.c_str()); }
#else
// The temporary UTF-8 string lives until the end of the full expression (the open call).
#define LUX_FS_PATH(asWide) cString::S16BitToUTF8(asWide).c_str()
inline int LuxRemoveFile(const tWString& asPath) { return std::remove(cString::S16BitToUTF8(asPath).c_str()); }
#endif

#endif
