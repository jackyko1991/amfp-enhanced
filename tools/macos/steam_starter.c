/*
 * AMFP Enhanced: a 64-bit starter for Steam's Play button on macOS.
 *
 * Steam starts the Mac game as <game>/AmnesiaAMFP.app, whose program (AmnesiaAMFPSteam) is a
 * 32-bit i386 file that no macOS since 10.15 can run, so Steam refuses with "32-bit applications
 * are no longer supported" before it reads any launch options. Put in that file's place (the
 * original is kept, see tools/macos/steam_play.py), this starter replaces itself with
 * <game>/AMFP Enhanced.app (execv: the same process, so Steam sees the game running and counts
 * the play time). Steam's arguments are passed on; the game ignores everything but "-map <file>".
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
	argv[0] = target;
	execv(target, argv);
	alert("Could not start AMFP Enhanced.");
	return 1;
}
