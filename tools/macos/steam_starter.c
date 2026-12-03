/*
 * AMFP Enhanced: a 64-bit starter for Steam's Play button on macOS.
 *
 * Steam starts the Mac game as <game>/AmnesiaAMFP.app, whose program (AmnesiaAMFPSteam) is a
 * 32-bit i386 file that no macOS since 10.15 can run, so Steam refuses with "32-bit applications
 * are no longer supported" before it reads any launch options. Put in that file's place (the
 * original is kept, see tools/macos/steam_play.command), this starter replaces itself with
 * <game>/AMFP Enhanced.app (execv: the same process, so Steam sees the game running and counts
 * the play time). Steam's arguments are passed on; the game ignores everything but "-map <file>"
 * and "-options". In place of the settings launcher (AmnesiaAMFPLauncher.app) it adds "-options":
 * the game opens at its title menu with the Options window showing, as the launcher used to.
 *
 * Build: clang -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 -O2 -o AmnesiaAMFPSteam steam_starter.c
 */
#include <libgen.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void alert(const char *msg)
{
	char cmd[PATH_MAX * 2];
	snprintf(cmd, sizeof cmd,
			 "osascript -e 'display alert \"AMFP Enhanced\" message \"%s\" as critical' >/dev/null 2>&1", msg);
	system(cmd);
}

int main(int argc, char **argv)
{
	char self[PATH_MAX], real[PATH_MAX], target[PATH_MAX * 2];
	uint32_t size = sizeof self;
	if(_NSGetExecutablePath(self, &size) != 0 || realpath(self, real) == NULL)
	{
		alert("Could not find the game folder.");
		return 1;
	}
	/* real = <game>/AmnesiaAMFP.app/Contents/MacOS/AmnesiaAMFPSteam: four levels up is <game> */
	char *dir = real;
	for(int i = 0; i < 4; ++i) dir = dirname(dir);
	snprintf(target, sizeof target, "%s/AMFP Enhanced.app/Contents/MacOS/AmnesiaAMFP", dir);
	if(access(target, X_OK) != 0)
	{
		alert("AMFP Enhanced.app is not in the game folder. Unzip AMFP Enhanced into the game folder, "
			  "or use Steam > Properties > Installed Files > Verify integrity to restore the original game.");
		return 1;
	}
	/* Started as the settings launcher (Steam's "Run Settings Launcher"): open at Options */
	const char *name = strrchr(self, '/');
	int bLauncher = strstr(name ? name + 1 : self, "Launcher") != NULL;  /* AmnesiaAMFPLauncher */
	char **args = calloc((size_t)argc + 2, sizeof(char *));
	if(args == NULL) { alert("Out of memory."); return 1; }
	int n = 0;
	args[n++] = target;
	if(bLauncher) args[n++] = "-options";
	for(int i = 1; i < argc; ++i) args[n++] = argv[i];
	args[n] = NULL;
	execv(target, args);
	alert("Could not start AMFP Enhanced.");
	return 1;
}
