#!/bin/bash
# AMFP Enhanced - Steam Play (macOS). Double-click it in the game folder.
#
# Steam starts the Mac game as AmnesiaAMFP.app, whose program is a 32-bit file that no macOS since
# 10.15 can run, so Steam's Play button only says "32-bit applications are no longer supported".
# This puts a small 64-bit starter in that program's place, which opens AMFP Enhanced instead; the
# original file is kept in amfp_enhanced/steam_play/ and put back by running this again (Undo).
# Steam's "Verify integrity of game files" or a game update also puts it back: run this again then.
#
#   "AMFP Enhanced - Steam Play.command"            ask (a dialog)
#   "AMFP Enhanced - Steam Play.command" install    set up without asking
#   "AMFP Enhanced - Steam Play.command" undo       put the original back without asking
set -u
GAME="$(cd "$(dirname "$0")" && pwd)"
EXE="$GAME/AmnesiaAMFP.app/Contents/MacOS/AmnesiaAMFPSteam"
DIR="$GAME/amfp_enhanced/steam_play"
STARTER="$DIR/AmnesiaAMFPSteam"
BACKUP="$DIR/AmnesiaAMFPSteam.original"
MODE="${1:-ask}"

say() {  # a message: a dialog when asking, the terminal otherwise
    if [ "$MODE" = "ask" ]; then
        osascript -e "display dialog \"$1\" with title \"AMFP Enhanced\" buttons {\"OK\"} default button 1" >/dev/null 2>&1
    fi
    echo "$1"
}
ask() {  # ask "<question>" "<yes button>": 0 when the yes button was pressed
    [ "$MODE" != "ask" ] && return 0
    osascript -e "display dialog \"$1\" with title \"AMFP Enhanced\" buttons {\"Cancel\", \"$2\"} default button 2" >/dev/null 2>&1
}

if [ ! -f "$EXE" ] || [ ! -d "$GAME/AMFP Enhanced.app" ] || [ ! -f "$STARTER" ]; then
    say "Put this file in the game folder, next to AmnesiaAMFP.app and AMFP Enhanced.app (unzip all of AMFP Enhanced there)."
    exit 1
fi

# Set up = the game's program is a 64-bit starter (not the original 32-bit file). A newer AMFP
# Enhanced unzipped over a set-up install brings a newer starter, so compare the kind, not the bytes.
installed=0
case "$(lipo -archs "$EXE" 2>/dev/null)" in *i386*) ;; *arm64*|*x86_64*) installed=1 ;; esac

if [ "$MODE" = "undo" ] || { [ "$MODE" = "ask" ] && [ $installed = 1 ]; }; then
    if [ $installed = 0 ]; then say "Steam Play is not set up; nothing to undo."; exit 0; fi
    ask "Steam's Play button starts AMFP Enhanced. Put the original game program back?" "Undo" || exit 0
    if [ ! -f "$BACKUP" ]; then
        say "The original program is missing; use Steam > Properties > Installed Files > Verify integrity of game files to restore it."
        exit 1
    fi
    mv -f "$BACKUP" "$EXE"
    say "Done: Steam's Play button starts the original game again (which current macOS cannot run)."
    exit 0
fi

if [ $installed = 1 ]; then
    cmp -s "$EXE" "$STARTER" || { cp "$STARTER" "$EXE"; chmod 755 "$EXE"; }  # the newest starter
    say "Steam Play is already set up: Steam's Play button starts AMFP Enhanced."; exit 0
fi
ask "Make Steam's Play button start AMFP Enhanced?\n\nThe game's 32-bit program, which current macOS cannot run, is kept in amfp_enhanced/steam_play and can be put back by opening this again." "Set up" || exit 0
mv -f "$EXE" "$BACKUP"          # the original 32-bit file (after a game update or Verify: the new one)
cp "$STARTER" "$EXE"
chmod 755 "$EXE"
xattr -d com.apple.quarantine "$EXE" 2>/dev/null  # our starter, approved by opening this file
say "Done: press Play in Steam to start AMFP Enhanced. Open this file again to undo."
