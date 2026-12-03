"""Build the release zip for this platform (Nexus Mods / GitHub releases).

The zip mirrors the game folder: players unzip it into the folder that holds the game and start
AMFP Enhanced; on the first start the game writes its own config from the install's stock files
(Game/src/game/LuxSelfSetup.h). No installer, no game files inside.

    pixi run package-release                 # after pixi run build (Windows) / bundle-macos (macOS)
    pixi run package-release -- --out dist   # where the zip goes (default: dist/)

Windows: aamfp_enhanced.exe (launcher, game root) + amfp_enhanced/bin/ (the 64-bit game and its DLLs).
macOS:   AMFP Enhanced.app (self-contained, ad hoc signed).
Both:    amfp_enhanced/lang/ (our UI text), amfp_enhanced/override/ (our textures), LICENSE,
         SOURCE.txt (repository and commit: GPL-3.0), README.txt.
"""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO_URL = "https://github.com/jackyko1991/amfp-enhanced"
DIR = "amfp_enhanced"


def version() -> str:
    m = re.search(r"project\(AMFPEnhanced VERSION ([0-9.]+)", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"))
    if not m:
        raise SystemExit("no project VERSION in CMakeLists.txt")
    return m.group(1)


def commit() -> str:
    try:
        return subprocess.run(["git", "describe", "--always", "--dirty", "--abbrev=12", "--exclude", "*"],
                              cwd=ROOT, check=True, capture_output=True, text=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return "unknown"


README = """AMFP Enhanced {version} ({platform})
=================================

An unofficial, modernised build of Amnesia: A Machine for Pigs: comfort settings against motion
sickness, gamepad prompts, modern displays, a story skip you have to ask for twice, quick access
to hints and notes. It needs your own copy of the game (Steam or GOG) and contains no game files.

Install
-------
{install}

Saves and settings are shared with the original game. Everything new can be switched off: in
Options > Enhanced, the Original preset gives you the game as it shipped.

Remove
------
{remove}

More: {repo}  (guide: https://jackyko1991.github.io/amfp-enhanced/)
"""

INSTALL = {
    "Windows x64": """1. Unzip everything into the game folder (the one with aamfp.exe, e.g.
   C:\\Program Files (x86)\\Steam\\steamapps\\common\\Machine for Pigs). It only adds files.
2. Start aamfp_enhanced.exe. On the first start it sets itself up from your game files.
3. To start it from Steam: right-click the game > Properties > Launch Options, and paste
   "<the game folder>\\aamfp_enhanced.exe" %command%""",
    "macOS (Apple Silicon)": """The Mac version on Steam is a 32-bit app that current macOS cannot start; Steam still
downloads its game files, and those are all AMFP Enhanced needs.
1. Unzip everything into the game folder:
   ~/Library/Application Support/Steam/steamapps/common/Machine for Pigs
   (in Finder: Go > Go to Folder...). It only adds files.
2. Open AMFP Enhanced.app there. The first time, macOS may say it cannot check the app: right-click
   (two-finger click) the app > Open > Open. On the first start it sets itself up from your game files.
3. To start it with Steam's Play button: open "AMFP Enhanced - Steam Play.command" in the game folder
   (two-finger click > Open the first time) and choose Set up. Open it again to undo. After Steam's
   "Verify integrity of game files" or a game update, run it again.
On a Mac, Alt is the Option key and the right mouse button is a two-finger click.""",
}

REMOVE = {
    "Windows x64": "Delete aamfp_enhanced.exe and the amfp_enhanced folder from the game folder.",
    "macOS (Apple Silicon)": "If you set up Steam Play, open the Steam Play file again and choose Undo first. Then delete\n"
                             "AMFP Enhanced.app, the Steam Play file and the amfp_enhanced folder from the game folder.",
}


def stage_common(stage: Path, mac: bool) -> None:
    lang = stage / DIR / "lang"
    lang.mkdir(parents=True)
    for f in sorted((ROOT / "overlay" / DIR / "lang").glob("*.lang")):
        if f.name.startswith("mac_") and not mac:
            continue  # Mac key names: macOS only
        shutil.copy2(f, lang / f.name)
    override = ROOT / "overlay" / DIR / "override"
    if override.is_dir():
        shutil.copytree(override, stage / DIR / "override")
    shutil.copy2(ROOT / "LICENSE", stage / "LICENSE.txt")
    (stage / "SOURCE.txt").write_text(
        f"AMFP Enhanced {version()} is free software under the GNU General Public License v3.\n"
        f"Source code: {REPO_URL}\nThis build: commit {commit()}\n", encoding="utf-8")


STEAM_PLAY = "AMFP Enhanced - Steam Play.command"


def add_steam_play(stage: Path) -> None:
    """macOS: the 64-bit starter for Steam's Play button and the script that puts it in place
    (tools/macos/steam_starter.c, tools/macos/steam_play.command)."""
    out = stage / DIR / "steam_play"
    out.mkdir(parents=True, exist_ok=True)
    subprocess.run(["clang", "-arch", "arm64", "-arch", "x86_64", "-mmacosx-version-min=11.0", "-O2",
                    "-o", str(out / "AmnesiaAMFPSteam"), str(ROOT / "tools" / "macos" / "steam_starter.c")],
                   check=True)
    shutil.copy2(ROOT / "tools" / "macos" / "steam_play.command", stage / STEAM_PLAY)
    (stage / STEAM_PLAY).chmod(0o755)


def package(out_dir: Path) -> Path:
    mac = sys.platform == "darwin"
    platform = "macOS (Apple Silicon)" if mac else "Windows x64"
    tag = "macOS-arm64" if mac else "Windows-x64"
    out_dir.mkdir(parents=True, exist_ok=True)
    zip_path = out_dir / f"AMFP-Enhanced-{version()}-{tag}.zip"
    with tempfile.TemporaryDirectory() as tmp:
        stage = Path(tmp) / "AMFP Enhanced"
        stage.mkdir()
        if mac:
            app = ROOT / "build" / "macos" / "Game" / "src" / "AmnesiaAMFP.app"
            if not (app / "Contents" / "Frameworks").is_dir():
                raise SystemExit(f"no self-contained app in {app}: run pixi run bundle-macos first")
            shutil.copytree(app, stage / "AMFP Enhanced.app", symlinks=True)
            add_steam_play(stage)
        else:
            out = next((p for p in [ROOT / "build" / "windows" / "Game" / "src" / "Release",
                                    ROOT / "build" / "windows-ci" / "Game" / "src"]
                        if (p / "AmnesiaAMFP.exe").is_file()), None)
            if out is None:
                raise SystemExit("no Windows build: run pixi run build (or the windows-ci preset) first")
            shutil.copy2(out / "aamfp_enhanced.exe", stage / "aamfp_enhanced.exe")
            (stage / DIR / "bin").mkdir(parents=True)
            shutil.copy2(out / "AmnesiaAMFP.exe", stage / DIR / "bin" / "AmnesiaAMFP.exe")
            for dll in out.glob("*.dll"):
                shutil.copy2(dll, stage / DIR / "bin" / dll.name)
        stage_common(stage, mac)
        (stage / "README.txt").write_text(README.format(version=version(), platform=platform,
                                          install=INSTALL[platform], remove=REMOVE[platform], repo=REPO_URL),
                                          encoding="utf-8")
        zip_path.unlink(missing_ok=True)
        if mac:  # ditto keeps the executable bits and the app's signature
            subprocess.run(["ditto", "-c", "-k", "--norsrc", ".", str(zip_path.resolve())], cwd=stage, check=True)
        else:
            shutil.make_archive(str(zip_path.with_suffix("")), "zip", root_dir=stage)
    return zip_path


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, default=ROOT / "dist")
    args = ap.parse_args(argv)
    z = package(args.out)
    print(f"package-release: {z} ({z.stat().st_size / 1e6:.1f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
