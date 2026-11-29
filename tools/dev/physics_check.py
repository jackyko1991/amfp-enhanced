"""Physics parity: the same scripted pushes on two builds, compared step by step.

Each build starts the first map, skips to the point the player can move, then pushes a door,
a chair, a bottle and a lever (AddPropImpulse) while the dev bridge records the object's main
physics body every logic step (`trace`). Tumbling objects never follow identical paths on two
physics engines, so the comparison looks at behaviour: did it move, how far, how far did it
swing, when did it settle, and where did it come to rest.

    pixi run python tools/dev/physics_check.py --baseline <32-bit exe> [--steps 300]

The baseline is the 32-bit exe with Frictional's original Newton; the other run is the 64-bit
CMake build (--x64 sandbox). Traces and the report go to _tour/physics/.
"""
from __future__ import annotations

import argparse
import math
import os
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import amfp_dev as d  # noqa: E402

DOOR = "MandusBedroomDoor"
SCENARIOS = [
    # name, entity, script run before the push, push (same step as the first recorded one)
    ("door", DOOR, f'SetSwingDoorLocked("{DOOR}", false, false); SetSwingDoorDisableAutoClose("{DOOR}", true);',
     f'AddPropImpulse("{DOOR}", 60, 0, 60, "world");'),  # hard enough to reach the hinge limit
    ("chair", "chair_nice02_4", "", 'AddPropImpulse("chair_nice02_4", 0, 10, 8, "world");'),
    ("book", "book_bible_2", "", 'AddPropImpulse("book_bible_2", 0.4, 0.3, 0, "world");'),
    ("lever", "GunLever", 'SetLeverStuckState("GunLever", 0, false);', 'AddPropImpulse("GunLever", 0, 0, 6, "world");'),
]


# ---------------------------------------------------------------------------- recording
def record(label: str, exe: str | None, x64: bool, out: Path, steps: int) -> None:
    """Start one build, skip to player control, run every scenario, keep the traces."""
    if exe:
        os.environ["AMFP_BUILT_EXE"] = exe
    else:
        os.environ.pop("AMFP_BUILT_EXE", None)
    # the 32-bit baseline runs in the old _stage (the game's own 32-bit DLLs next to it)
    d.X64 = x64
    d.STAGE = d.ROOT / ("_stage64" if x64 else "_stage")
    d.EXE_NAME = "AmnesiaAMFP.exe" if x64 else "aamfp_enhanced.exe"
    folder = d.stage(None, [])
    d.launch(None)
    d.start_watchdog(240)
    bridge = d.Bridge(folder, timeout=20)
    bridge.wait_ready()
    print(f"[{label}] {d.skip_story(bridge)[:60]}")
    time.sleep(2)  # let everything settle after the skip
    out.mkdir(parents=True, exist_ok=True)
    for name, entity, setup, push in SCENARIOS:
        if setup:
            bridge.send("script", setup)
            time.sleep(0.5)
        trace = (out / f"{name}.txt").resolve()  # no spaces: the bridge splits its arguments on them
        assert " " not in str(trace), trace
        trace.unlink(missing_ok=True)
        res = bridge.send("trace", f"{entity} {steps} {trace} {push}")
        print(f"[{label}] {name}: {res}")
        time.sleep(steps / 60.0 * 1.5 + 1.0)
    try:
        bridge.send("quit")
    except TimeoutError:
        pass
    time.sleep(2)
    d.kill()


# ---------------------------------------------------------------------------- comparison
def load(path: Path) -> list[list[float]]:
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) == 13:
            rows.append([float(x) for x in parts[1:]])
    return rows


def angle(a: list[float], b: list[float]) -> float:
    dot = sum(x * y for x, y in zip(a, b))
    na = math.sqrt(sum(x * x for x in a)) or 1.0
    nb = math.sqrt(sum(x * x for x in b)) or 1.0
    return math.degrees(math.acos(max(-1.0, min(1.0, dot / (na * nb)))))


def summary(rows: list[list[float]]) -> dict:
    """Travel, peak swing, settle step and final pose of one trace."""
    if not rows:
        return {}
    p0, f0 = rows[0][0:3], rows[0][3:6]
    dist = [math.dist(r[0:3], p0) for r in rows]
    swing = [angle(r[3:6], f0) for r in rows]
    speed = [math.sqrt(sum(v * v for v in r[9:12])) for r in rows]
    settle = next((i for i in range(len(rows)) if all(s < 0.05 for s in speed[i:])), len(rows))
    return {"moved": max(dist) > 0.01 or max(swing) > 1.0, "max_dist": max(dist), "max_swing": max(swing),
            "settle_step": settle, "final_pos": rows[-1][0:3], "final_fwd": rows[-1][3:6], "final_up": rows[-1][6:9]}


def compare(base_dir: Path, new_dir: Path) -> list[str]:
    lines = []
    for name, entity, _setup, _push in SCENARIOS:
        a, b = base_dir / f"{name}.txt", new_dir / f"{name}.txt"
        if not a.exists() or not b.exists():
            lines.append(f"{name}: missing trace (baseline {a.exists()}, x64 {b.exists()})")
            continue
        sa, sb = summary(load(a)), summary(load(b))
        if not sa or not sb:
            lines.append(f"{name}: empty trace")
            continue
        lines.append(
            f"{name} ({entity}): moved {sa['moved']}/{sb['moved']}  "
            f"travel {sa['max_dist']:.3f}/{sb['max_dist']:.3f} m  "
            f"peak swing {sa['max_swing']:.1f}/{sb['max_swing']:.1f} deg  "
            f"settled at step {sa['settle_step']}/{sb['settle_step']}  "
            f"rest offset {math.dist(sa['final_pos'], sb['final_pos']):.3f} m, "
            f"{max(angle(sa['final_fwd'], sb['final_fwd']), angle(sa['final_up'], sb['final_up'])):.1f} deg")
    return lines


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--baseline", required=True, help="32-bit exe with the original Newton (dev bridge with trace)")
    ap.add_argument("--steps", type=int, default=300, help="logic steps to record per push (60 per second)")
    ap.add_argument("--compare-only", action="store_true", help="only compare traces already recorded")
    ap.add_argument("--variance", action="store_true",
                    help="also record the baseline a second time: how much one build differs from itself")
    args = ap.parse_args(argv)

    root = d.ROOT / "_tour" / "physics"
    base_dir, new_dir = root / "x86_original_newton", root / "x64_community_newton"
    if not args.compare_only:
        record("x86", args.baseline, False, base_dir, args.steps)
        record("x64", None, True, new_dir, args.steps)
    report = ["baseline (32-bit, original Newton) / x64 (community Newton)", *compare(base_dir, new_dir)]
    if args.variance:
        again = root / "x86_original_newton_again"
        if not args.compare_only:
            record("x86 again", args.baseline, False, again, args.steps)
        report += ["", "baseline / baseline again (same build twice)", *compare(base_dir, again)]
    (root / "report.txt").write_text("\n".join(report) + "\n", encoding="utf-8")
    print("\n".join(report))
    return 0


if __name__ == "__main__":
    sys.exit(main())
