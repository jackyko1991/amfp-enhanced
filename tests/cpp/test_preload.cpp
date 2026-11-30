// Unit tests for picking what to preload. pixi run test-cpp
#include "../../Game/src/game/LuxPreload.h"
#include <cstdio>
#include <string>
#include <vector>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	using std::string;
	Expect("map name from an editor path", LuxPreloadMapName("E:/Amnesia_SVN/redist/maps/02_Mansion_02.map") == "02_mansion_02.map");
	Expect("map name without extension", LuxPreloadMapName("04_alley") == "04_alley.map");

	string sScript = "void OnLeave(){}\n void X(){ ChangeMap(\"04_alley.map\", \"PlayerStartArea_1\", \"\", \"\"); }\n"
					 "void Y(){ ChangeMap(\"04_alley.map\", \"b\", \"\", \"\"); ChangeMap(\"03_cellar\", \"c\", \"\", \"\"); }";
	string sMap = "<UserVariable Name=\"MapFile\" Value=\"E:/svn/maps/05_church.map\" />"
				  "<UserVariable Name=\"MapFile\" Value=\"\" />";
	std::vector<string> v = LuxPreloadNextMaps(sScript, sMap, "maps/03_cellar.map");
	Expect("next maps: script and doors, unique, not the current one, no empties",
		v.size() == 2 && v[0] == "04_alley.map" && v[1] == "05_church.map");

	string sIndex = "<FileIndex_StaticObjects NumOfFiles=\"2\">"
					"<File Id=\"0\" Path=\"static_objects/cellarbase/stairs/wood.dae\" />"
					"<File Id=\"1\" Path=\"static_objects/cellarbase/stairs/rail.dae\" />"
					"</FileIndex_StaticObjects><FileIndex_Entities NumOfFiles=\"1\">"
					"<File Id=\"0\" Path=\"entities/barrel/barrel.ent\" /></FileIndex_Entities>";
	std::vector<string> d = LuxPreloadIndexFolders(sIndex);
	Expect("folders in order, unique", d.size() == 2 && d[0] == "static_objects/cellarbase/stairs/" && d[1] == "entities/barrel/");
	Expect("no index, no folders", LuxPreloadIndexFolders("<Map />").empty());

	Expect("wanted files", LuxPreloadWanted("wood.MSH") && LuxPreloadWanted("wood_diffuse.dds") && LuxPreloadWanted("barrel.ent")
		&& !LuxPreloadWanted("wood.dae") && !LuxPreloadWanted("notes.txt") && !LuxPreloadWanted(".dds"));

	if(gFailures == 0) std::printf("test_preload: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
