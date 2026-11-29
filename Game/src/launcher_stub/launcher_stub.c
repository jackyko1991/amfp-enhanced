/*
 * AMFP Enhanced: root launcher (aamfp_enhanced.exe), Windows only.
 *
 * The 64-bit game and its DLLs live in amfp_enhanced\bin, because the game folder already holds
 * the original game's 32-bit DLLs with the same names (SDL2.dll, OpenAL32.dll, ...). This tiny
 * exe imports only Windows itself, so it can sit next to them under the name players, Steam
 * launch options and shortcuts already use. It starts amfp_enhanced\bin\AmnesiaAMFP.exe with
 * the game folder as working directory, passes the command line on and waits for it (Steam
 * counts play time until the game closes).
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <wchar.h>

static const wchar_t kGameExe[] = L"amfp_enhanced\\bin\\AmnesiaAMFP.exe";

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPWSTR lpCmdLine, int nShow)
{
	wchar_t dir[MAX_PATH], exe[MAX_PATH * 2], cmd[32768];
	DWORD n = GetModuleFileNameW(NULL, dir, MAX_PATH);
	if(n == 0 || n >= MAX_PATH) return 1;
	wchar_t* slash = wcsrchr(dir, L'\\');
	if(slash) *slash = 0;

	_snwprintf_s(exe, _countof(exe), _TRUNCATE, L"%s\\%s", dir, kGameExe);
	_snwprintf_s(cmd, _countof(cmd), _TRUNCATE, L"\"%s\" %s", exe, lpCmdLine ? lpCmdLine : L"");

	STARTUPINFOW si;
	PROCESS_INFORMATION pi;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	ZeroMemory(&pi, sizeof(pi));
	if(!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi))
	{
		wchar_t msg[MAX_PATH * 3];
		_snwprintf_s(msg, _countof(msg), _TRUNCATE,
			L"Could not start %s\n\nReinstall AMFP Enhanced into this game folder.", exe);
		MessageBoxW(NULL, msg, L"AMFP Enhanced", MB_OK | MB_ICONERROR);
		return 1;
	}
	WaitForSingleObject(pi.hProcess, INFINITE);
	DWORD code = 0;
	GetExitCodeProcess(pi.hProcess, &code);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return (int)code;
}
