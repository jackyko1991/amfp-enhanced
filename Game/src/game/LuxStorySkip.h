/*
 * AMFP-2026: story-scene skip. Story first: nothing is shown until the player presses
 * Esc / B; the first press shows "press again to skip", a second press within a few seconds
 * fast-forwards the scene, and the prompt fades away if no second press comes.
 * Pure state machine, unit tested in tests/cpp/test_story_skip.cpp.
 */
#ifndef LUX_STORY_SKIP_H
#define LUX_STORY_SKIP_H

static const float kLuxSkipPromptTime = 3.0f;   // seconds the prompt stays up
static const float kLuxSkipMaxTime = 240.0f;    // game seconds of fast-forward at most

enum eLuxSkipResult
{
	eLuxSkipResult_NotHandled,  // not a story scene: let Esc do what it normally does
	eLuxSkipResult_Shown,
	eLuxSkipResult_Skip,
	eLuxSkipResult_Cancel,
};

/** A story scene the skip can fast-forward: the player has no control, is held still by a
 *  script, or crawls in silence (slow walk while the level script has the world sound off,
 *  like waking up in the intro). Slow walking with sound on is gameplay. */
inline bool LuxIsStoryScene(bool abPlayerActive, float afMoveSpeedMul, float afScriptWorldVolume)
{
	if(abPlayerActive == false || afMoveSpeedMul <= 0.001f) return true;
	return afMoveSpeedMul < 0.3f && afScriptWorldVolume < 0.2f;
}

class cLuxStorySkip
{
public:
	cLuxStorySkip() : mbPrompt(false), mfPromptTime(0), mbSkipping(false), mfSkipTime(0) {}

	eLuxSkipResult OnPress(bool abStoryScene)
	{
		if(mbSkipping) { mbSkipping = false; return eLuxSkipResult_Cancel; }
		if(abStoryScene == false) return eLuxSkipResult_NotHandled;
		if(mbPrompt)
		{
			mbPrompt = false;
			mbSkipping = true;
			mfSkipTime = 0;
			return eLuxSkipResult_Skip;
		}
		mbPrompt = true;
		mfPromptTime = 0;
		return eLuxSkipResult_Shown;
	}

	void Update(float afTimeStep, bool abStoryScene)
	{
		if(abStoryScene == false) { mbPrompt = false; mbSkipping = false; return; }
		if(mbPrompt)
		{
			mfPromptTime += afTimeStep;
			if(mfPromptTime >= kLuxSkipPromptTime) mbPrompt = false;
		}
		if(mbSkipping)
		{
			mfSkipTime += afTimeStep;
			if(mfSkipTime >= kLuxSkipMaxTime) mbSkipping = false;
		}
	}

	bool IsPromptVisible() const { return mbPrompt; }
	bool IsSkipping() const { return mbSkipping; }

	/** Fades in over 0.2 s and out over the last 0.6 s. */
	float PromptAlpha() const
	{
		if(mbPrompt == false) return 0.0f;
		float fIn = mfPromptTime / 0.2f;
		float fOut = (kLuxSkipPromptTime - mfPromptTime) / 0.6f;
		float a = fIn < fOut ? fIn : fOut;
		return a < 0.0f ? 0.0f : (a > 1.0f ? 1.0f : a);
	}

private:
	bool mbPrompt;
	float mfPromptTime;
	bool mbSkipping;
	float mfSkipTime;
};

#endif
