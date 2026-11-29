// Unit tests for LuxDedupVideoModes. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxVideoModeList.h"
#include <cstdio>

struct Size { int x, y; bool operator==(const Size &o) const { return x == o.x && y == o.y; } };
struct Mode { int mlDisplay; Size mvScreenSize; int mlRefreshRate; };

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	// Duplicates of one size keep the highest refresh rate, whichever comes first.
	{
		Mode a[] = { {0,{1920,1080},60}, {0,{1920,1080},144}, {0,{1920,1080},120}, {0,{2560,1440},60} };
		std::vector<Mode> v(a, a + 4);
		LuxDedupVideoModes(v);
		Expect("collapsed to two modes", v.size() == 2);
		Expect("kept 1080p", v.size() > 0 && v[0].mvScreenSize.x == 1920);
		Expect("1080p has highest refresh 144", v.size() > 0 && v[0].mlRefreshRate == 144);
		Expect("kept 1440p", v.size() > 1 && v[1].mvScreenSize.x == 2560);
	}
	// Same size on two displays stays as two entries (one per monitor).
	{
		Mode a[] = { {0,{1920,1080},60}, {1,{1920,1080},60} };
		std::vector<Mode> v(a, a + 2);
		LuxDedupVideoModes(v);
		Expect("one entry per display", v.size() == 2);
		Expect("display order kept", v.size() == 2 && v[0].mlDisplay == 0 && v[1].mlDisplay == 1);
	}
	// No duplicates: unchanged.
	{
		Mode a[] = { {0,{1280,720},60}, {0,{1920,1080},60}, {0,{3840,2160},60} };
		std::vector<Mode> v(a, a + 3);
		LuxDedupVideoModes(v);
		Expect("unique list unchanged", v.size() == 3 && v[2].mvScreenSize.x == 3840);
	}
	// Empty list is fine.
	{
		std::vector<Mode> v;
		LuxDedupVideoModes(v);
		Expect("empty ok", v.empty());
	}

	if(gFailures == 0) std::printf("test_video_mode_list: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
