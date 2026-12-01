"""Documentation screenshots: Original vs Enhanced pairs and single shots for the guide.

    pixi run docs-shots                       # build, run the game three times, write the WebP files
    pixi run docs-shots --no-build            # use the current build
    pixi run docs-shots --only comfort-roll   # re-take some shots (their runs still play in full)
    pixi run docs-shots --convert-only        # convert the last runs' PNGs again (no game)

It drives the game with the dev runner (amfp_dev.py) and the step file
tools/dev/tours/doc_shots.tour, once per run in RUNS, each with its own settings: the Original
run uses the Original preset, the Enhanced run the Modern preset. Every run starts from the
same place, so a pair differs only in the settings. The PNGs land in _tour/doc_shots_<run>/;
the WebP files the guide uses go to guide/assets/shots/:

    <id>-original.webp, <id>-enhanced.webp   a pair, shown with the before / after slider
    <id>.webp                                a single shot
    comfort-headbob.svg                      a chart of the camera height while walking

The guide shows a marked placeholder for every shot that has no file yet
(tools/docs/macros.py), so the docs build without any of them.

The shots show the game's own art: keep them few and small (max 1280 px wide, WebP).
"""
from __future__ import annotations

import argparse
import re
import shutil
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOUR = ROOT / "tools" / "dev" / "tours" / "doc_shots.tour"
SHOTS_DIR = ROOT / "guide" / "assets" / "shots"
RUNS_DIR = ROOT / "_tour"
MAX_WIDTH = 1280
WEBP_QUALITY = 80
# Clips (tour "clip" steps, motion effects): animated WebP, smaller so a page stays light.
CLIP_MAX_WIDTH = 960
CLIP_QUALITY = 80


@dataclass(frozen=True)
class Run:
    """One game run: a tour section with its settings."""

    name: str
    section: str
    comfort: str                       # bridge comfort profile for {comfort}
    main: tuple[str, ...] = ()         # main_settings.cfg values, Section.Key=value
    user: tuple[str, ...] = ()         # the dev profile's user_settings.cfg values
    skip_story: bool = True
    lang: str = "english.lang"         # always set: the sandbox keeps the last run's language
    optional: str | None = None        # a command-line flag that enables the run


# Graphics values of the two presets (LuxPresets.h); main_settings.cfg.
# Both runs a little brighter than the game's default (the same in each), so the dark scenes
# read on a web page.
DOC_GAMMA = "Graphics.Gamma=1.35"
# Captures run unattended: real keyboard / mouse input is ignored (a hand on the trackpad turned
# the camera between the two runs of a pair), and the game window is not pulled to the front.
DOC_UNATTENDED = "Dev.IgnoreUserInput=true"
# The guide shows the standard (Windows) key names, also when captured on a Mac.
DOC_PC_KEYS = "Dev.PcKeyNames=true"
ORIGINAL_MAIN = (
    DOC_GAMMA, DOC_UNATTENDED, DOC_PC_KEYS, "Graphics.FixGuiAspect=false", "Graphics.SmoothShadows=false", "Graphics.HDShadows=false",
    "Graphics.ShadowQuality=1", "Graphics.TextureFilter=1", "Graphics.TextureAnisotropy=1",
    "Graphics.ParallaxQuality=0", "Graphics.SSAOSamples=8", "Text.ReadableLoadingText=false",
    "Input.FixMouseScale=false",
)
MODERN_MAIN = (
    DOC_GAMMA, DOC_UNATTENDED, DOC_PC_KEYS, "Graphics.FixGuiAspect=true", "Graphics.SmoothShadows=true", "Graphics.HDShadows=true",
    "Graphics.ShadowQuality=2", "Graphics.TextureFilter=2", "Graphics.TextureAnisotropy=16",
    "Graphics.ParallaxQuality=1", "Graphics.SSAOSamples=16", "Text.ReadableLoadingText=true",
    "Input.FixMouseScale=true",
)
# Per-profile values of the two presets (LuxPresets.h); the dev profile's user_settings.cfg.
ORIGINAL_USER = (
    "Game.ShowControlsHud=false", "Game.ShowJournalToast=false", "Game.HudTextSize=0",
    "Game.Guidance=0", "Game.AutoSave=0", "Game.QuickTransitions=false",
    "Input.SmoothMouse=true", "Input.GamepadLookAccel=false",
)
MODERN_USER = (
    "Game.ShowControlsHud=true", "Game.ShowJournalToast=true", "Game.HudTextSize=1",
    "Game.Guidance=2", "Game.AutoSave=3", "Game.QuickTransitions=true",
    "Input.SmoothMouse=false", "Input.GamepadLookAccel=true",
)

RUNS = (
    Run("original", "main", "original", ORIGINAL_MAIN, ORIGINAL_USER),
    Run("enhanced", "main", "comfort", MODERN_MAIN, MODERN_USER),
    Run("story", "story", "comfort", MODERN_MAIN, MODERN_USER, skip_story=False),
)


@dataclass(frozen=True)
class Shot:
    """One figure in the guide. A pair has an Original and an Enhanced side."""

    id: str
    what: str                          # what it shows (English; the pages write the captions)
    where: str                         # map and spot, the same in every run
    runs: tuple[str, ...] = ("enhanced",)
    page: str = ""                     # the guide page that shows it
    chart: bool = False                # drawn from a camera trace, not a screenshot
    clip: bool = False                 # an animated pair (tour "clip" step): motion effects

    @property
    def is_pair(self) -> bool:
        return self.runs == ("original", "enhanced")

    def files(self) -> list[str]:
        """The file names the guide expects in guide/assets/shots/."""
        if self.chart:
            return [f"{self.id}.svg"]
        if self.is_pair:
            return [f"{self.id}-original.webp", f"{self.id}-enhanced.webp"]
        return [f"{self.id}.webp"]


PAIR = ("original", "enhanced")
FIRST_ROOM = "first room after the opening scene, the view the player starts with"
SHOTS: tuple[Shot, ...] = (
    Shot("comfort-roll", "Scripted camera tilt (40 degrees) vs a level horizon", FIRST_ROOM, PAIR,
         "play/comfort.md", clip=True),
    Shot("comfort-zoom", "Fever zoom pulse (FOV x0.5) vs the clamped view", FIRST_ROOM, PAIR,
         "play/comfort.md", clip=True),
    Shot("comfort-blur", "Radial blur, smear and shake vs a sharp centre", FIRST_ROOM, PAIR,
         "play/comfort.md", clip=True),
    Shot("comfort-headbob", "Camera height while walking: Original, Reduced and Comfort (chart)",
         "first room, 1.6 s walk towards the bedroom door", PAIR, "play/comfort.md", chart=True),
    Shot("hud-controls", "At a door: no prompt vs the control hint", "first room, 2.6 m from the bedroom door (MandusBedroomDoor in focus)",
         PAIR, "play/gamepad.md"),
    Shot("hud-toast", "New hint / New note rows with their D-pad buttons", FIRST_ROOM,
         page="play/guidance.md"),
    Shot("guidance-objective", "The objective line after a new hint", FIRST_ROOM,
         page="play/guidance.md"),
    Shot("gamepad-journal", "Journal with gamepad buttons", FIRST_ROOM + ", journal open",
         page="play/gamepad.md"),
    Shot("display-gui-aspect", "A hint at 16:9: squeezed vs correct text width",
         "first room, the game's push hint", PAIR, "play/display.md"),
    Shot("options-enhanced", "Options > Enhanced tab", "pause menu > Options", page="play/options.md"),
    Shot("options-comfort", "Options > Comfort tab", "pause menu > Options", page="play/options.md"),
    Shot("options-input", "Options > Input tab, gamepad column", "pause menu > Options",
         page="play/options.md"),
    Shot("loading-screen", "Loading screen mid-load: the stock label vs the framed one with a percentage",
         "change map to 03_cellar, the same tip and picture", PAIR, "play/saves-loading.md"),
    Shot("quality-cellar", "Graphics: Original vs Modern preset (shadows, filtering, ambient occlusion)",
         "03_cellar, map start, once in play", PAIR, "play/display.md"),
    Shot("quality-factory", "Graphics: Original vs Modern preset, a second scene",
         "06_factory, map start, once in play", PAIR, "play/display.md"),
    Shot("story-skip", "The skip prompt after one press of Esc / B", "opening scene",
         ("story",), "play/index.md"),
)
SHOTS_BY_ID = {s.id: s for s in SHOTS}


# ------------------------------------------------------------------------------ tour text
def tour_for(text: str, run: Run) -> str:
    """The tour for one run: its ``#@section``, its ``#@original`` / ``#@enhanced`` lines,
    and ``{comfort}`` filled in."""
    out: list[str] = []
    section = None
    for raw in text.splitlines():
        line = raw.strip()
        m = re.match(r"#@section\s+(\S+)", line)
        if m:
            section = m.group(1)
            continue
        if section != run.section:
            continue
        m = re.search(r"#\s*@(original|enhanced)\b", line)
        if m:
            if m.group(1) != run.name:
                continue
            line = line[:m.start()].rstrip()
        out.append(line.replace("{comfort}", run.comfort))
    return "\n".join(out) + "\n"


def shots_in(tour_text: str) -> list[str]:
    """Shot names of a plain tour, in order."""
    names = []
    for raw in tour_text.splitlines():
        line = raw.split("#", 1)[0].strip()
        if line.startswith("shot "):
            names.append(line[5:].strip())
        elif line.startswith("clip "):
            names.append(line[5:].split()[0])
    return names


def check(text: str) -> list[str]:
    """Problems between SHOTS and the tour: each screenshot taken in exactly its runs."""
    problems = []
    taken = {run.name: set(shots_in(tour_for(text, run))) for run in RUNS}
    for shot in SHOTS:
        if shot.chart:
            continue
        for run in RUNS:
            want = run.name in shot.runs
            if want != (shot.id in taken[run.name]):
                problems.append(f"{shot.id}: {'missing from' if want else 'unexpected in'} run {run.name}")
    known = set(SHOTS_BY_ID)
    for run, names in taken.items():
        problems += [f"{n}: shot in run {run} but not in SHOTS" for n in sorted(names - known)]
    return problems


def missing() -> list[str]:
    """Files the guide expects that are not in guide/assets/shots yet."""
    return [f for s in SHOTS for f in s.files() if not (SHOTS_DIR / f).exists()]


# ---------------------------------------------------------------------------- conversion
def to_webp(png: Path, dest: Path) -> None:
    from PIL import Image
    with Image.open(png) as im:
        im = im.convert("RGB")
        if im.width > MAX_WIDTH:
            im = im.resize((MAX_WIDTH, round(im.height * MAX_WIDTH / im.width)), Image.LANCZOS)
        dest.parent.mkdir(parents=True, exist_ok=True)
        im.save(dest, "WEBP", quality=WEBP_QUALITY, method=6)


def find_clip(run_dir: Path, shot_id: str) -> tuple[list[Path], list[float]] | None:
    """Frames and their times (s) of the last clip of a shot, or None if it was a still."""
    frames = sorted(run_dir.glob(f"[0-9][0-9]_{shot_id}_f[0-9][0-9][0-9].ppm")) or \
        sorted(run_dir.glob(f"[0-9][0-9]_{shot_id}_f[0-9][0-9][0-9].png"))
    if not frames:
        return None
    prefix = frames[-1].name.split("_", 1)[0]
    frames = [f for f in frames if f.name.startswith(prefix + "_")]
    times_file = run_dir / f"{prefix}_{shot_id}_times.txt"
    times = [float(x) for x in times_file.read_text(encoding="utf-8").split()] if times_file.exists() else []
    return frames, times


def clip_to_webp(frames: list[Path], times: list[float], dest: Path) -> None:
    """An endlessly looping animated WebP that plays at the captured speed."""
    from PIL import Image
    images = []
    for f in frames:
        with Image.open(f) as im:
            im = im.convert("RGB")
            if im.width > CLIP_MAX_WIDTH:
                im = im.resize((CLIP_MAX_WIDTH, round(im.height * CLIP_MAX_WIDTH / im.width)), Image.LANCZOS)
            images.append(im)
    if len(times) == len(frames) and len(times) > 1:
        durations = [max(20, round((b - a) * 1000)) for a, b in zip(times, times[1:])]
        durations.append(durations[-1] + 600)  # a short hold on the last frame before looping
    else:
        durations = [120] * len(images)
    dest.parent.mkdir(parents=True, exist_ok=True)
    images[0].save(dest, "WEBP", save_all=True, append_images=images[1:], duration=durations, loop=0,
                   quality=CLIP_QUALITY, method=6)


def find_png(run_dir: Path, shot_id: str) -> Path | None:
    hits = sorted(run_dir.glob(f"[0-9][0-9]_{shot_id}.png"))
    return hits[-1] if hits else None


def headbob_svg(original: list[list[float]], comfort: list[list[float]],
                reduced: list[list[float]] | None = None) -> str:
    """A small line chart of the camera height (cm, trend removed) over time: Original, Comfort
    and (when traced) Reduced.

    Mid-tone colours that read on the guide's light and dark themes alike (an SVG shown as an
    image cannot use the page's CSS).
    """
    def series(rows: list[list[float]]) -> list[tuple[float, float]]:
        if len(rows) < 2:
            return []
        n = len(rows)
        ys = [r[7] for r in rows]
        slope = (ys[-1] - ys[0]) / (n - 1)  # stairs or slopes: keep only the bob
        return [(i / 60.0, (y - ys[0] - slope * i) * 100.0) for i, y in enumerate(ys)]

    a, b = series(original), series(comfort)
    r = series(reduced) if reduced else []
    pts = a + b + r
    if not pts:
        raise ValueError("empty camera traces")
    t_max = max(p[0] for p in pts) or 1.0
    span = max(abs(p[1]) for p in pts) or 1.0
    w, h, pad = 640, 220, 36

    def path(s: list[tuple[float, float]]) -> str:
        return " ".join(f"{'M' if i == 0 else 'L'}{pad + t / t_max * (w - 2 * pad):.1f},"
                        f"{h / 2 - v / span * (h / 2 - pad):.1f}" for i, (t, v) in enumerate(s))

    # Legend: a short sample of each line with its name, top right.
    entries = [("orig", "Original")] + ([("red", "Reduced")] if r else []) + [("comf", "Comfort")]
    # One row above the plot area (the curves start at y = pad), right-aligned.
    step, ly = 104, 12
    lx0 = w - pad - step * len(entries)
    legend = "".join(
        f'  <line class="{cls}" x1="{lx0 + i * step}" y1="{ly}" x2="{lx0 + i * step + 26}" y2="{ly}"/>\n'
        f'  <text class="label" x="{lx0 + i * step + 32}" y="{ly + 4}">{name}</text>\n'
        for i, (cls, name) in enumerate(entries))
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" role="img"
  aria-label="Camera height while walking: Original moves up and down by about {span:.1f} cm{', Reduced a little' if r else ''}, Comfort stays level">
  <style>
    .axis {{ stroke: #8a7a60; stroke-width: 1; }}
    .label {{ fill: #8a7a60; font: 12px Georgia, serif; }}
    .orig {{ fill: none; stroke: #b5532f; stroke-width: 2; }}
    .comf {{ fill: none; stroke: #b0884a; stroke-width: 2.5; }}
    .red {{ fill: none; stroke: #7f8a68; stroke-width: 2; stroke-dasharray: 6 4; }}
  </style>
  <line class="axis" x1="{pad}" y1="{h / 2}" x2="{w - pad}" y2="{h / 2}"/>
  <line class="axis" x1="{pad}" y1="{pad / 2}" x2="{pad}" y2="{h - pad / 2}"/>
  <text class="label" x="{pad + 4}" y="{pad / 2 + 10}">+{span:.1f} cm</text>
  <text class="label" x="{pad + 4}" y="{h - pad / 2 - 2}">-{span:.1f} cm</text>
  <text class="label" x="{w - pad}" y="{h / 2 + 16}" text-anchor="end">{t_max:.1f} s</text>
  <path class="orig" d="{path(a)}"/>
  {f'<path class="red" d="{path(r)}"/>' if r else ''}
  <path class="comf" d="{path(b)}"/>
{legend}
</svg>
"""


def load_trace(path: Path) -> list[list[float]]:
    rows = []
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) >= 9:
            rows.append([float(x) for x in parts])
    return rows


def convert(only: set[str] | None = None) -> list[str]:
    """Write the WebP / SVG files from the last runs' output; returns the files written."""
    written = []
    for shot in SHOTS:
        if only and shot.id not in only:
            continue
        if shot.chart:
            traces = [RUNS_DIR / f"doc_shots_{r}" / "headbob.txt" for r in shot.runs]
            if all(t.exists() for t in traces):
                dest = SHOTS_DIR / shot.files()[0]
                red = RUNS_DIR / "doc_shots_enhanced" / "headbob_reduced.txt"   # the same walk under Reduced
                dest.write_text(headbob_svg(load_trace(traces[0]), load_trace(traces[1]),
                                            load_trace(red) if red.exists() else None), encoding="utf-8")
                written.append(dest.name)
            continue
        for run, name in zip(shot.runs if shot.is_pair else shot.runs[:1], shot.files()):
            clip = find_clip(RUNS_DIR / f"doc_shots_{run}", shot.id)
            if clip is not None:
                clip_to_webp(clip[0], clip[1], SHOTS_DIR / name)
                written.append(name)
                continue
            png = find_png(RUNS_DIR / f"doc_shots_{run}", shot.id)
            if png is not None:
                to_webp(png, SHOTS_DIR / name)
                written.append(name)
    return written


# ----------------------------------------------------------------------------------- runs
def set_user_settings(values: tuple[str, ...]) -> Path:
    """Write the run's values into the dev profile's user_settings.cfg (created from the
    Enhanced defaults when the profile has none yet)."""
    import amfp_dev
    amfp_dev.stage_links()
    profile = amfp_dev.save_folder() / "dev"
    cfg = profile / "user_settings.cfg"
    if cfg.exists():
        text = cfg.read_text(encoding="utf-8")
    else:
        default = amfp_dev.STAGE / "amfp_enhanced" / "default_user_settings.cfg"
        text = default.read_text(encoding="utf-8") if default.exists() else "<UserSettings>\n</UserSettings>\n"
    for item in values:
        m = re.fullmatch(r"(\w+)\.(\w+)=(.*)", item)
        if not m:
            raise ValueError(f"expected Section.Key=value, got {item!r}")
        text = amfp_dev._set_attr(text, m.group(1), m.group(2), m.group(3))
    profile.mkdir(parents=True, exist_ok=True)
    cfg.write_text(text, encoding="utf-8")
    return cfg


def play(run: Run, build: bool) -> int:
    import amfp_dev
    plain = RUNS_DIR / f"doc_shots_{run.name}.tour"
    RUNS_DIR.mkdir(exist_ok=True)
    plain.write_text(tour_for(TOUR.read_text(encoding="utf-8"), run), encoding="utf-8")
    set_user_settings(run.user)
    argv = ["--tour", str(plain), "--max-seconds", "600"]
    argv += [] if build else ["--no-build"]
    if run.skip_story:
        argv.append("--skip-story")
    if run.lang:
        argv += ["--lang", run.lang]
    for item in run.main:
        argv += ["--set", item]
    if not run.skip_story:
        # A new game without skipping, not the title menu the dev runner picks for a tour
        # without --skip-story (its ShowMenu=true comes first, so this one wins).
        argv += ["--set", "Main.ShowMenu=false"]
    print(f"== run {run.name}: {' '.join(argv)}", flush=True)
    return amfp_dev.main(argv)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--no-build", action="store_true", help="use the current build")
    ap.add_argument("--only", action="append", default=[], metavar="ID", help="shot id to convert (repeatable)")
    ap.add_argument("--convert-only", action="store_true", help="no game: convert the last runs' PNGs")
    ap.add_argument("--list", action="store_true", help="print the shot list and what is missing")
    args = ap.parse_args(argv)

    problems = check(TOUR.read_text(encoding="utf-8"))
    if problems:
        print("doc_shots.tour and SHOTS disagree:\n  " + "\n  ".join(problems))
        return 2
    if args.list:
        gone = set(missing())
        for s in SHOTS:
            state = "missing" if any(f in gone for f in s.files()) else "ok"
            print(f"{s.id:20} {'+'.join(s.runs):18} {state:8} {s.where}")
        return 0

    only = set(args.only) or None
    unknown = (only or set()) - set(SHOTS_BY_ID)
    if unknown:
        ap.error(f"unknown shot id: {', '.join(sorted(unknown))}")
    if not args.convert_only:
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        wanted_runs = {r for s in SHOTS if not only or s.id in only for r in s.runs}
        build = not args.no_build
        for run in RUNS:
            if run.name not in wanted_runs or (run.optional and not getattr(args, run.optional)):
                continue
            shutil.rmtree(RUNS_DIR / f"doc_shots_{run.name}", ignore_errors=True)
            if play(run, build) != 0:
                print(f"run {run.name} failed; see _tour/doc_shots_{run.name}/")
            build = False  # once is enough
    written = convert(only)
    print(f"wrote {len(written)} file(s) to {SHOTS_DIR.relative_to(ROOT)}")
    left = missing()
    if left:
        print("still missing:\n  " + "\n  ".join(left))
    return 0


if __name__ == "__main__":
    sys.exit(main())
