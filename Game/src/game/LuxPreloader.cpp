// AMFP-2026: see LuxPreloader.h
#include "LuxPreloader.h"
#include "LuxPreload.h"
#include <chrono>
#include <vector>
#ifdef WIN32
#include <windows.h>
#endif

static const long long kLuxPreloadBudget = 1536LL * 1024 * 1024;   // per map change
static const size_t kLuxPreloadChunk = 1024 * 1024;

void cLuxPreloader::Start(const tWString& asMapFile, const tWString& asCacheFolder)
{
	Stop();
	if(gpBase->mpUserConfig->GetBool("Game", "PreloadNextMap", true) == false) return;
	mbStop = false; mlFiles = 0; mlBytes = 0; mbFinished = false;
	msMapName = cString::To8Char(cString::GetFileNameW(asMapFile));
	mThread = std::thread(&cLuxPreloader::Run, this, asMapFile, asCacheFolder);
}

void cLuxPreloader::Stop()
{
	if(mThread.joinable() == false) return;
	mbStop = true;
	mThread.join();
	Log("AMFP-2026: preloaded %d files, %d MB for the maps after %s (%s)\n", (int)mlFiles, (int)(mlBytes / (1024 * 1024)),
		msMapName.c_str(), mbFinished ? "complete" : "stopped by the next load");
}

static std::string ReadAll(const tWString& asPath)
{
	std::string s;
	FILE* pFile = cPlatform::OpenFile(asPath, _W("rb"));
	if(pFile == NULL) return s;
	char vBuf[65536];
	size_t n;
	while((n = fread(vBuf, 1, sizeof(vBuf), pFile)) > 0) s.append(vBuf, n);
	fclose(pFile);
	return s;
}

void cLuxPreloader::Run(tWString asMapFile, tWString asCacheFolder)
{
#ifdef WIN32
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
#endif
	std::vector<char> vChunk(kLuxPreloadChunk);
	// Read one file into nothing, a chunk at a time, gently; false when stopped or over budget.
	auto Warm = [&](const tWString& asPath) -> bool
	{
		if(mbStop || mlBytes >= kLuxPreloadBudget) return false;
		FILE* pFile = cPlatform::OpenFile(asPath, _W("rb"));
		if(pFile == NULL) return true;
		size_t n;
		while(mbStop == false && (n = fread(vChunk.data(), 1, vChunk.size(), pFile)) > 0)
		{
			mlBytes += (long long)n;
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		fclose(pFile);
		++mlFiles;
		return mbStop == false;
	};

	tWString sFolder = cString::GetFilePathW(asMapFile);
	tWString sCurrent = cString::GetFileNameW(asMapFile);
	std::string sScript = ReadAll(cString::SetFileExtW(asMapFile, _W("hps")));
	std::string sXml = ReadAll(asMapFile);
	std::vector<std::string> vNext = LuxPreloadNextMaps(sScript, sXml, cString::To8Char(sCurrent));

	for(size_t m = 0; m < vNext.size() && m < 2 && mbStop == false; ++m)
	{
		tWString sNext = cString::To16Char(vNext[m]);
		// Our map cache first (the biggest file and the first thing a load reads), then the map.
		if(asCacheFolder.empty() == false)
		{
			if(!Warm(asCacheFolder + cString::SetFileExtW(sNext, _W("map_cache")))) return;
			if(!Warm(asCacheFolder + cString::SetFileExtW(sNext, _W("map_cache_fastload")))) return;
		}
		tWString sNextPath = sFolder + sNext;
		std::string sNextXml = ReadAll(sNextPath);
		mlBytes += (long long)sNextXml.size();
		if(!Warm(cString::SetFileExtW(sNextPath, _W("hps")))) return;

		std::vector<std::string> vDirs = LuxPreloadIndexFolders(sNextXml);
		for(size_t d = 0; d < vDirs.size(); ++d)
		{
			tWString sDir = cString::To16Char(vDirs[d]);
			tWStringList lstFiles;
			cPlatform::FindFilesInDir(lstFiles, sDir, _W("*.*"));
			for(tWStringListIt it = lstFiles.begin(); it != lstFiles.end(); ++it)
				if(LuxPreloadWanted(cString::To8Char(*it)) && !Warm(sDir + *it)) return;
		}
	}
	mbFinished = true;
}
