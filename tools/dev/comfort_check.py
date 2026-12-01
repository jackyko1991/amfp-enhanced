"""Check the comfort tour's camera traces (tools/dev/tours/comfort.tour).

Each trace line: step yaw pitch roll fov aspect x y z (degrees, one line per logic step, 60/s).
Prints a table per effect for Original, Reduced and Comfort and checks the Comfort limits:
level horizon, forced turns under the cap, a small hit jolt, gentle zoom pulses.
    pixi run python tools/dev/comfort_check.py _tour/comfort
"""
from __future__ import annotations

import sys
from pathlib import Path

STEP_HZ = 60.0
TURN_CAP = 52.5          # LuxComfortTurnCapDeg(0.15)


def load(path: Path) -> list[list[float]]:
    rows = []
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) >= 6:
            rows.append([float(x) for x in parts])
    return rows


def wrap(d: float) -> float:
    return (d + 180.0) % 360.0 - 180.0


def stats(rows: list[list[float]]) -> dict[str, float]:
    speeds = [((wrap(b[1] - a[1])) ** 2 + (b[2] - a[2]) ** 2) ** 0.5 * STEP_HZ for a, b in zip(rows, rows[1:])]
    y0, p0 = rows[0][1], rows[0][2]
    return {
        "max_turn_deg_s": max(speeds, default=0.0),
        "max_offset_deg": max((((wrap(r[1] - y0)) ** 2 + (r[2] - p0) ** 2) ** 0.5 for r in rows), default=0.0),
        "max_roll_deg": max((abs(r[3]) for r in rows), default=0.0),
        "fov_min": min(r[4] for r in rows), "fov_max": max(r[4] for r in rows),
        "pos_jitter_m": max((abs(b[6] - a[6]) + abs(b[7] - a[7]) + abs(b[8] - a[8]) for a, b in zip(rows, rows[1:])), default=0.0),
    }


def main(argv: list[str]) -> int:
    out = Path(argv[1] if len(argv) > 1 else "_tour/comfort")
    fails: list[str] = []
    for effect in ("lookat", "roll", "spin", "fov", "shake"):
        print(f"\n{effect}")
        res = {}
        for prof in ("original", "reduced", "comfort"):
            f = out / f"{prof}_{effect}.txt"
            if not f.exists():
                print(f"  {prof:9s} (no trace)")
                continue
            res[prof] = s = stats(load(f))
            print(f"  {prof:9s} " + "  ".join(f"{k}={v:7.2f}" for k, v in s.items()))
        c = res.get("comfort")
        if not c:
            continue
        if c["max_roll_deg"] > 0.5:
            fails.append(f"{effect}: comfort roll {c['max_roll_deg']:.2f} deg (want level)")
        if effect == "lookat" and c["max_turn_deg_s"] > TURN_CAP * 1.1:
            fails.append(f"lookat: comfort turn {c['max_turn_deg_s']:.1f} deg/s over the {TURN_CAP} cap")
        if effect == "spin" and c["max_offset_deg"] > 10:
            fails.append(f"spin: comfort jolt {c['max_offset_deg']:.1f} deg (want about 7)")
        if effect == "fov" and c["fov_max"] - c["fov_min"] > 0.25 * c["fov_max"]:
            fails.append(f"fov: comfort pulse {c['fov_min']:.1f}-{c['fov_max']:.1f} deg too strong")
    print()
    for f in fails:
        print("FAIL", f)
    print("comfort check:", "all passed" if not fails else f"{len(fails)} failed")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
