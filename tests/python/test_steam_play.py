"""The macOS Steam Play starter and its setup script (tools/macos), in a fake game folder."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
pytestmark = pytest.mark.skipif(sys.platform != "darwin" or shutil.which("clang") is None,
                                reason="macOS with clang only")


@pytest.fixture
def game(tmp_path):
    g = tmp_path / "Machine for Pigs"
    (g / "AmnesiaAMFP.app" / "Contents" / "MacOS").mkdir(parents=True)
    # the "original": a real 32-bit file is not needed, only one that lipo does not call 64-bit
    (g / "AmnesiaAMFP.app" / "Contents" / "MacOS" / "AmnesiaAMFPSteam").write_text("i386 original")
    app = g / "AMFP Enhanced.app" / "Contents" / "MacOS"
    app.mkdir(parents=True)
    # the "game": prints its arguments, so the starter's execv can be seen
    (app / "AmnesiaAMFP").write_text('#!/bin/sh\necho "enhanced $*"\n')
    (app / "AmnesiaAMFP").chmod(0o755)
    (g / "amfp_enhanced" / "steam_play").mkdir(parents=True)
    subprocess.run(["clang", "-O2", "-o", str(g / "amfp_enhanced" / "steam_play" / "AmnesiaAMFPSteam"),
                    str(ROOT / "tools" / "macos" / "steam_starter.c")], check=True)
    shutil.copy2(ROOT / "tools" / "macos" / "steam_play.command", g / "steam_play.command")
    return g


def run(game, *args):
    return subprocess.run([str(game / "steam_play.command"), *args], capture_output=True, text=True)


def test_install_runs_enhanced_and_undo_restores(game):
    exe = game / "AmnesiaAMFP.app" / "Contents" / "MacOS" / "AmnesiaAMFPSteam"
    assert run(game, "install").returncode == 0
    assert (game / "amfp_enhanced" / "steam_play" / "AmnesiaAMFPSteam.original").read_text() == "i386 original"
    out = subprocess.run([str(exe), "/path/from/steam"], capture_output=True, text=True)
    assert out.stdout.strip() == "enhanced /path/from/steam"      # Steam's arguments are passed on
    assert "already" in run(game, "install").stdout              # a second install changes nothing
    assert run(game, "undo").returncode == 0
    assert exe.read_text() == "i386 original"
    assert "nothing to undo" in run(game, "undo").stdout


def test_outside_the_game_folder_does_nothing(tmp_path):
    shutil.copy2(ROOT / "tools" / "macos" / "steam_play.command", tmp_path / "x.command")
    r = subprocess.run([str(tmp_path / "x.command"), "install"], capture_output=True, text=True)
    assert r.returncode == 1 and "game folder" in r.stdout


def test_a_newer_release_over_a_set_up_install_keeps_the_original(game):
    exe = game / "AmnesiaAMFP.app" / "Contents" / "MacOS" / "AmnesiaAMFPSteam"
    starter = game / "amfp_enhanced" / "steam_play" / "AmnesiaAMFPSteam"
    assert run(game, "install").returncode == 0
    # a newer zip unzipped over it: a rebuilt starter (different bytes) next to the installed one
    subprocess.run(["clang", "-O0", "-o", str(starter), str(ROOT / "tools" / "macos" / "steam_starter.c")], check=True)
    assert exe.read_bytes() != starter.read_bytes()
    assert "already" in run(game, "install").stdout
    assert exe.read_bytes() == starter.read_bytes()                       # updated to the newest starter
    backup = game / "amfp_enhanced" / "steam_play" / "AmnesiaAMFPSteam.original"
    assert backup.read_text() == "i386 original"                          # the original is untouched
    assert run(game, "undo").returncode == 0 and exe.read_text() == "i386 original"
