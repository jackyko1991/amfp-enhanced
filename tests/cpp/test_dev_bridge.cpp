// Unit tests for the dev bridge command parser. Build and run: pixi run test-cpp
#include "../../Game/src/game/LuxDevBridgeParse.h"
#include <cstdio>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	cLuxDevCommand c;
	Expect("simple", LuxParseDevCommand("7 ping", c) && c.mlId == 7 && c.msName == "ping" && c.msArgs.empty());
	Expect("args keep spaces", LuxParseDevCommand("12 script SetPlayerActive(true); GiveHint(\"a b\", \"c\", \"d\", 0);", c)
		&& c.mlId == 12 && c.msName == "script" && c.msArgs == "SetPlayerActive(true); GiveHint(\"a b\", \"c\", \"d\", 0);");
	Expect("windows path", LuxParseDevCommand("3 screenshot C:\\tmp dir\\a.png", c) && c.msArgs == "C:\\tmp dir\\a.png");
	Expect("trailing CR stripped", LuxParseDevCommand("4 state\r", c) && c.msName == "state" && c.msArgs.empty());
	Expect("extra spaces", LuxParseDevCommand("  5   quit  ", c) && c.mlId == 5 && c.msName == "quit" && c.msArgs.empty());
	Expect("empty line rejected", !LuxParseDevCommand("", c));
	Expect("comment rejected", !LuxParseDevCommand("# note", c));
	Expect("missing id rejected", !LuxParseDevCommand("ping", c));
	Expect("missing name rejected", !LuxParseDevCommand("9", c));
	Expect("negative id rejected", !LuxParseDevCommand("-1 ping", c));

	if(gFailures == 0) std::printf("test_dev_bridge: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
