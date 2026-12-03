/*
 * AMFP-2026: self-setup on first start. A player unzips AMFP Enhanced into the game folder (no
 * installer); on the first start the game writes its amfp_enhanced/ config from the install's own
 * stock files, the same files tools/install_enhanced.py writes:
 *   main_init.cfg (pointing at our files), game.cfg (a copy), resources.cfg (our override folder
 *   first), default_user_keys_sdl2.cfg (hint / note on the D-pad), default_main_settings_sdl2.cfg
 *   (graphics defaults), default_user_settings.cfg (Modern preset), and copies of the stock
 *   language files next to ours. Stock files are only read, never changed.
 * The text changes here are pure, unit tested in tests/cpp/test_self_setup.cpp.
 */
#ifndef LUX_SELF_SETUP_H
#define LUX_SELF_SETUP_H

#include <cctype>
#include <string>

static const char* const kLuxSetupDir = "amfp_enhanced";

/** Replaces the quoted value of `Key = "..."` (any spacing); false if the key is missing. */
inline bool LuxSetupSetCfgValue(std::string& asText, const std::string& asKey, const std::string& asValue)
{
	size_t lPos = 0;
	while((lPos = asText.find(asKey, lPos)) != std::string::npos)
	{
		bool bWordStart = lPos == 0 || !(isalnum((unsigned char)asText[lPos - 1]) || asText[lPos - 1] == '_');
		size_t i = lPos + asKey.size();
		while(i < asText.size() && (asText[i] == ' ' || asText[i] == '\t')) ++i;
		if(bWordStart && i < asText.size() && asText[i] == '=')
		{
			++i;
			while(i < asText.size() && (asText[i] == ' ' || asText[i] == '\t')) ++i;
			if(i < asText.size() && asText[i] == '"')
			{
				size_t lEnd = asText.find('"', i + 1);
				if(lEnd == std::string::npos) return false;
				asText.replace(i + 1, lEnd - i - 1, asValue);
				return true;
			}
		}
		lPos += asKey.size();
	}
	return false;
}

/** main_init.cfg for the fork: our resources, game.cfg, key / settings defaults and language folders. */
inline bool LuxSetupMainInit(std::string& asText)
{
	const std::string sDir = std::string(kLuxSetupDir) + "/";
	const char* vKeys[][2] = {
		{ "Resources", "resources.cfg" }, { "Game", "game.cfg" },
		{ "DefaultMainSettingsSDL2", "default_main_settings_sdl2.cfg" },
		{ "DefaultUserKeysSDL2", "default_user_keys_sdl2.cfg" },
		{ "BaseLanguageFolder", "lang/" }, { "GameLanguageFolder", "lang_main/" },
	};
	for(size_t i = 0; i < sizeof(vKeys) / sizeof(vKeys[0]); ++i)
		if(!LuxSetupSetCfgValue(asText, vKeys[i][0], sDir + vKeys[i][1])) return false;
	LuxSetupSetCfgValue(asText, "DefaultUserSettings", sDir + "default_user_settings.cfg"); // optional key
	return true;
}

/** The Secondary binding of <Action Primary="..." Secondary="..." />; false if the action is missing. */
inline bool LuxSetupSetBinding(std::string& asText, const std::string& asAction, const std::string& asSecondary)
{
	size_t lTag = asText.find("<" + asAction + " ");
	if(lTag == std::string::npos) return false;
	size_t lClose = asText.find('>', lTag);
	size_t lSec = asText.find("Secondary=\"", lTag);
	if(lSec == std::string::npos || lSec > lClose) return false;
	lSec += 11;
	size_t lEnd = asText.find('"', lSec);
	if(lEnd == std::string::npos) return false;
	asText.replace(lSec, lEnd - lSec, asSecondary);
	return true;
}

/** Latest hint on D-pad right, last note on D-pad left (stock: hint on L3, note unbound). */
inline bool LuxSetupUserKeys(std::string& asText)
{
	return LuxSetupSetBinding(asText, "QuestLog", "GamepadHat.Hat 0.Right") &&
		   LuxSetupSetBinding(asText, "RecentText", "GamepadHat.Hat 0.Left");
}

/** Sets attr="value" on the first <Element ...> tag, adding the attribute (or the element). */
inline void LuxSetupSetAttr(std::string& asText, const std::string& asElement, const std::string& asAttr, const std::string& asValue)
{
	size_t lTag = std::string::npos, lFrom = 0;
	while((lFrom = asText.find("<" + asElement, lFrom)) != std::string::npos)
	{
		char c = lFrom + 1 + asElement.size() < asText.size() ? asText[lFrom + 1 + asElement.size()] : '>';
		if(c == ' ' || c == '/' || c == '>' || c == '\t' || c == '\r' || c == '\n') { lTag = lFrom; break; }
		lFrom += 1;
	}
	if(lTag == std::string::npos)
	{
		while(!asText.empty() && (asText[asText.size() - 1] == '\n' || asText[asText.size() - 1] == '\r')) asText.erase(asText.size() - 1);
		asText += "\n<" + asElement + " " + asAttr + "=\"" + asValue + "\" />\n";
		return;
	}
	size_t lEndTag = asText.find('>', lTag);
	std::string sNeedle = " " + asAttr + "=\"";
	size_t lAttr = asText.find(sNeedle, lTag);
	if(lAttr != std::string::npos && lAttr < lEndTag)
	{
		size_t lVal = lAttr + sNeedle.size();
		size_t lValEnd = asText.find('"', lVal);
		asText.replace(lVal, lValEnd - lVal, asValue);
		return;
	}
	asText.insert(lTag + 1 + asElement.size(), " " + asAttr + "=\"" + asValue + "\"");
}

/** default_main_settings: the graphics defaults of the Modern preset. */
inline void LuxSetupMainSettings(std::string& asText)
{
	const char* v[][2] = { { "TextureFilter", "2" }, { "TextureAnisotropy", "16.000000" }, { "ShadowQuality", "2" },
						   { "ParallaxQuality", "1" }, { "SSAOSamples", "16" }, { "SmoothShadows", "true" }, { "HDShadows", "true" },
						   { "FogAmount", "0.350000" }, { "FogColor", "0.000000" } }; // = LuxPresets.h Modern
	for(size_t i = 0; i < sizeof(v) / sizeof(v[0]); ++i) LuxSetupSetAttr(asText, "Graphics", v[i][0], v[i][1]);
}

/** default_user_settings: the Modern preset for new profiles (LuxPresets.h). */
inline void LuxSetupUserSettings(std::string& asText)
{
	LuxSetupSetAttr(asText, "Input", "SmoothMouse", "false");
	LuxSetupSetAttr(asText, "Game", "ScriptedMotion", "Reduced");
	LuxSetupSetAttr(asText, "Game", "ShowControlsHud", "true");
	LuxSetupSetAttr(asText, "Game", "ReduceHeadBob", "true");
}

/** resources.cfg: our override folder first, so our files win bare-name lookups. */
inline bool LuxSetupResources(std::string& asText)
{
	if(asText.find("/amfp_enhanced/override") != std::string::npos) return true;
	size_t lPos = asText.find("<Resources>");
	if(lPos == std::string::npos) return false;
	lPos += 11;
	const char* sNl = asText.find("\r\n") != std::string::npos ? "\r\n" : "\n";
	asText.insert(lPos, std::string(sNl) + "  <Directory Path=\"/amfp_enhanced/override\" AddSubDirs=\"true\" />");
	return true;
}

#endif
