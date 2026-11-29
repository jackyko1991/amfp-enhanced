/*
 * AMFP-2026: parsing for the dev bridge (LuxDevBridge.cpp). A command line is
 * "<id> <name> [args...]"; args are the rest of the line, spaces kept.
 * Unit tested in tests/cpp/test_dev_bridge.cpp.
 */
#ifndef LUX_DEV_BRIDGE_PARSE_H
#define LUX_DEV_BRIDGE_PARSE_H

#include <cstdlib>
#include <string>

struct cLuxDevCommand
{
	int mlId;
	std::string msName;
	std::string msArgs;
};

inline bool LuxParseDevCommand(const std::string& asLine, cLuxDevCommand& aCmd)
{
	std::string s = asLine;
	while(!s.empty() && (s[s.size()-1] == '\r' || s[s.size()-1] == '\n' || s[s.size()-1] == ' ')) s.erase(s.size()-1);
	size_t p = s.find_first_not_of(' ');
	if(p == std::string::npos || s[p] == '#') return false;

	// id: non-negative decimal
	size_t lIdEnd = p;
	while(lIdEnd < s.size() && s[lIdEnd] >= '0' && s[lIdEnd] <= '9') ++lIdEnd;
	if(lIdEnd == p || (lIdEnd < s.size() && s[lIdEnd] != ' ')) return false;
	aCmd.mlId = std::atoi(s.substr(p, lIdEnd - p).c_str());

	size_t lNameStart = s.find_first_not_of(' ', lIdEnd);
	if(lNameStart == std::string::npos) return false;
	size_t lNameEnd = s.find(' ', lNameStart);
	aCmd.msName = s.substr(lNameStart, lNameEnd == std::string::npos ? std::string::npos : lNameEnd - lNameStart);
	aCmd.msArgs = "";
	if(lNameEnd != std::string::npos)
	{
		size_t lArgs = s.find_first_not_of(' ', lNameEnd);
		if(lArgs != std::string::npos) aCmd.msArgs = s.substr(lArgs);
	}
	return true;
}

#endif
