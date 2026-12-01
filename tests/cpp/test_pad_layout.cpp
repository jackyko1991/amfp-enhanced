// Unit tests for the Classic / Modern gamepad layouts and sprint toggle. pixi run test-cpp
#include "../../Game/src/game/LuxPadLayout.h"
#include <cstdio>
#include <cstring>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

static std::string Pad(int alLayout, const char* asAction)
{
	const char* s = LuxPadLayoutInput(alLayout, asAction);
	return s ? s : "(not in layout)";
}

int main()
{
	// Classic: the original game's layout, hint / note on the D-pad, nothing on the unused Inventory.
	Expect("classic interact RB", Pad(eLuxPadLayout_Classic, "Interact") == std::string(LUX_PAD_RB));
	Expect("classic throw LB", Pad(eLuxPadLayout_Classic, "Attack") == std::string(LUX_PAD_LB));
	Expect("classic run LT", Pad(eLuxPadLayout_Classic, "Run") == std::string(LUX_PAD_LT));
	Expect("classic lean RT", Pad(eLuxPadLayout_Classic, "Lean") == std::string(LUX_PAD_RT));
	Expect("classic journal Y", Pad(eLuxPadLayout_Classic, "Journal") == std::string(LUX_PAD_Y));
	Expect("classic hint D-pad right", Pad(eLuxPadLayout_Classic, "QuestLog") == std::string(LUX_PAD_RIGHT));
	Expect("classic note D-pad left", Pad(eLuxPadLayout_Classic, "RecentText") == std::string(LUX_PAD_LEFT));
	Expect("classic inventory cleared", Pad(eLuxPadLayout_Classic, "Inventory") == "");
#ifdef _WIN32
	Expect("movement on the left stick, Windows axis numbers", Pad(eLuxPadLayout_Classic, "Forward") == "GamepadAxis.Axis 1.Negative"
		&& Pad(eLuxPadLayout_Modern, "Left") == "GamepadAxis.Axis 0.Negative");
#else
	Expect("movement on the left stick, SDL2 axis names", Pad(eLuxPadLayout_Classic, "Forward") == "GamepadAxis.Axis LeftY.Negative"
		&& Pad(eLuxPadLayout_Modern, "Left") == "GamepadAxis.Axis LeftX.Negative");
#endif
	Expect("menus / pause not in layouts", Pad(eLuxPadLayout_Classic, "Exit") == "(not in layout)");
	// Windows parses only numbered buttons and axes, macOS / Linux only names (HPL2
	// iGamepad::StringTo*); hats parse everywhere. A wrong form is silently no input.
	for(int k = 0; k < eLuxPadLayout_LastEnum; ++k)
		for(int i = 0; i < LuxPadLayoutCount(k); ++i)
		{
			const char* sIn = LuxPadLayoutAt(k, i).msInput;
#ifdef _WIN32
			if(std::strstr(sIn, "Shoulder") || std::strstr(sIn, "Dpad") || std::strstr(sIn, "Trigger") || std::strstr(sIn, "Button A"))
			{ std::printf("FAIL named input %s\n", sIn); ++gFailures; }
#else
			const char* vNumbered[] = { "Button 0", "Button 1", "Button 2", "Button 3", "Button 4", "Button 5",
										"Button 6", "Button 8", "Button 9", "Axis 0", "Axis 1", "Axis 2" };
			for(size_t n = 0; n < sizeof(vNumbered) / sizeof(vNumbered[0]); ++n)
				if(std::strstr(sIn, vNumbered[n]) && std::strstr(sIn, "Hat") == NULL)
				{ std::printf("FAIL numbered input %s\n", sIn); ++gFailures; }
#endif
		}

	// Modern (user approved): RT interact, LT lean, RB throw, Y journal, L3 sprint toggle.
	Expect("modern interact RT", Pad(eLuxPadLayout_Modern, "Interact") == std::string(LUX_PAD_RT));
	Expect("modern lean LT", Pad(eLuxPadLayout_Modern, "Lean") == std::string(LUX_PAD_LT));
	Expect("modern throw RB", Pad(eLuxPadLayout_Modern, "Attack") == std::string(LUX_PAD_RB));
	Expect("modern journal Y (user decision; View too, as an alias)", Pad(eLuxPadLayout_Modern, "Journal") == std::string(LUX_PAD_Y));
	Expect("layout revision", kLuxPadLayoutRevision >= 3);
	Expect("modern run is the L3 toggle", Pad(eLuxPadLayout_Modern, "Run") == "" && LuxPadLayoutSprintToggle(eLuxPadLayout_Modern));
	Expect("classic run is held", !LuxPadLayoutSprintToggle(eLuxPadLayout_Classic));
	Expect("same jump / crouch / lantern", Pad(eLuxPadLayout_Modern, "Jump") == std::string(LUX_PAD_A)
		&& Pad(eLuxPadLayout_Modern, "Crouch") == std::string(LUX_PAD_B) && Pad(eLuxPadLayout_Modern, "Lantern") == std::string(LUX_PAD_X));

	// No pad input is used twice inside one layout.
	for(int l = 0; l < eLuxPadLayout_LastEnum; ++l)
	{
		int n = LuxPadLayoutCount(l);
		for(int i = 0; i < n; ++i)
			for(int j = i + 1; j < n; ++j)
			{
				const cLuxPadBinding& a = LuxPadLayoutAt(l, i);
				const cLuxPadBinding& b = LuxPadLayoutAt(l, j);
				if(a.msInput[0] && std::strcmp(a.msInput, b.msInput) == 0) { std::printf("FAIL layout %d: %s and %s share %s\n", l, a.msAction, b.msAction, a.msInput); ++gFailures; }
			}
	}

	// Rewriting a profile's two slots: keyboard / mouse stay first, old pad inputs go.
	{
		std::string p, s;
		LuxMergePadInput("Keyboard.M", "GamepadButton.Button 8", LUX_PAD_RIGHT, p, s);
		Expect("keeps key, replaces pad", p == "Keyboard.M" && s == std::string(LUX_PAD_RIGHT));
		LuxMergePadInput("GamepadAxis.Axis 2.Negative", "", LUX_PAD_LT, p, s);
		Expect("pad-only action", p == std::string(LUX_PAD_LT) && s == "");
		LuxMergePadInput("Keyboard.Tab", "GamepadButton.Button 1", "", p, s);
		Expect("cleared pad input", p == "Keyboard.Tab" && s == "");
		LuxMergePadInput("GamepadButton.Button 3", "Keyboard.J", LUX_PAD_VIEW, p, s);
		Expect("key moves first", p == "Keyboard.J" && s == std::string(LUX_PAD_VIEW));
	}

	// Sprint toggle: click to sprint, stops when you stop moving, click again to stop.
	{
		cLuxSprintToggle t;
		Expect("off", !t.IsOn());
		t.Update(true, 1.0f);  Expect("click starts", t.IsOn());
		t.Update(false, 1.0f); Expect("keeps sprinting", t.IsOn());
		t.Update(true, 1.0f);  Expect("click stops", !t.IsOn());
		t.Update(true, 1.0f);  t.Update(false, 0.05f);
		Expect("stopping ends it", !t.IsOn());
		t.Update(true, 0.0f);  Expect("standing click arms it", t.IsOn());
		t.Update(false, 0.0f); Expect("armed while still", t.IsOn());
		t.Update(false, 0.8f); t.Update(false, 0.0f);
		Expect("ends after moving then stopping", !t.IsOn());
	}

	if(gFailures == 0) std::printf("test_pad_layout: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
