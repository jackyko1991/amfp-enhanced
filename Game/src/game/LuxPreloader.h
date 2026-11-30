/*
 * AMFP-2026: warms the OS file cache with the next map's files while the player is in this one
 * (LuxPreload.h picks the files). A low-priority thread only reads files and drops the bytes:
 * no engine or GL state is touched, so it is safe beside the game. Stopped before every load.
 */
#ifndef LUX_PRELOADER_H
#define LUX_PRELOADER_H

#include "LuxBase.h"
#include <atomic>
#include <thread>

class cLuxPreloader
{
public:
	cLuxPreloader() : mbStop(false), mlFiles(0), mlBytes(0), mbFinished(false) {}
	~cLuxPreloader() { Stop(); }

	/** asMapFile: the current map's full path (its folder holds the next maps). */
	void Start(const tWString& asMapFile, const tWString& asCacheFolder);
	/** Stops and waits (a read stops within one 1 MB chunk); logs what was warmed. */
	void Stop();

private:
	void Run(tWString asMapFile, tWString asCacheFolder);
	std::thread mThread;
	std::atomic<bool> mbStop;
	std::atomic<int> mlFiles;
	std::atomic<long long> mlBytes;
	std::atomic<bool> mbFinished;
	tString msMapName;
};

#endif
