"""Check the ufbx FBX loader against the original Autodesk SDK loader's output.

The game ships .anm files that the original exe cached for most of its FBX animations. For each
FBX that has one, the game (through the dev bridge) loads the animation both ways and reports
the differences: missing tracks, key counts, key times, positions, rotations, length.

    pixi run dev --keep --menu          # start a game to talk to (any screen)
    pixi run python tools/dev/fbx_oracle.py [--limit N]

Nothing from the game is copied into the repository; results go to _tour/fbx_oracle.txt.
"""
from __future__ import annotations

import argparse
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import amfp_dev as d  # noqa: E402


def fbx_with_cache(game: Path) -> list[str]:
    """Paths (relative to the game folder) of FBX files that have an .anm next to them."""
    out = []
    for root, _dirs, names in os.walk(game, followlinks=True):  # the sandbox links to the game folders
        for name in names:
            f = Path(root) / name
            if f.suffix.lower() == ".fbx" and any(f.with_suffix(ext).exists() for ext in (".anm", ".ANM")):
                out.append(f.relative_to(game).as_posix())
    return sorted(out)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--limit", type=int, default=0, help="check only the first N files")
    ap.add_argument("--x64", action="store_true", help="Windows: the 64-bit build's sandbox (_stage64)")
    args = ap.parse_args(argv)
    if args.x64:
        d.use_x64()

    files = fbx_with_cache(d.STAGE)
    if args.limit:
        files = files[: args.limit]
    folder = d.save_folder()
    list_file = folder / "fbx_oracle_list.txt"
    list_file.write_text("\n".join(files) + "\n", encoding="utf-8")

    bridge = d.Bridge(folder, timeout=600)
    print(f"checking {len(files)} FBX animations ...")
    print(bridge.send("fbxcheck", str(list_file)))

    report = Path(str(list_file) + ".out").read_text(encoding="utf-8", errors="replace").splitlines()
    out = d.ROOT / "_tour" / "fbx_oracle.txt"
    out.parent.mkdir(exist_ok=True)
    out.write_text("\n".join(report) + "\n", encoding="utf-8")
    bad = [line for line in report if " OK" not in line]
    for line in bad[:25]:
        print(line)
    print(f"{len(report) - len(bad)} / {len(report)} match; full report: {out}")
    return 0 if not bad else 1


if __name__ == "__main__":
    sys.exit(main())
