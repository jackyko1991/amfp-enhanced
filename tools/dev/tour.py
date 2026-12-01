"""Scripted dev tours: drive the game through the dev bridge from a small step file, waiting on
game state (never on guesses), screenshot as you go, and finish with one contact sheet.

    pixi run dev --tour tools/dev/tours/menus.tour            # build, run, sheet in _tour/menus/

Step file, one step per line, '#' comments:
    pad <button> [xN]          a b x y back guide start ls rs lb rb up down left right
    pad <button> until k=v ... press (max 12) until the state matches, e.g. ui_focus=Options
    axis <lx|ly|rx|ry|lt|rt> <value>   hold a stick / trigger (-1..1) until set back to 0
    wait key=value ... [timeout=S]   until every key matches the bridge `state` (default 15 s)
    shot <name>                framebuffer -> <out>/<NN>_<name>.png
    clip <name> <frames> <n>   record a burst in the game (dev bridge "record"): every n-th frame,
                               half size -> <out>/<NN>_<name>_fNNN.ppm and <NN>_<name>_times.txt
    sleep <seconds>            only for animations; prefer wait
    exit                       the Esc / Start path (story skip, close menus)
    script <AngelScript>       run in the current map
    bridge <command> [args]    any dev bridge command that answers ok; {out} = the run folder
                               (e.g. bridge comfort original, bridge camtrace 300 {out}/x.txt ...)

`window=` also takes names: profiles options keyconfig loadgame customstories customstory title.
"""
from __future__ import annotations

import time
from dataclasses import dataclass, field
from pathlib import Path

PAD_BUTTONS = {"a", "b", "x", "y", "back", "guide", "start", "ls", "rs", "lb", "rb", "up", "down", "left", "right"}
WINDOWS = {"profiles": "0", "options": "1", "keyconfig": "2", "loadgame": "3",
           "customstories": "4", "customstory": "5", "title": "6"}  # eLuxMainMenuWindow


class TourError(Exception):
    pass


@dataclass
class Step:
    op: str
    line: int
    arg: str = ""
    conds: dict[str, str] = field(default_factory=dict)
    timeout: float = 15.0
    seconds: float = 0.0

    def describe(self) -> str:
        if self.op == "wait":
            return "wait " + " ".join(f"{k}={v}" for k, v in self.conds.items())
        if self.op == "pad_until":
            return f"pad {self.arg} until " + " ".join(f"{k}={v}" for k, v in self.conds.items())
        if self.op == "sleep":
            return f"sleep {self.seconds}"
        return f"{self.op} {self.arg}".rstrip()


def parse_tour(text: str) -> list[Step]:
    steps: list[Step] = []
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        op, _, rest = line.partition(" ")
        rest = rest.strip()

        def fail(msg: str) -> TourError:
            return TourError(f"line {n}: {msg}: {raw.strip()!r}")

        if op == "pad":
            parts = rest.split()
            if not parts or parts[0] not in PAD_BUTTONS:
                raise fail("pad needs a button")
            count = 1
            if len(parts) > 2 and parts[1] == "until":
                step = Step("pad_until", n, arg=parts[0])
                for tok in parts[2:]:
                    key, eq, val = tok.partition("=")
                    if not eq:
                        raise fail("expected key=value after until")
                    step.conds[key] = WINDOWS.get(val, val) if key == "window" else val
                steps.append(step)
                continue
            if len(parts) == 2 and parts[1].startswith("x") and parts[1][1:].isdigit():
                count = int(parts[1][1:])
            elif len(parts) != 1:
                raise fail("expected: pad <button> [xN]")
            if count < 1:
                raise fail("repeat must be at least 1")
            steps += [Step("pad", n, arg=parts[0]) for _ in range(count)]
        elif op == "axis":
            parts = rest.split()
            if len(parts) != 2 or parts[0] not in {"lx", "ly", "rx", "ry", "lt", "rt"}:
                raise fail("expected: axis <lx|ly|rx|ry|lt|rt> <value>")
            try:
                steps.append(Step("axis", n, arg=f"{parts[0]} {float(parts[1])}"))
            except ValueError:
                raise fail("axis value must be a number") from None
        elif op == "wait":
            step = Step("wait", n)
            for tok in rest.split():
                key, eq, val = tok.partition("=")
                if not eq:
                    raise fail("expected key=value")
                if key == "timeout":
                    try:
                        step.timeout = float(val)
                    except ValueError:
                        raise fail("timeout must be seconds") from None
                else:
                    step.conds[key] = WINDOWS.get(val, val) if key == "window" else val
            if not step.conds:
                raise fail("wait needs a condition")
            steps.append(step)
        elif op == "shot":
            if not rest or any(c in rest for c in r'\/:*?"<>| '):
                raise fail("shot needs a plain name")
            steps.append(Step("shot", n, arg=rest))
        elif op == "clip":
            parts = rest.split()
            try:
                name, frames, every = parts[0], int(parts[1]), int(parts[2])
            except (IndexError, ValueError):
                raise fail("clip needs <name> <frames> <every n-th frame>") from None
            if any(c in name for c in r'\/:*?"<>| ') or not 2 <= frames <= 240 or every < 1:
                raise fail("clip needs a plain name, 2-240 frames and a step of at least 1")
            steps.append(Step("clip", n, arg=name, seconds=float(every), timeout=float(frames)))
        elif op == "sleep":
            try:
                steps.append(Step("sleep", n, seconds=float(rest)))
            except ValueError:
                raise fail("sleep needs seconds") from None
        elif op == "exit" and not rest:
            steps.append(Step("exit", n))
        elif op == "script" and rest:
            steps.append(Step("script", n, arg=rest))
        elif op == "bridge" and rest:
            steps.append(Step("bridge", n, arg=rest))
        else:
            raise fail("unknown step")
    return steps


def parse_state(state: str) -> dict[str, str]:
    return dict(tok.split("=", 1) for tok in state.split() if "=" in tok)


def state_matches(state: str, conds: dict[str, str]) -> bool:
    kv = parse_state(state)
    return all(kv.get(k) == v for k, v in conds.items())


def _state(bridge) -> str:
    try:
        return bridge.send("state")
    except TimeoutError:  # loading: the game polls nothing until it is done
        inp = getattr(bridge, "inp", None)
        if inp is not None:
            inp.unlink(missing_ok=True)
        return ""


def run_tour(bridge, steps: list[Step], out: Path, poll: float = 0.1, pad_gap: float = 0.25,
             flatten=None) -> list[str]:
    """Runs the steps; returns the log. On a wait timeout: FAIL_line<N>.png, then TourError."""
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    flatten = flatten or (lambda p: None)
    log: list[str] = []
    t0 = time.monotonic()
    shots = 0

    def note(msg: str) -> None:
        log.append(f"{msg}  [{time.monotonic() - t0:5.1f}s]")
        print(log[-1], flush=True)

    for step in steps:
        if step.op == "pad":
            res = bridge.send("pad", step.arg)
            if res != "ok":
                raise TourError(f"line {step.line}: pad {step.arg} -> {res}")
            time.sleep(pad_gap)  # the bridge releases on its next poll (~0.1 s)
        elif step.op == "pad_until":
            for _ in range(12):
                if state_matches(_state(bridge), step.conds):
                    break
                bridge.send("pad", step.arg)
                time.sleep(max(pad_gap, poll))
            else:
                state = _state(bridge)
                if not state_matches(state, step.conds):
                    raise TourError(f"line {step.line}: {step.describe()} never matched; state: {state}")
        elif step.op == "wait":
            end = time.monotonic() + step.timeout
            state = _state(bridge)
            while not state_matches(state, step.conds):
                if time.monotonic() > end:
                    fail_png = out / f"FAIL_line{step.line}.png"
                    try:
                        bridge.send("screenshot", str(fail_png))
                        flatten(fail_png)
                    except TimeoutError:
                        pass
                    raise TourError(f"line {step.line}: {step.describe()} timed out; state: {state}")
                time.sleep(poll)
                state = _state(bridge)
        elif step.op == "shot":
            shots += 1
            png = (out / f"{shots:02d}_{step.arg}.png").resolve()
            for attempt in range(3):  # a save can fail while the window is being switched away
                res = bridge.send("screenshot", str(png))
                if res == "ok":
                    break
                time.sleep(0.5)
            if res != "ok":
                raise TourError(f"line {step.line}: screenshot -> {res}")
            flatten(png)
        elif step.op == "clip":
            shots += 1
            prefix = (out / f"{shots:02d}_{step.arg}").resolve()
            res = bridge.send("record", f"{prefix} {int(step.timeout)} {int(step.seconds)}")
            if res != "ok":
                raise TourError(f"line {step.line}: record -> {res}")
            deadline = time.monotonic() + 30 + step.timeout * step.seconds / 10
            def rec_left() -> str:
                kv = dict(x.split("=", 1) for x in _state(bridge).split() if "=" in x)
                return kv.get("rec", "0")
            while rec_left() != "0":
                if time.monotonic() > deadline:
                    raise TourError(f"line {step.line}: record did not finish")
                time.sleep(poll)
        elif step.op == "sleep":
            time.sleep(step.seconds)
        elif step.op == "axis":
            res = bridge.send("axis", step.arg)
            if res != "ok":
                raise TourError(f"line {step.line}: axis {step.arg} -> {res}")
        elif step.op == "exit":
            bridge.send("press", "exit")
        elif step.op == "script":
            bridge.send("script", step.arg)
        elif step.op == "bridge":
            name, _, args = step.arg.replace("{out}", str(out.resolve()).replace("\\", "/")).partition(" ")
            res = bridge.send(name, args)
            if res != "ok":
                raise TourError(f"line {step.line}: bridge {name} -> {res}")
        note(step.describe())
    return log


def contact_sheet(out: Path, columns: int = 3, width: int = 640) -> Path | None:
    """All shots of a run in one labelled image, for a one-glance review."""
    from PIL import Image, ImageDraw
    # A clip counts once (its first frame).
    pngs = sorted(p for p in Path(out).glob("*.png") if p.name != "sheet.png"
                  and not (p.stem[-5:-3] == "_f" and p.stem[-3:].isdigit() and p.stem[-3:] != "000"))
    if not pngs:
        return None
    thumbs = []
    for p in pngs:
        with Image.open(p) as im:
            im = im.convert("RGB")
            thumbs.append((p.stem, im.resize((width, int(im.height * width / im.width)))))
    label_h, h = 22, max(t.height for _, t in thumbs)
    rows = (len(thumbs) + columns - 1) // columns
    sheet = Image.new("RGB", (columns * width, rows * (h + label_h)), (24, 24, 24))
    draw = ImageDraw.Draw(sheet)
    for i, (name, im) in enumerate(thumbs):
        x, y = (i % columns) * width, (i // columns) * (h + label_h)
        sheet.paste(im, (x, y + label_h))
        draw.text((x + 6, y + 4), name, fill=(255, 210, 90))
    path = Path(out) / "sheet.png"
    sheet.save(path)
    return path
