"""AMFP-2026 dev cycle driver: stage the build into _stage, launch straight into a map
(no logos, profile screen or main menu), and drive the game through the dev bridge
(Game/src/game/LuxDevBridge.cpp) instead of mouse clicks.

    pixi run dev -- --map 00_rainy_hall.map --wait-active --shot out.png
    pixi run dev -- --tour tools/dev/tours/menus.tour   # scripted run -> _tour/menus/sheet.png
    pixi run dev -- --no-build --script "GiveHint(\\"a\\", \\"Hints\\", \\"x\\", 0);" --shot out.png

Everything runs in the _stage sandbox with its own save folder; the Steam install is never
written to.
"""
from __future__ import annotations

import argparse
import ctypes
import itertools
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
IS_WINDOWS = sys.platform == "win32"
IS_MAC = sys.platform == "darwin"
# The sandbox links to the game's data folders and holds the build under test with its libraries.
# Windows: _stage64 (the game's own 32-bit DLLs stay out); Linux: on the native file system.
STAGE = ROOT / "_stage64" if IS_WINDOWS else Path.home() / "amfp_stage"
EXE_NAME = "AmnesiaAMFP.exe" if IS_WINDOWS else "AmnesiaAMFP"
# macOS: the build is an app bundle; staged as <stage>/AMFP Enhanced.app, which starts in its
# parent folder (Info.plist StartFolder), i.e. the sandbox.
MAC_APP = "AMFP Enhanced.app"
MAC_BUNDLE_ID = "io.github.amfp-enhanced.game"
# Where the game's own files are (read-only use). Linux: a copy on the Linux disk
# (~/amfp_game) when there is one; reading through /mnt/d makes startup take minutes.
def _default_game_dir() -> str:
    if IS_WINDOWS:
        return r"D:\SteamLibrary\steamapps\common\Machine for Pigs"
    if IS_MAC:
        return str(Path.home() / "Library" / "Application Support" / "Steam" / "steamapps" / "common" / "Machine for Pigs")
    local = Path.home() / "amfp_game"
    return str(local) if local.is_dir() else "/mnt/d/SteamLibrary/steamapps/common/Machine for Pigs"


GAME_DIR = Path(os.environ.get("AMFP_GAME_DIR", _default_game_dir()))
X64 = IS_WINDOWS  # Windows builds are 64-bit (the 32-bit build was dropped)


def use_x64() -> None:
    """Kept for older scripts: Windows is always the 64-bit build now."""


# ----------------------------------------------------------------------------- bridge
class Bridge:
    """Writes "<id> <name> <args>" to dev_bridge_in.txt, waits for "<id> <result>"."""

    _ids = itertools.count(int(time.time() * 1000) % 1_000_000_000)

    def __init__(self, folder: Path, timeout: float = 10.0):
        self.folder, self.timeout = Path(folder), timeout
        self.inp = self.folder / "dev_bridge_in.txt"
        self.out = self.folder / "dev_bridge_out.txt"

    def send(self, name: str, args: str = "") -> str:
        cid = next(self._ids)
        line = f"{cid} {name} {args}".rstrip() + "\n"
        deadline = time.monotonic() + self.timeout
        while self.inp.exists():  # previous command not consumed yet
            if time.monotonic() > deadline:
                raise TimeoutError(f"bridge busy: {self.inp} not consumed")
            time.sleep(0.02)
        tmp = self.inp.with_suffix(".tmp")
        tmp.write_text(line, encoding="utf-8")
        os.replace(tmp, self.inp)
        prefix = f"{cid} "
        while time.monotonic() < deadline:
            if self.out.exists():
                for got in self.out.read_text(encoding="utf-8", errors="replace").splitlines():
                    if got.startswith(prefix):
                        return got[len(prefix):]
            time.sleep(0.05)
        raise TimeoutError(f"no answer to {name!r} within {self.timeout}s")

    def wait_ready(self, timeout: float = 90.0) -> None:
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            try:
                if Bridge(self.folder, timeout=2).send("ping") == "pong":
                    return
            except TimeoutError:
                self.inp.unlink(missing_ok=True)
        raise TimeoutError("game did not answer ping")


# --------------------------------------------------------------------------- settings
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


def dev_main_settings(text: str, language: str | None = None, width: int = 1280, height: int = 720,
                      extra: list[str] | None = None) -> str:
    """Sandbox main_settings.cfg: no pre-menu or menu, default profile, windowed, bridge on."""
    for attr, value in [("ShowMenu", "false"), ("ShowPreMenu", "false"), ("DefaultProfileName", "dev")]:
        text = _set_attr(text, "Main", attr, value)
    if language:
        text = _set_attr(text, "Main", "StartLanguage", language)
    for attr, value in [("Width", str(width)), ("Height", str(height)), ("FullScreen", "false")]:
        text = _set_attr(text, "Screen", attr, value)
    # A background test window must not throttle the game: voices stall and subtitles linger.
    text = _set_attr(text, "Engine", "SleepWhenOutOfFocus", "false")
    # The stock Fast*Load options are a developer shortcut that gives every material one placeholder
    # texture (graphics/debug/fastload_material.jpg): flat grey worlds. Our map cache already loads
    # maps in under a second, so they stay off (also in settings written by older runs).
    for attr in ("FastPhysicsLoad", "FastStaticLoad", "FastEntityLoad"):
        text = _set_attr(text, "MapLoad", attr, "false")
    for item in extra or []:
        m = re.fullmatch(r"(\w+)\.(\w+)=(.*)", item)
        if not m:
            raise ValueError(f"expected Section.Key=value, got {item!r}")
        text = _set_attr(text, m.group(1), m.group(2), m.group(3))
    text = _set_attr(text, "Dev", "VirtualGamepad", "true")  # scripted pad; a real one may sleep
    return _set_attr(text, "Dev", "Bridge", "true")


def launch_args(map_file: str | None) -> list[str]:
    # LuxBase::ParseCommandLine takes the command line minus its first 5 characters.
    return ["-map", map_file] if map_file else []


# ------------------------------------------------------------------------------ paths
def documents_dir() -> Path:
    """Parent of the game's Amnesia/<save folder> (Windows: Documents; Linux: ~/.frictionalgames;
    macOS: ~/Library/Application Support/Frictional Games)."""
    if IS_MAC:
        return Path.home() / "Library" / "Application Support" / "Frictional Games"
    if not IS_WINDOWS:
        return Path.home() / ".frictionalgames"
    buf = ctypes.create_unicode_buffer(260)
    ctypes.windll.shell32.SHGetFolderPathW(None, 5, None, 0, buf)  # CSIDL_PERSONAL
    return Path(buf.value)


def save_folder() -> Path:
    init = STAGE / "amfp_enhanced" / "main_init.cfg"
    if not init.exists():
        init = STAGE / "config" / "main_init.cfg"
    m = re.search(r'MainSaveFolder\s*=\s*"([^"]*)"', init.read_text(encoding="utf-8", errors="replace"))
    return documents_dir() / "Amnesia" / (m.group(1) if m else "AMFP2026_test")


# ------------------------------------------------------------------------------ cycle
def build() -> None:
    preset = "windows" if IS_WINDOWS else "macos" if IS_MAC else "linux"
    subprocess.run(["cmake", "--build", "--preset", preset], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)


def built_exe() -> Path:
    if os.environ.get("AMFP_BUILT_EXE"):  # e.g. a baseline exe built in another worktree
        return Path(os.environ["AMFP_BUILT_EXE"])
    if IS_WINDOWS:
        return ROOT / "build" / "windows" / "Game" / "src" / "Release" / EXE_NAME
    if IS_MAC:  # the app bundle (self-contained after pixi run bundle-macos; else uses pixi's libs)
        return ROOT / "build" / "macos" / "Game" / "src" / "AmnesiaAMFP.app"
    return ROOT / "build" / "linux" / "Game" / "src" / EXE_NAME


def _link_dir(link: Path, target: Path) -> None:
    if IS_WINDOWS:  # a directory junction needs no admin rights or developer mode
        subprocess.run(["cmd", "/c", "mklink", "/J", str(link), str(target)], check=True, stdout=subprocess.DEVNULL)
    else:
        link.symlink_to(target)


def stage_links() -> None:
    """A sandbox linked to the game's data (Linux ~/amfp_stage, Windows 64-bit _stage64): links to
    the game folders, copies of its small root files, its own Enhanced config (test profile).
    The game's exes and DLLs stay out, so only the build under test and its libraries run."""
    STAGE.mkdir(parents=True, exist_ok=True)
    skip = {"amfp_enhanced"}
    for entry in GAME_DIR.iterdir():
        if entry.name in skip or entry.suffix.lower() in {".exe", ".dll", ".app"}:
            continue
        link = STAGE / entry.name
        if link.exists() or link.is_symlink():
            continue
        if entry.is_dir():
            _link_dir(link, entry)
        else:
            shutil.copy2(entry, link)
    if not (STAGE / "amfp_enhanced" / "main_init.cfg").exists():
        # the same Enhanced files a player install gets, with the sandbox save folder
        sys.path.insert(0, str(ROOT / "tools"))
        import install_enhanced as inst
        payload = STAGE.parent / f"{STAGE.name}_payload"
        shutil.rmtree(payload, ignore_errors=True)
        (payload / "lang").mkdir(parents=True)
        (payload / "bin").mkdir()
        (payload / "aamfp_enhanced.exe").write_bytes(b"")  # the dev runner starts the game exe itself
        for f in (ROOT / "overlay" / "amfp_enhanced" / "lang").glob("*.lang"):
            shutil.copy2(f, payload / "lang" / f.name)
        inst.install(STAGE, payload, "AMFP2026_test")
        shutil.rmtree(payload, ignore_errors=True)


def stage(language: str | None, extra: list[str] | None = None) -> Path:
    kill()  # a running game locks the exe
    time.sleep(0.5)
    stage_links()
    if IS_MAC:
        shutil.rmtree(STAGE / MAC_APP, ignore_errors=True)
        shutil.copytree(built_exe(), STAGE / MAC_APP, symlinks=True)
    else:
        shutil.copy2(built_exe(), STAGE / EXE_NAME)
    if IS_WINDOWS:  # the runtime DLLs the CMake build copied next to the exe
        for dll in built_exe().parent.glob("*.dll"):
            shutil.copy2(dll, STAGE / dll.name)
    lang_dir = STAGE / "amfp_enhanced" / "lang"
    lang_dir.mkdir(parents=True, exist_ok=True)
    for f in (ROOT / "overlay" / "amfp_enhanced" / "lang").glob("*.lang"):
        shutil.copy2(f, lang_dir / f.name)
    override = ROOT / "overlay" / "amfp_enhanced" / "override"
    if override.is_dir():  # our own textures (comfort vignette), found first via resources.cfg
        shutil.copytree(override, STAGE / "amfp_enhanced" / "override", dirs_exist_ok=True)
    folder = save_folder()
    folder.mkdir(parents=True, exist_ok=True)
    settings = folder / "main_settings.cfg"
    base = settings.read_text(encoding="utf-8") if settings.exists() else \
        (STAGE / "config" / "default_main_settings_sdl2.cfg").read_text(encoding="utf-8")
    settings.write_text(dev_main_settings(base, language, extra=extra), encoding="utf-8")
    for name in ("dev_bridge_in.txt", "dev_bridge_out.txt"):
        (folder / name).unlink(missing_ok=True)
    return folder


def set_user_settings(values: list[str] | tuple[str, ...]) -> Path:
    """Write Section.Key=value items into the dev profile's user_settings.cfg (created from the
    Enhanced defaults when the profile has none yet)."""
    profile = save_folder() / "dev"
    cfg = profile / "user_settings.cfg"
    if cfg.exists():
        text = cfg.read_text(encoding="utf-8")
    else:
        default = STAGE / "amfp_enhanced" / "default_user_settings.cfg"
        text = default.read_text(encoding="utf-8") if default.exists() else "<UserSettings>\n</UserSettings>\n"
    for item in values:
        m = re.fullmatch(r"(\w+)\.(\w+)=(.*)", item)
        if not m:
            raise ValueError(f"expected Section.Key=value, got {item!r}")
        text = _set_attr(text, m.group(1), m.group(2), m.group(3))
    profile.mkdir(parents=True, exist_ok=True)
    cfg.write_text(text, encoding="utf-8")
    return cfg


def kill() -> None:
    """Force-close the game (it ignores a polite stop)."""
    cmd = ["taskkill", "/IM", EXE_NAME, "/F"] if IS_WINDOWS else ["pkill", "-9", "-x", EXE_NAME]
    subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def start_watchdog(seconds: float) -> None:
    """Hard limit for a run: the game is force-closed after this many seconds, whatever it is doing."""
    import threading
    t = threading.Timer(seconds, kill)
    t.daemon = True
    t.start()


def staged_exe() -> Path:
    return STAGE / MAC_APP / "Contents" / "MacOS" / EXE_NAME if IS_MAC else STAGE / EXE_NAME


def bring_to_front(delay: float = 4.0) -> None:
    """macOS: a game started from a script stays behind the terminal; ask it to activate (an Apple
    Event to the running app, so no Accessibility permission is needed) once its window is up."""
    import threading

    def go() -> None:
        time.sleep(delay)
        subprocess.run(["osascript", "-e", f'tell application id "{MAC_BUNDLE_ID}" to activate'],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    threading.Thread(target=go, daemon=True).start()


BRING_TO_FRONT = True  # off for unattended runs ([Dev] IgnoreUserInput): they must not steal focus


def launch(map_file: str | None) -> subprocess.Popen:
    kill()
    # Its own session / process group: with --keep the game must outlive the runner, and the
    # shell or pixi ends the runner's whole group when the runner exits. kill() finds it by name.
    detach = {"creationflags": subprocess.CREATE_NEW_PROCESS_GROUP} if IS_WINDOWS else {"start_new_session": True}
    proc = subprocess.Popen([str(staged_exe()), *launch_args(map_file)], cwd=STAGE,
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, stdin=subprocess.DEVNULL, **detach)
    if IS_MAC and BRING_TO_FRONT:
        bring_to_front()
    return proc


def flatten_screenshot(path: Path) -> None:
    """The framebuffer's alpha is 0 in most of the scene; keep RGB only so viewers show it."""
    from PIL import Image
    with Image.open(path) as im:
        if im.mode == "RGB":
            return
        rgb = im.convert("RGB")
    rgb.save(path)


def player_in_control(state: str) -> bool:
    """Active, allowed to move (scripted standstills set move_mul 0) and not fast-forwarding."""
    kv = dict(x.split("=", 1) for x in state.split() if "=" in x)
    try:
        moving = float(kv.get("move_mul", "1")) > 0.001
    except ValueError:
        moving = False
    return kv.get("active") == "1" and moving and kv.get("skipping", "0") == "0"


def skip_story(bridge: Bridge, timeout: float = 300.0, poll: float = 0.5) -> str:
    """Skip story scenes (the in-game Esc / B skip, pressed twice) until the player has control."""
    end = time.monotonic() + timeout
    state = ""
    while time.monotonic() < end:
        try:
            state = bridge.send("state")
        except TimeoutError:  # loading
            bridge.inp.unlink(missing_ok=True)
            continue
        if player_in_control(state):
            return state
        if " skipping=1" not in state and " map=-" not in (" " + state):
            bridge.send("press", "exit")
            time.sleep(poll)
            bridge.send("press", "exit")
        time.sleep(poll)
    raise TimeoutError(f"player never got control: {state}")


def wait_active(bridge: Bridge, timeout: float) -> str:
    end = time.monotonic() + timeout
    state = ""
    while time.monotonic() < end:
        try:
            state = bridge.send("state")
        except TimeoutError:  # loading a map: the game polls nothing until it is done
            bridge.inp.unlink(missing_ok=True)
            continue
        if " active=1 " in state:
            return state
        time.sleep(0.5)
    raise TimeoutError(f"player never became active: {state}")


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--no-build", action="store_true", help="skip the build step")
    ap.add_argument("--x64", action="store_true", help=argparse.SUPPRESS)  # older scripts; always 64-bit now
    ap.add_argument("--map", help="map file to start in, e.g. 00_rainy_hall.map")
    ap.add_argument("--lang", help="StartLanguage, e.g. tchinese.lang")
    ap.add_argument("--wait-active", type=float, nargs="?", const=180.0, default=None,
                    help="wait until the player can move (seconds, default 180)")
    ap.add_argument("--skip-story", action="store_true",
                    help="skip story scenes (in-game skip) until the player can move")
    ap.add_argument("--script", action="append", default=[], help="AngelScript line to run (repeatable)")
    ap.add_argument("--settle", type=float, default=1.0, help="seconds to wait before the screenshot")
    ap.add_argument("--shot", help="framebuffer screenshot path (.png)")
    ap.add_argument("--keep", action="store_true", help="leave the game running")
    ap.add_argument("--max-seconds", type=float, default=None,
                    help="force-close the game after this long (default: 120, or none with --keep)")
    ap.add_argument("--menu", action="store_true", help="open at the title menu (dev profile already chosen)")
    ap.add_argument("--tour", help="step file to run (tools/dev/tour.py); implies --menu unless --map; "
                                   "shots and sheet.png go to _tour/<name>/")
    ap.add_argument("--set", action="append", default=[], metavar="Section.Key=value",
                    help="main_settings.cfg value for this run (repeatable)")
    ap.add_argument("--quick", action="store_true",
                    help="start where the player can move: the maps' own ScriptDebugOn() intro skip "
                         "(Debug.ScriptDebugOn in the dev profile; off again on runs without --quick)")
    ap.add_argument("--attach", action="store_true",
                    help="drive the game already running (started with --keep): no build, stage or launch")
    ap.add_argument("--user", action="append", default=[], metavar="Section.Key=value",
                    help="dev profile user_settings.cfg value for this run (repeatable)")
    args = ap.parse_args(argv)
    if args.attach:
        args.no_build, args.keep = True, True
    if args.quick and args.wait_active is None:
        args.wait_active = 60.0
    if args.x64:
        use_x64()

    if args.menu or (args.tour and not (args.map or args.skip_story or args.wait_active is not None)):
        args.set = ["Main.ShowMenu=true", *args.set]
    t0 = time.monotonic()
    if not args.no_build:
        build()
    global BRING_TO_FRONT
    BRING_TO_FRONT = not any(s.replace(" ", "") == "Dev.IgnoreUserInput=true" for s in args.set)
    if args.attach:
        folder = save_folder()
    else:
        folder = stage(args.lang, args.set)
        set_user_settings([*args.user, f"Debug.ScriptDebugOn={'true' if args.quick else 'false'}"])
        launch(args.map)
        limit = args.max_seconds if args.max_seconds is not None else (None if args.keep else 120.0)
        if limit:
            start_watchdog(limit)
    bridge = Bridge(folder, timeout=15)
    bridge.wait_ready()
    print(f"[{time.monotonic() - t0:5.1f}s] bridge ready")
    if args.wait_active is not None:
        print(f"[{time.monotonic() - t0:5.1f}s] {wait_active(bridge, args.wait_active)}")
    if args.skip_story:
        print(f"[{time.monotonic() - t0:5.1f}s] {skip_story(bridge)}")
    if args.tour:
        import tour
        steps = tour.parse_tour(Path(args.tour).read_text(encoding="utf-8"))  # fail before playing
        out = ROOT / "_tour" / Path(args.tour).stem
        shutil.rmtree(out, ignore_errors=True)
        try:
            tour.run_tour(bridge, steps, out, flatten=flatten_screenshot)
            ok = True
        except tour.TourError as e:
            print(f"TOUR FAILED: {e}")
            ok = False
        print(f"[{time.monotonic() - t0:5.1f}s] sheet -> {tour.contact_sheet(out)}")
        if not ok and not args.keep:
            bridge.send("quit")
            time.sleep(2)
            kill()
            return 1
    for line in args.script:
        print(f"[{time.monotonic() - t0:5.1f}s] script -> {bridge.send('script', line)}")
    if args.shot:
        time.sleep(args.settle)
        shot = Path(args.shot).resolve()
        print(f"[{time.monotonic() - t0:5.1f}s] screenshot -> {bridge.send('screenshot', str(shot))} {shot}")
        flatten_screenshot(shot)
    print(f"[{time.monotonic() - t0:5.1f}s] {bridge.send('state')}")
    if not args.keep:
        try:
            bridge.send("quit")
        except TimeoutError:
            pass
        time.sleep(2)
        kill()
    return 0


def _main_closing_on_error() -> int:
    """Without --keep the game never outlives a run, also when it ends in an error (e.g. the
    bridge timed out): the test window closes either way."""
    try:
        return main()
    except BaseException:
        if "--keep" not in sys.argv:
            kill()
        raise


if __name__ == "__main__":
    sys.exit(_main_closing_on_error())
