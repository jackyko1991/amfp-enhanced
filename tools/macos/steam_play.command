#!/bin/bash
# AMFP Enhanced - Steam Play (macOS). Double-click it in the game folder.
#
# Steam starts the Mac game as AmnesiaAMFP.app (Play) or AmnesiaAMFPLauncher.app (Run Settings
# Launcher). Both programs are 32-bit files that no macOS since 10.15 can run, so Steam only says
# "32-bit applications are no longer supported". This puts a small 64-bit starter in their place,
# which opens AMFP Enhanced instead (its own Options hold every setting the launcher had). The
# originals are kept in amfp_enhanced/steam_play/ and put back by running this again (Undo).
# Steam's "Verify integrity of game files" or a game update also puts them back: run this again then.
#
#   "AMFP Enhanced - Steam Play.command"            ask (a dialog)
#   "AMFP Enhanced - Steam Play.command" install    set up without asking
#   "AMFP Enhanced - Steam Play.command" undo       put the originals back without asking
set -u
GAME="$(cd "$(dirname "$0")" && pwd)"
DIR="$GAME/amfp_enhanced/steam_play"
STARTER="$DIR/AmnesiaAMFPSteam"
# Steam's programs (game first: it decides whether Steam Play is set up); the launcher may be absent
PROGRAMS=("$GAME/AmnesiaAMFP.app/Contents/MacOS/AmnesiaAMFPSteam"
          "$GAME/AmnesiaAMFPLauncher.app/Contents/MacOS/AmnesiaAMFPLauncher")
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
backup_of() { echo "$DIR/$(basename "$1").original"; }
# A starter = a 64-bit program (the originals are 32-bit). A newer AMFP Enhanced unzipped over a
# set-up install brings a newer starter, so look at the kind of file, not its bytes.
is_starter() { case "$(lipo -archs "$1" 2>/dev/null)" in *i386*) return 1 ;; *arm64*|*x86_64*) return 0 ;; esac; return 1; }

if [ ! -f "${PROGRAMS[0]}" ] || [ ! -d "$GAME/AMFP Enhanced.app" ] || [ ! -f "$STARTER" ]; then
    say "Put this file in the game folder, next to AmnesiaAMFP.app and AMFP Enhanced.app (unzip all of AMFP Enhanced there)."
    exit 1
fi

installed=0
is_starter "${PROGRAMS[0]}" && installed=1

if [ "$MODE" = "undo" ] || { [ "$MODE" = "ask" ] && [ $installed = 1 ]; }; then
    if [ $installed = 0 ]; then say "Steam Play is not set up; nothing to undo."; exit 0; fi
    ask "Steam's Play button starts AMFP Enhanced. Put the original game programs back?" "Undo" || exit 0
    missing=0
    for p in "${PROGRAMS[@]}"; do
        [ -f "$p" ] && is_starter "$p" || continue
        if [ -f "$(backup_of "$p")" ]; then mv -f "$(backup_of "$p")" "$p"; else missing=1; fi
    done
    if [ $missing = 1 ]; then
        say "An original program is missing; use Steam > Properties > Installed Files > Verify integrity of game files to restore it."
        exit 1
    fi
    say "Done: Steam starts the original game again (which current macOS cannot run)."
    exit 0
fi

if [ $installed = 0 ]; then
    ask "Make Steam's Play button (and Run Settings Launcher) start AMFP Enhanced?\n\nThe game's 32-bit programs, which current macOS cannot run, are kept in amfp_enhanced/steam_play and can be put back by opening this again." "Set up" || exit 0
fi
for p in "${PROGRAMS[@]}"; do
    [ -f "$p" ] || continue
    if is_starter "$p"; then
        cmp -s "$p" "$STARTER" && continue      # already the newest starter
    else
        mv -f "$p" "$(backup_of "$p")"          # the original 32-bit file (after an update or Verify: the new one)
    fi
    cp "$STARTER" "$p"
    chmod 755 "$p"
    xattr -d com.apple.quarantine "$p" 2>/dev/null  # our starter, approved by opening this file
done
if [ $installed = 1 ]; then say "Steam Play is already set up: Steam's Play button starts AMFP Enhanced."; exit 0; fi
say "Done: press Play in Steam to start AMFP Enhanced. Open this file again to undo."
