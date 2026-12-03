// Unit tests for the first-start self-setup text changes (LuxSelfSetup.h). pixi run test-cpp
#include "../../Game/src/game/LuxSelfSetup.h"
#include <cctype>
#include <cstdio>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

int main()
{
	// main_init.cfg: every path points into amfp_enhanced/, other values stay.
	std::string sInit =
		"<MainInitConfig>\n<ConfigFiles\n\tResources = \"resources.cfg\"\n\tGame = \"config/game.cfg\"\n"
		"\tDefaultMainSettingsSDL2 = \"config/default_main_settings_sdl2.cfg\"\n"
		"\tDefaultUserKeysSDL2 = \"config/default_user_keys_sdl2.cfg\"\n\tDefaultUserSettings = \"config/default_user_settings.cfg\"\n/>\n"
		"<Directories\n\tMainSaveFolder = \"Pig\"\n\tBaseLanguageFolder = \"config/\"\n\tGameLanguageFolder = \"config/lang_main/\"\n/>\n";
	Expect("main init ok", LuxSetupMainInit(sInit));
	Expect("resources", sInit.find("Resources = \"amfp_enhanced/resources.cfg\"") != std::string::npos);
	Expect("game cfg", sInit.find("Game = \"amfp_enhanced/game.cfg\"") != std::string::npos);
	Expect("keys", sInit.find("DefaultUserKeysSDL2 = \"amfp_enhanced/default_user_keys_sdl2.cfg\"") != std::string::npos);
	Expect("user settings", sInit.find("DefaultUserSettings = \"amfp_enhanced/default_user_settings.cfg\"") != std::string::npos);
	Expect("languages", sInit.find("BaseLanguageFolder = \"amfp_enhanced/lang/\"") != std::string::npos
		&& sInit.find("GameLanguageFolder = \"amfp_enhanced/lang_main/\"") != std::string::npos);
	Expect("saves shared", sInit.find("MainSaveFolder = \"Pig\"") != std::string::npos);
	// "Game" must not match inside "GameLanguageFolder" or "DefaultMainSettings...".
	Expect("whole-word keys", sInit.find("GameLanguageFolder = \"amfp_enhanced/lang_main/\"") != std::string::npos);
	std::string sBad = "<X Resources = \"r\" />";
	Expect("missing keys fail", !LuxSetupMainInit(sBad));

	// Key defaults: hint / note on the D-pad, nothing else touched.
	std::string sKeys = "<QuestLog Primary=\"Keyboard.M\" Secondary=\"GamepadButton.Button LeftStick\" />\n"
						"<RecentText Primary=\"Keyboard.N\" Secondary=\"\" />\n<Jump Primary=\"Keyboard.Space\" Secondary=\"GamepadButton.Button A\" />\n";
	Expect("keys ok", LuxSetupUserKeys(sKeys));
	Expect("hint on D-pad right", sKeys.find("<QuestLog Primary=\"Keyboard.M\" Secondary=\"GamepadHat.Hat 0.Right\"") != std::string::npos);
	Expect("note on D-pad left", sKeys.find("<RecentText Primary=\"Keyboard.N\" Secondary=\"GamepadHat.Hat 0.Left\"") != std::string::npos);
	Expect("others kept", sKeys.find("<Jump Primary=\"Keyboard.Space\" Secondary=\"GamepadButton.Button A\"") != std::string::npos);

	// Settings: change an attribute, add a missing one, add a missing element.
	std::string sMain = "<Main ShowMenu=\"true\" />\n<Graphics TextureFilter=\"0\" SSAOSamples=\"8\" />\n";
	LuxSetupMainSettings(sMain);
	Expect("filter set", sMain.find("TextureFilter=\"2\"") != std::string::npos);
	Expect("ssao set", sMain.find("SSAOSamples=\"16\"") != std::string::npos);
	Expect("attr added", sMain.find("HDShadows=\"true\"") != std::string::npos);
	Expect("fog defaults", sMain.find("FogAmount=\"0.350000\"") != std::string::npos && sMain.find("FogColor=\"0.000000\"") != std::string::npos);
	std::string sUser = "<Game ShowHints=\"true\" />";
	LuxSetupUserSettings(sUser);
	Expect("modern user defaults", sUser.find("ScriptedMotion=\"Reduced\"") != std::string::npos
		&& sUser.find("<Input SmoothMouse=\"false\" />") != std::string::npos);
	std::string sGameCfg = "<GameCfg />";
	LuxSetupSetAttr(sGameCfg, "Game", "X", "1");   // "<Game" must not match "<GameCfg"
	Expect("element prefix not matched", sGameCfg.find("<GameCfg />") == 0 && sGameCfg.find("<Game X=\"1\" />") != std::string::npos);

	// resources.cfg: override first, once.
	std::string sRes = "<Resources>\r\n  <Directory Path=\"/fonts\" AddSubDirs=\"true\" />\r\n</Resources>";
	Expect("resources ok", LuxSetupResources(sRes));
	Expect("override first", sRes.find("/amfp_enhanced/override") < sRes.find("/fonts"));
	Expect("keeps CRLF", sRes.find("<Resources>\r\n  <Directory Path=\"/amfp_enhanced/override\"") != std::string::npos);
	std::string sTwice = sRes;
	LuxSetupResources(sTwice);
	Expect("not twice", sTwice == sRes);

	if(gFailures == 0) std::printf("test_self_setup: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
