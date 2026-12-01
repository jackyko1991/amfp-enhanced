"""Make the macOS app self-contained: copy the libraries it loads from the pixi environment
into AmnesiaAMFP.app/Contents/Frameworks, point the binary at them, and ad-hoc sign it.

The build links against $CONDA_PREFIX/lib (pixi), so the bare .app only runs on the machine
that built it. After this it runs anywhere with macOS 11+ on Apple Silicon. System libraries
and frameworks (/usr/lib, /System) stay as they are.

    pixi run bundle-macos            # build/macos/Game/src/AmnesiaAMFP.app
    pixi run bundle-macos -- --app path/to/AmnesiaAMFP.app
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_APP = ROOT / "build" / "macos" / "Game" / "src" / "AmnesiaAMFP.app"
SYSTEM = ("/usr/lib/", "/System/")
# Libraries loaded with dlopen, which otool cannot see: library -> files it loads from its own
# folder. conda-forge's SDL2 is sdl2-compat, the SDL2 API on SDL3 (@loader_path/libSDL3.dylib).
RUNTIME_LOADED = {"libSDL2-2.0.0.dylib": ["libSDL3.dylib"]}


def run(*args: str) -> str:
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def deps(binary: Path) -> list[str]:
    """Install names this binary loads (otool -L), minus its own id."""
    lines = run("otool", "-L", str(binary)).splitlines()[1:]
    names = [ln.strip().split(" (")[0] for ln in lines if ln.strip()]
    own = run("otool", "-D", str(binary)).splitlines()[1:]
    return [n for n in names if n not in own]


def rpaths(binary: Path) -> list[str]:
    out, lines = [], run("otool", "-l", str(binary)).splitlines()
    for i, ln in enumerate(lines):
        if ln.strip() == "cmd LC_RPATH":
            out.append(lines[i + 2].strip().split("path ", 1)[1].rsplit(" (offset", 1)[0])
    return out


def resolve(name: str, libdir: Path, loader: Path) -> Path | None:
    if name.startswith(SYSTEM):
        return None
    if name.startswith("@rpath/"):
        p = libdir / name[len("@rpath/"):]
    elif name.startswith("@loader_path/"):
        p = loader.parent / name[len("@loader_path/"):]
    elif name.startswith("@executable_path/"):
        return None  # already bundled
    else:
        p = Path(name)
    if not p.exists():
        raise SystemExit(f"bundle-macos: cannot find {name} (needed by {loader.name}) in {libdir}")
    return p


def bundle(app: Path, libdir: Path) -> list[str]:
    exe_dir = app / "Contents" / "MacOS"
    exes = [p for p in exe_dir.iterdir() if p.is_file() and os.access(p, os.X_OK)]
    if not exes:
        raise SystemExit(f"bundle-macos: no executable in {exe_dir}")
    fw = app / "Contents" / "Frameworks"
    fw.mkdir(exist_ok=True)

    copied: dict[str, Path] = {}  # file name in Frameworks -> source
    todo = list(exes)
    seen: set[Path] = set()
    while todo:
        binary = todo.pop()
        if binary in seen:
            continue
        seen.add(binary)
        for name in deps(binary):
            src = resolve(name, libdir, binary)
            if src is None:
                continue
            real = src.resolve()
            dest = fw / src.name  # keep the install name's file name (e.g. libSDL2-2.0.0.dylib)
            if src.name not in copied:
                shutil.copy2(real, dest)
                dest.chmod(0o755)
                run("install_name_tool", "-id", f"@rpath/{src.name}", str(dest))
                copied[src.name] = real
                todo.append(dest)
            run("install_name_tool", "-change", name, f"@rpath/{src.name}", str(binary))
        for extra in RUNTIME_LOADED.get(binary.name, []):
            if extra not in copied:
                src = libdir / extra
                if not src.exists():
                    raise SystemExit(f"bundle-macos: {binary.name} loads {extra} at run time; not in {libdir}")
                dest = fw / extra
                shutil.copy2(src.resolve(), dest)
                dest.chmod(0o755)
                run("install_name_tool", "-id", f"@rpath/{extra}", str(dest))
                copied[extra] = src.resolve()
                todo.append(dest)

    # Executables find Frameworks/; the libraries find each other there.
    for exe in exes:
        for rp in rpaths(exe):
            run("install_name_tool", "-delete_rpath", rp, str(exe))
        run("install_name_tool", "-add_rpath", "@executable_path/../Frameworks", str(exe))
    for lib in fw.iterdir():
        for rp in rpaths(lib):
            run("install_name_tool", "-delete_rpath", rp, str(lib))
        run("install_name_tool", "-add_rpath", "@loader_path", str(lib))

    # install_name_tool breaks signatures; Apple Silicon refuses unsigned code.
    for lib in sorted(fw.iterdir()):
        run("codesign", "--force", "--sign", "-", str(lib))
    run("codesign", "--force", "--sign", "-", str(app))
    return sorted(copied)


def check(app: Path) -> None:
    """Nothing may still point outside the bundle or the system."""
    bad = []
    for binary in [*(app / "Contents" / "MacOS").iterdir(), *(app / "Contents" / "Frameworks").iterdir()]:
        for name in deps(binary):
            if not (name.startswith(SYSTEM) or name.startswith("@rpath/")):
                bad.append(f"{binary.name}: {name}")
        for rp in rpaths(binary):
            if not rp.startswith(("@executable_path", "@loader_path")):
                bad.append(f"{binary.name}: rpath {rp}")
    if bad:
        raise SystemExit("bundle-macos: still points outside the app:\n  " + "\n  ".join(bad))
    run("codesign", "--verify", "--deep", "--strict", str(app))


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--app", type=Path, default=DEFAULT_APP)
    ap.add_argument("--libdir", type=Path, default=Path(os.environ.get("CONDA_PREFIX", "")) / "lib",
                    help="where @rpath libraries are found (default: $CONDA_PREFIX/lib)")
    a = ap.parse_args(argv)
    if sys.platform != "darwin":
        raise SystemExit("bundle-macos: macOS only")
    if not a.app.is_dir():
        raise SystemExit(f"bundle-macos: {a.app} not found; run pixi run build first")
    libs = bundle(a.app, a.libdir)
    check(a.app)
    print(f"bundle-macos: {a.app.name} self-contained, {len(libs)} libraries:")
    for name in libs:
        print(f"  {name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
