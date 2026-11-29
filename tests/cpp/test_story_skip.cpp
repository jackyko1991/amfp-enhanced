// Unit tests for the story-skip prompt (press once to show, again to skip). pixi run test-cpp
#include "../../Game/src/game/LuxStorySkip.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	// Outside a story scene the press is not ours (Esc opens the menu as usual).
	{
		cLuxStorySkip s;
		Expect("not a story scene", s.OnPress(false) == eLuxSkipResult_NotHandled);
		Expect("nothing shown", !s.IsPromptVisible() && !s.IsSkipping());
	}
	// Story scene: hidden by default; first press shows the prompt, second press skips.
	{
		cLuxStorySkip s;
		s.Update(1.0f, true);
		Expect("hidden by default", !s.IsPromptVisible());
		Expect("first press shows", s.OnPress(true) == eLuxSkipResult_Shown && s.IsPromptVisible());
		s.Update(1.0f, true);
		Expect("second press skips", s.OnPress(true) == eLuxSkipResult_Skip && s.IsSkipping());
		Expect("prompt hides while skipping", !s.IsPromptVisible());
		s.Update(5.0f, true);
		Expect("keeps skipping during the scene", s.IsSkipping());
		s.Update(0.1f, false);
		Expect("stops when the player is back in control", !s.IsSkipping() && !s.IsPromptVisible());
	}
	// The prompt hides after a few seconds without a second press.
	{
		cLuxStorySkip s;
		s.OnPress(true);
		s.Update(kLuxSkipPromptTime - 0.1f, true);
		Expect("still visible just before timeout", s.IsPromptVisible());
		s.Update(0.2f, true);
		Expect("hidden after timeout", !s.IsPromptVisible());
		Expect("a later press shows it again", s.OnPress(true) == eLuxSkipResult_Shown);
	}
	// Pressing while skipping cancels it.
	{
		cLuxStorySkip s;
		s.OnPress(true); s.OnPress(true);
		Expect("press while skipping cancels", s.OnPress(true) == eLuxSkipResult_Cancel && !s.IsSkipping());
	}
	// Safety: never fast-forward forever.
	{
		cLuxStorySkip s;
		s.OnPress(true); s.OnPress(true);
		for(int i = 0; i < 1000; ++i) s.Update(1.0f, true);
		Expect("skip gives up after the cap", !s.IsSkipping());
	}
	// The scene ending also clears a visible prompt.
	{
		cLuxStorySkip s;
		s.OnPress(true);
		s.Update(0.1f, false);
		Expect("scene end hides prompt", !s.IsPromptVisible());
	}
	// Prompt alpha fades in and out, always within 0..1.
	{
		cLuxStorySkip s;
		Expect("alpha 0 when hidden", s.PromptAlpha() == 0.0f);
		s.OnPress(true);
		s.Update(0.05f, true);
		float a = s.PromptAlpha();
		Expect("alpha in range", a > 0.0f && a <= 1.0f);
	}

	// What counts as a story scene: no control, a scripted standstill, or a scripted silent
	// crawl (slow walk while the level script has muted the world, e.g. waking up in the intro).
	Expect("no control", LuxIsStoryScene(false, 1.0f, 1.0f));
	Expect("standstill", LuxIsStoryScene(true, 0.0f, 1.0f));
	Expect("silent crawl", LuxIsStoryScene(true, 0.05f, 0.0f) && LuxIsStoryScene(true, 0.2f, 0.1f));
	Expect("slow walk with sound is gameplay", !LuxIsStoryScene(true, 0.2f, 1.0f));
	Expect("normal walk while muted is gameplay", !LuxIsStoryScene(true, 0.6f, 0.0f));
	Expect("normal play", !LuxIsStoryScene(true, 1.0f, 1.0f));

	if(gFailures == 0) std::printf("test_story_skip: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
