"""AMFP-2026 side-by-side installer.

Installs the 2026 exe next to the stock game without changing any stock file:

    <game>/aamfp_2026.exe
    <game>/amfp2026/main_init.cfg       paths below, own save folder (Pig2026)
    <game>/amfp2026/game.cfg            copy of config/game.cfg
    <game>/amfp2026/resources.cfg       /amfp2026/override first, then the stock list
    <game>/amfp2026/default_user_keys_sdl2.cfg     Xbox 360 layout for hint / note / inventory
    <game>/amfp2026/default_main_settings_sdl2.cfg graphics defaults for new players
    <game>/amfp2026/lang/               copies of config/base_*.lang + our amfp2026_*.lang
    <game>/amfp2026/lang_main/          copies of config/lang_main/*.lang
    <game>/amfp2026/install_manifest.json

Everything is generated from the player's own install (nothing from the game is shipped).
Uninstall removes only files whose hash still matches what was installed.

    pixi run install-2026 -- --game "D:/SteamLibrary/steamapps/common/Machine for Pigs"
    pixi run install-2026 -- --game ... --uninstall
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
DIR = "amfp2026"
EXE = "aamfp_2026.exe"
SAVE_FOLDER = "Pig2026"


def _set_cfg_value(text: str, key: str, value: str) -> str:
    """Replaces the value of `Key = "..."` (any spacing) in a main_init.cfg."""
    pat = re.compile(rf'(\b{key}\s*=\s*)"[^"]*"')
    if not pat.search(text):
        raise ValueError(f"main_init.cfg has no {key}")
    return pat.sub(lambda m: f'{m.group(1)}"{value}"', text, count=1)


def make_main_init(text: str, save_folder: str = SAVE_FOLDER) -> str:
    for key, value in [
        ("Resources", f"{DIR}/resources.cfg"),
        ("Game", f"{DIR}/game.cfg"),
        ("DefaultMainSettingsSDL2", f"{DIR}/default_main_settings_sdl2.cfg"),
        ("DefaultUserKeysSDL2", f"{DIR}/default_user_keys_sdl2.cfg"),
        ("BaseLanguageFolder", f"{DIR}/lang/"),
        ("GameLanguageFolder", f"{DIR}/lang_main/"),
        ("MainSaveFolder", save_folder),
    ]:
        text = _set_cfg_value(text, key, value)
    if re.search(r"DefaultUserSettings\s*=", text):
        text = _set_cfg_value(text, "DefaultUserSettings", f"{DIR}/default_user_settings.cfg")
    return text


def _set_binding(text: str, action: str, secondary: str) -> str:
    pat = re.compile(rf'(<{action}\s+Primary="[^"]*"\s+Secondary=")[^"]*(")')
    if not pat.search(text):
        raise ValueError(f"user keys have no {action}")
    return pat.sub(lambda m: m.group(1) + secondary + m.group(2), text, count=1)


def patch_user_keys(text: str) -> str:
    """Xbox 360: latest hint on D-pad right, last note on D-pad left, inventory on Back
    (stock: hint on L3, note unbound, inventory sharing B with crouch)."""
    text = _set_binding(text, "QuestLog", "GamepadButton.Button DpadRight")
    text = _set_binding(text, "RecentText", "GamepadButton.Button DpadLeft")
    return _set_binding(text, "Inventory", "GamepadButton.Button Back")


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
    line = '  <Directory Path="/amfp2026/override" AddSubDirs="true" />\n'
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
        EXE: (payload / "aamfp.exe").read_bytes(),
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
    return files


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
    manifest = {"files": {rel: hashlib.sha256(data).hexdigest() for rel, data in files.items()}}
    manifest_path.write_text(json.dumps(manifest, indent=1, sort_keys=True), encoding="utf-8")
    return sorted(files)


def uninstall(game_dir) -> list[str]:
    game = Path(game_dir)
    manifest_path = game / DIR / "install_manifest.json"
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
    for d in sorted((p for p in (game / DIR).rglob("*") if p.is_dir()), key=lambda p: -len(p.parts)):
        if not any(d.iterdir()):
            d.rmdir()
    if (game / DIR).is_dir() and not any((game / DIR).iterdir()):
        (game / DIR).rmdir()
    return kept


def default_payload() -> Path:
    """Build output + overlay, assembled into a temp payload folder."""
    payload = ROOT / "_buildlogs" / "payload"
    if payload.exists():
        shutil.rmtree(payload)
    (payload / "lang").mkdir(parents=True)
    shutil.copy2(ROOT / "Game" / "redist" / "aamfp.exe", payload / "aamfp.exe")
    for f in (ROOT / "overlay" / "amfp2026" / "lang").glob("*.lang"):
        shutil.copy2(f, payload / "lang" / f.name)
    return payload


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", required=True, help="the Machine for Pigs install folder")
    ap.add_argument("--uninstall", action="store_true")
    ap.add_argument("--save-folder", default=SAVE_FOLDER, help="Documents/Amnesia/<folder> for saves")
    args = ap.parse_args(argv)
    if args.uninstall:
        kept = uninstall(args.game)
        print("uninstalled" + (f"; kept files you changed: {kept}" if kept else ""))
    else:
        for rel in install(args.game, default_payload(), args.save_folder):
            print("  " + rel)
        print(f"installed; start {EXE} (saves go to Documents/Amnesia/{args.save_folder})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
