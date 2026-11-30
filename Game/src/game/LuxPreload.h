/*
 * AMFP-2026: what to preload while playing. A low-priority thread reads the next map's files
 * into the OS file cache (LuxPreloader.cpp), so the first visit loads from memory, not disk.
 * Pure parsing, unit tested in tests/cpp/test_preload.cpp.
 */
#ifndef LUX_PRELOAD_H
#define LUX_PRELOAD_H

#include <string>
#include <vector>

inline std::string LuxPreloadLower(std::string s)
{
	for(size_t i = 0; i < s.size(); ++i) if(s[i] >= 'A' && s[i] <= 'Z') s[i] = (char)(s[i] - 'A' + 'a');
	return s;
}

/** "E:/svn/maps/02_Mansion_02" -> "02_mansion_02.map" */
inline std::string LuxPreloadMapName(const std::string& asPath)
{
	size_t lSlash = asPath.find_last_of("/\\");
	std::string s = lSlash == std::string::npos ? asPath : asPath.substr(lSlash + 1);
	s = LuxPreloadLower(s);
	if(s.size() < 4 || s.compare(s.size() - 4, 4, ".map") != 0) s += ".map";
	return s;
}

inline void LuxPreloadAddUnique(std::vector<std::string>& avList, const std::string& asX)
{
	for(size_t i = 0; i < avList.size(); ++i) if(avList[i] == asX) return;
	avList.push_back(asX);
}

/** Maps reachable from here: the script's ChangeMap("...") calls and level doors' MapFile values. */
inline std::vector<std::string> LuxPreloadNextMaps(const std::string& asScript, const std::string& asMapXml, const std::string& asCurrentMap)
{
	std::vector<std::string> vOut;
	std::string sCurrent = LuxPreloadMapName(asCurrentMap);
	const char* vKeys[2] = { "ChangeMap(\"", "Name=\"MapFile\" Value=\"" };
	const std::string* vTexts[2] = { &asScript, &asMapXml };
	for(int k = 0; k < 2; ++k)
	{
		const std::string& s = *vTexts[k];
		std::string sKey = vKeys[k];
		for(size_t i = s.find(sKey); i != std::string::npos; i = s.find(sKey, i + 1))
		{
			size_t a = i + sKey.size(), b = s.find('"', a);
			if(b == std::string::npos || b == a) continue;
			std::string sMap = LuxPreloadMapName(s.substr(a, b - a));
			if(sMap != sCurrent && sMap != ".map") LuxPreloadAddUnique(vOut, sMap);
		}
	}
	return vOut;
}

/** Folders of the files a map uses (its FileIndex: static objects, entities, decals), in order. */
inline std::vector<std::string> LuxPreloadIndexFolders(const std::string& asMapXml)
{
	std::vector<std::string> vOut;
	std::string sKey = "<File Id=\"";
	for(size_t i = asMapXml.find(sKey); i != std::string::npos; i = asMapXml.find(sKey, i + 1))
	{
		size_t p = asMapXml.find("Path=\"", i);
		size_t lEnd = asMapXml.find('>', i);
		if(p == std::string::npos || p > lEnd) continue;
		p += 6;
		size_t q = asMapXml.find('"', p);
		if(q == std::string::npos) continue;
		std::string sPath = asMapXml.substr(p, q - p);
		size_t lSlash = sPath.find_last_of("/\\");
		if(lSlash == std::string::npos) continue;
		LuxPreloadAddUnique(vOut, sPath.substr(0, lSlash + 1));
	}
	return vOut;
}

/** Files worth warming in those folders (models, materials, textures, entity and animation data). */
inline bool LuxPreloadWanted(const std::string& asFile)
{
	std::string s = LuxPreloadLower(asFile);
	const char* vExt[] = { ".msh", ".mat", ".dds", ".ent", ".anm", ".tga", ".png", ".jpg" };
	for(int i = 0; i < 8; ++i)
	{
		size_t n = std::string(vExt[i]).size();
		if(s.size() > n && s.compare(s.size() - n, n, vExt[i]) == 0) return true;
	}
	return false;
}

#endif
