/*
 * AMFP-2026: loading percentage for map loads. Pure, unit tested in tests/cpp/test_load_progress.cpp.
 *
 * A map change runs in phases. Two have counters from the engine (static geometry, entities); the
 * others (script compile, setup, the new map's start scripts) do not, so their progress is the time
 * spent against what that phase took the last time this map loaded (or a default on a first
 * visit). Phase shares come from those times too. The shown value never goes backwards and stays
 * below 100 until the load is done.
 */
#ifndef LUX_LOAD_PROGRESS_H
#define LUX_LOAD_PROGRESS_H

enum eLuxLoadPhase
{
	eLuxLoadPhase_Prepare,   // save the old map, compile the new map's script, read the map file
	eLuxLoadPhase_Static,    // static geometry and physics (map cache)       [counter]
	eLuxLoadPhase_Entities,  // props, enemies, lights, sounds, areas          [counter]
	eLuxLoadPhase_Setup,     // after the world load: entity setup, AI nodes
	eLuxLoadPhase_Enter,     // destroy the old map, saved state, OnStart / OnEnter scripts
	eLuxLoadPhase_LastEnum,
};

/** Typical times (ms) on a first visit, from measured cached loads. */
static const float kLuxLoadPhaseDefaultMs[eLuxLoadPhase_LastEnum] = { 300, 900, 1300, 200, 2200 };

class cLuxLoadProgress
{
public:
	cLuxLoadProgress() { Begin(0, 0); }

	/** Start a load; avExpectedMs = each phase's time from the last load of this map (or NULL). */
	void Begin(const float* avExpectedMs, unsigned long alNowMs)
	{
		float fTotal = 0;
		for(int i = 0; i < eLuxLoadPhase_LastEnum; ++i)
		{
			mvExpected[i] = (avExpectedMs && avExpectedMs[i] > 0) ? avExpectedMs[i] : kLuxLoadPhaseDefaultMs[i];
			if(mvExpected[i] < 50) mvExpected[i] = 50;
			fTotal += mvExpected[i];
			mvTaken[i] = 0;
		}
		float fStart = 0;
		for(int i = 0; i < eLuxLoadPhase_LastEnum; ++i)
		{
			mvStart[i] = fStart;
			mvShare[i] = mvExpected[i] / fTotal;
			fStart += mvShare[i];
		}
		mlPhase = eLuxLoadPhase_Prepare;
		mlPhaseStartMs = alNowMs;
		mfDone = 0; mfTotal = 0;
		mfShown = 0;
		mbActive = true;
	}

	/** Move to a later phase (earlier phases count as complete). */
	void SetPhase(int alPhase, unsigned long alNowMs)
	{
		if(alPhase <= mlPhase || alPhase >= eLuxLoadPhase_LastEnum) return;
		mvTaken[mlPhase] += (float)(alNowMs - mlPhaseStartMs);
		mlPhase = alPhase;
		mlPhaseStartMs = alNowMs;
		mfDone = 0; mfTotal = 0;
	}

	/** Counter of the current phase (static objects, entities). */
	void SetCount(int alDone, int alTotal) { mfDone = (float)alDone; mfTotal = (float)alTotal; }

	/** 0..99 while loading. */
	int Percent(unsigned long alNowMs)
	{
		if(mbActive == false) return 100;
		float fIn;
		if(mfTotal > 0) fIn = mfDone / mfTotal;
		else
		{
			// No counter: time against the expected time, easing toward (never reaching) the end.
			float t = (float)(alNowMs - mlPhaseStartMs) / mvExpected[mlPhase];
			fIn = t < 1 ? t * 0.9f : 0.9f + 0.1f * (1.0f - 1.0f / (1.0f + (t - 1.0f)));
		}
		if(fIn < 0) fIn = 0;
		if(fIn > 1) fIn = 1;
		float f = (mvStart[mlPhase] + mvShare[mlPhase] * fIn) * 100.0f;
		if(f > 99) f = 99;
		if(f > mfShown) mfShown = f;
		return (int)mfShown;
	}

	/** The load is done; avTakenMs receives each phase's time, to expect next time. */
	void Finish(unsigned long alNowMs, float* avTakenMs)
	{
		mvTaken[mlPhase] += (float)(alNowMs - mlPhaseStartMs);
		if(avTakenMs) for(int i = 0; i < eLuxLoadPhase_LastEnum; ++i) avTakenMs[i] = mvTaken[i];
		mbActive = false;
	}

	bool IsActive() const { return mbActive; }
	int GetPhase() const { return mlPhase; }

private:
	float mvExpected[eLuxLoadPhase_LastEnum];
	float mvShare[eLuxLoadPhase_LastEnum];
	float mvStart[eLuxLoadPhase_LastEnum];
	float mvTaken[eLuxLoadPhase_LastEnum];
	int mlPhase;
	unsigned long mlPhaseStartMs;
	float mfDone, mfTotal;
	float mfShown;
	bool mbActive;
};

#endif
