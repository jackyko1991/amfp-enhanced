"""AMFP Enhanced side-by-side installer.

Installs the Enhanced exe next to the stock game without changing any stock file:

    <game>/aamfp_enhanced.exe               launcher: starts bin/AmnesiaAMFP.exe from the game folder
    <game>/amfp_enhanced/bin/                the 64-bit game and its DLLs (the root keeps the original
                                             game's 32-bit DLLs of the same names untouched)
    <game>/amfp_enhanced/main_init.cfg       paths below; saves and settings shared with the stock game
    <game>/amfp_enhanced/game.cfg            copy of config/game.cfg
    <game>/amfp_enhanced/resources.cfg       /amfp_enhanced/override first, then the stock list
    <game>/amfp_enhanced/default_user_keys_sdl2.cfg     Xbox 360 layout for hint / note / inventory
    <game>/amfp_enhanced/default_main_settings_sdl2.cfg graphics defaults for new players
    <game>/amfp_enhanced/default_user_settings.cfg      Modern preset for new profiles
    <game>/amfp_enhanced/lang/               copies of config/base_*.lang + our enhanced_*.lang
    <game>/amfp_enhanced/lang_main/          copies of config/lang_main/*.lang
    <game>/amfp_enhanced/install_manifest.json

On macOS the game, with its libraries inside, is one self-contained app (pixi run bundle-macos)
next to Frictional's own apps; it starts in the game folder by itself (Info.plist StartFolder):

    <game>/AMFP Enhanced.app                 instead of the launcher exe and amfp_enhanced/bin/

Everything is generated from the player's own install (nothing from the game is shipped).
Uninstall removes only files whose hash still matches what was installed, including an
install made under the earlier 2026 names.

    pixi run install-enhanced -- --game "D:/SteamLibrary/steamapps/common/Machine for Pigs"
    pixi run install-enhanced -- --game ... --uninstall
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DIR = "amfp_enhanced"
LEGACY = [("amfp2026", "aamfp_2026.exe")]  # earlier names, still uninstalled
EXE = "aamfp_enhanced.exe"
APP = "AMFP Enhanced.app"  # macOS
SAVE_FOLDER = None  # None = keep the stock folder (saves and settings shared)


def _set_cfg_value(text: str, key: str, value: str) -> str:
    """Replaces the value of `Key = "..."` (any spacing) in a main_init.cfg."""
    pat = re.compile(rf'(\b{key}\s*=\s*)"[^"]*"')
    if not pat.search(text):
        raise ValueError(f"main_init.cfg has no {key}")
    return pat.sub(lambda m: f'{m.group(1)}"{value}"', text, count=1)


def make_main_init(text: str, save_folder: str | None = SAVE_FOLDER) -> str:
    for key, value in [
        ("Resources", f"{DIR}/resources.cfg"),
        ("Game", f"{DIR}/game.cfg"),
        ("DefaultMainSettingsSDL2", f"{DIR}/default_main_settings_sdl2.cfg"),
        ("DefaultUserKeysSDL2", f"{DIR}/default_user_keys_sdl2.cfg"),
        ("BaseLanguageFolder", f"{DIR}/lang/"),
        ("GameLanguageFolder", f"{DIR}/lang_main/"),
    ]:
        text = _set_cfg_value(text, key, value)
    if save_folder:
        text = _set_cfg_value(text, "MainSaveFolder", save_folder)
    if re.search(r"DefaultUserSettings\s*=", text):
        text = _set_cfg_value(text, "DefaultUserSettings", f"{DIR}/default_user_settings.cfg")
    return text


def _set_binding(text: str, action: str, secondary: str) -> str:
    pat = re.compile(rf'(<{action}\s+Primary="[^"]*"\s+Secondary=")[^"]*(")')
    if not pat.search(text):
        raise ValueError(f"user keys have no {action}")
    return pat.sub(lambda m: m.group(1) + secondary + m.group(2), text, count=1)


def patch_user_keys(text: str) -> str:
    """Latest hint on D-pad right, last note on D-pad left (stock: hint on L3, note unbound),
    written the way the Windows build reads the D-pad (hat 0). The game itself gives every
    profile its gamepad layout on first start (LuxPadLayout.h); this keeps the defaults in step."""
    text = _set_binding(text, "QuestLog", "GamepadHat.Hat 0.Right")
    return _set_binding(text, "RecentText", "GamepadHat.Hat 0.Left")


def _set_attr(text: str, element: str, attr: str, value: str) -> str:
    m = re.search(rf"<{element}\b[^>]*?/?>", text)
    if not m:
        return text.rstrip("\n") + f'\n<{element} {attr}="{value}" />\n'
    tag = m.group(0)
    if re.search(rf'\b{attr}="[^"]*"', tag):
        new = re.sub(rf'\b{attr}="[^"]*"', f'{attr}="{value}"', tag)
    else:
        new = tag.replace(f"<{element}", f'<{element} {attr}="{value}"', 1)
    return text[:m.start()] + new + text[m.end():]


GRAPHICS_DEFAULTS = [
    ("TextureFilter", "2"), ("TextureAnisotropy", "16.000000"), ("ShadowQuality", "2"),
    ("ParallaxQuality", "1"), ("SSAOSamples", "16"), ("SmoothShadows", "true"), ("HDShadows", "true"),
    ("FogAmount", "0.350000"), ("FogColor", "0.000000"),
]


def patch_default_main_settings(text: str) -> str:
    for attr, value in GRAPHICS_DEFAULTS:
        text = _set_attr(text, "Graphics", attr, value)
    return text


USER_DEFAULTS = [  # Modern preset for new profiles (LuxPresets.h)
    ("Input", "SmoothMouse", "false"), ("Game", "ScriptedMotion", "Reduced"),
    ("Game", "ShowControlsHud", "true"), ("Game", "ReduceHeadBob", "true"),
]


def patch_default_user_settings(text: str) -> str:
    for element, attr, value in USER_DEFAULTS:
        text = _set_attr(text, element, attr, value)
    return text


def make_resources(text: str) -> str:
    line = '  <Directory Path="/amfp_enhanced/override" AddSubDirs="true" />\n'
    i = text.index("<Resources>") + len("<Resources>")
    nl = "\r\n" if "\r\n" in text else "\n"
    return text[:i] + nl + line.rstrip("\n") + text[i:]


def _sha(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def _planned(game: Path, payload: Path, save_folder: str = SAVE_FOLDER) -> dict[str, bytes]:
    cfg = game / "config"
    read = lambda p: p.read_text(encoding="utf-8", errors="surrogateescape")  # noqa: E731
    enc = lambda s: s.encode("utf-8", errors="surrogateescape")  # noqa: E731
    files: dict[str, bytes] = {
        f"{DIR}/main_init.cfg": enc(make_main_init(read(cfg / "main_init.cfg"), save_folder)),
        f"{DIR}/game.cfg": (cfg / "game.cfg").read_bytes(),
        f"{DIR}/resources.cfg": enc(make_resources(read(game / "resources.cfg"))),
        f"{DIR}/default_user_keys_sdl2.cfg": enc(patch_user_keys(read(cfg / "default_user_keys_sdl2.cfg"))),
        f"{DIR}/default_main_settings_sdl2.cfg": enc(patch_default_main_settings(read(cfg / "default_main_settings_sdl2.cfg"))),
    }
    if (cfg / "default_user_settings.cfg").is_file():
        files[f"{DIR}/default_user_settings.cfg"] = enc(patch_default_user_settings(read(cfg / "default_user_settings.cfg")))
    # Files another mod put into config/ (e.g. the TC mod's stock build) are not stock; that
    # mod's own 2026 build installs its versions into amfp2026/.
    foreign = set()
    tc_manifest = game / "amfp_tc_install.json"
    if tc_manifest.is_file():
        foreign = {e["path"] for e in json.loads(tc_manifest.read_text(encoding="utf-8")).get("files", [])}
    for f in sorted(cfg.glob("base_*.lang")):
        if f"config/{f.name}" not in foreign:
            files[f"{DIR}/lang/{f.name}"] = f.read_bytes()
    for f in sorted((cfg / "lang_main").glob("*.lang")):
        if f"config/lang_main/{f.name}" not in foreign:
            files[f"{DIR}/lang_main/{f.name}"] = f.read_bytes()
    for f in sorted((payload / "lang").glob("*.lang")):
        files[f"{DIR}/lang/{f.name}"] = f.read_bytes()
    # Our own resources (textures such as the comfort edge vignette): found first via resources.cfg.
    for f in sorted((payload / "override").rglob("*")) if (payload / "override").is_dir() else []:
        if f.is_file():
            files[f"{DIR}/override/{f.relative_to(payload / 'override').as_posix()}"] = f.read_bytes()
    # The 64-bit game and its DLLs: in our own folder, because the game root already has the
    # original game's 32-bit DLLs with the same names (SDL2.dll, OpenAL32.dll, glew32.dll ...).
    if (payload / EXE).is_file():  # Windows: the root launcher (imports only Windows)
        files[EXE] = (payload / EXE).read_bytes()
    for f in sorted((payload / "bin").glob("*")):
        if f.is_file():
            files[f"{DIR}/bin/{f.name}"] = f.read_bytes()
    # macOS: the self-contained app, at the game root so it starts there.
    for f in sorted((payload / APP).rglob("*")) if (payload / APP).is_dir() else []:
        if f.is_file():
            files[f"{APP}/{f.relative_to(payload / APP).as_posix()}"] = f.read_bytes()
    return files


def _is_executable(rel: str) -> bool:
    """App files that must keep their executable bit (the game and its libraries)."""
    return rel.startswith(f"{APP}/Contents/MacOS/") or (rel.startswith(f"{APP}/") and rel.endswith(".dylib"))


def check_game_dir(game: Path) -> None:
    if not (game / "config" / "main_init.cfg").is_file() or not (game / "resources.cfg").is_file():
        sys.exit(f"{game} does not look like the Amnesia: A Machine for Pigs folder")


def install(game_dir, payload_dir, save_folder: str = SAVE_FOLDER) -> list[str]:
    game, payload = Path(game_dir), Path(payload_dir)
    check_game_dir(game)
    files = _planned(game, payload, save_folder)
    manifest_path = game / DIR / "install_manifest.json"
    for rel, data in files.items():
        dst = game / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(data)
        if _is_executable(rel):
            dst.chmod(0o755)
    manifest = {"files": {rel: hashlib.sha256(data).hexdigest() for rel, data in files.items()}}
    manifest_path.write_text(json.dumps(manifest, indent=1, sort_keys=True), encoding="utf-8")
    return sorted(files)


def uninstall(game_dir) -> list[str]:
    kept = []
    for d in [DIR] + [old for old, _ in LEGACY]:
        kept += _uninstall_dir(Path(game_dir), d)
    return kept


def _uninstall_dir(game: Path, dir_name: str) -> list[str]:
    manifest_path = game / dir_name / "install_manifest.json"
    if not manifest_path.is_file():
        return []
    kept = []
    for rel, sha in json.loads(manifest_path.read_text(encoding="utf-8"))["files"].items():
        f = game / rel
        if f.is_file():
            if _sha(f) == sha:
                f.unlink()
            else:
                kept.append(rel)
    manifest_path.unlink()
    for top in [dir_name, APP]:
        for d in sorted((p for p in (game / top).rglob("*") if p.is_dir()), key=lambda p: -len(p.parts)):
            if not any(d.iterdir()):
                d.rmdir()
        if (game / top).is_dir() and not any((game / top).iterdir()):
            (game / top).rmdir()
    return kept


# ------------------------------------------------------------------ launching
SHORTCUT_NAME = "AMFP Enhanced.lnk"


def steam_launch_option(game_dir, platform: str = sys.platform) -> str:
    """Steam > Properties > Launch Options. Steam then runs the Enhanced exe and passes the
    launcher's path as an argument, which the exe ignores (only "-map <file>" is read).
    Windows only in practice: on macOS Steam refuses the 32-bit game before it reads launch
    options, so the Mac install adds the app as a non-Steam game instead (guide: Install)."""
    if platform == "darwin":
        return f'"{Path(game_dir) / APP / "Contents" / "MacOS" / "AmnesiaAMFP"}" %command%'
    return f'"{Path(game_dir) / EXE}" %command%'


def _ps_quote(s: str) -> str:
    return "'" + str(s).replace("'", "''") + "'"


def create_shortcuts(game_dir, folders, run=None) -> list:
    """Desktop / Start Menu shortcuts to the Enhanced exe (one PowerShell call)."""
    game = Path(game_dir)
    links = [Path(f) / SHORTCUT_NAME for f in folders]
    lines = ["$s = New-Object -ComObject WScript.Shell"]
    for link in links:
        lines += [f"New-Item -ItemType Directory -Force -Path {_ps_quote(link.parent)} | Out-Null",
                  f"$l = $s.CreateShortcut({_ps_quote(link)})",
                  f"$l.TargetPath = {_ps_quote(game / EXE)}",
                  f"$l.WorkingDirectory = {_ps_quote(game)}",
                  f"$l.IconLocation = {_ps_quote(str(game / EXE) + ',0')}",
                  "$l.Save()"]
    script = "; ".join(lines)
    if run is None:
        import subprocess
        run = lambda sc: subprocess.run(["powershell", "-NoProfile", "-Command", sc], check=True)  # noqa: E731
    run(script)
    return links


def default_shortcut_folders() -> list:
    import os
    home = Path(os.environ.get("USERPROFILE", Path.home()))
    start = Path(os.environ.get("APPDATA", home / "AppData/Roaming")) / "Microsoft/Windows/Start Menu/Programs"
    return [home / "Desktop", start]


def default_payload() -> Path:
    """Build output + overlay, assembled into a temp payload folder."""
    payload = ROOT / "_buildlogs" / "payload"
    if payload.exists():
        shutil.rmtree(payload)
    (payload / "lang").mkdir(parents=True)
    if sys.platform == "darwin":
        app = ROOT / "build" / "macos" / "Game" / "src" / "AmnesiaAMFP.app"  # pixi run bundle-macos
        if not (app / "Contents" / "Frameworks").is_dir():
            sys.exit(f"no self-contained app in {app}: run `pixi run bundle-macos` first")
        shutil.copytree(app, payload / APP, symlinks=True)
    else:
        _windows_binaries(payload)
    for f in (ROOT / "overlay" / "amfp_enhanced" / "lang").glob("*.lang"):
        shutil.copy2(f, payload / "lang" / f.name)
    override = ROOT / "overlay" / "amfp_enhanced" / "override"
    if override.is_dir():
        shutil.copytree(override, payload / "override")
    return payload


def _windows_binaries(payload: Path) -> None:
    (payload / "bin").mkdir()
    out = ROOT / "build" / "windows" / "Game" / "src" / "Release"  # pixi run build (windows preset)
    if not (out / "AmnesiaAMFP.exe").is_file():
        sys.exit(f"no 64-bit build in {out}: run `pixi run build` first")
    shutil.copy2(out / "aamfp_enhanced.exe", payload / "aamfp_enhanced.exe")
    shutil.copy2(out / "AmnesiaAMFP.exe", payload / "bin" / "AmnesiaAMFP.exe")
    for dll in out.glob("*.dll"):
        shutil.copy2(dll, payload / "bin" / dll.name)


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", required=True, help="the Machine for Pigs install folder")
    ap.add_argument("--uninstall", action="store_true")
    ap.add_argument("--no-shortcuts", action="store_true", help="don't create Desktop / Start Menu shortcuts")
    ap.add_argument("--save-folder", default=SAVE_FOLDER, help="Documents/Amnesia/<folder> for saves (default: the stock folder, shared)")
    args = ap.parse_args(argv)
    mac = sys.platform == "darwin"
    if args.uninstall:
        for link in [] if mac else default_shortcut_folders():
            (link / SHORTCUT_NAME).unlink(missing_ok=True)
        kept = uninstall(args.game)
        print("uninstalled" + (f"; kept files you changed: {kept}" if kept else ""))
    else:
        for rel in install(args.game, default_payload(), args.save_folder):
            print("  " + rel)
        if not args.no_shortcuts and not mac:
            for link in create_shortcuts(args.game, default_shortcut_folders()):
                print(f"  shortcut: {link}")
        if mac:  # Steam refuses the 32-bit Mac game before it reads launch options
            print(f"Steam: Games > Add a Non-Steam Game to My Library > Browse > {Path(args.game) / APP}")
        else:
            print("Steam: right-click the game > Properties > Launch Options, paste:")
            print("  " + steam_launch_option(args.game))
        print(f"installed; start {APP if mac else EXE} (saves: " + (f"Documents/Amnesia/{args.save_folder}" if args.save_folder else "shared with the stock game") + ")")
    return 0


if __name__ == "__main__":
    sys.exit(main())
