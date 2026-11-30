"""Scripted dev tours (tools/dev/tour.py): parsing and state matching, no game needed."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "dev"))
import tour  # noqa: E402

STATE = ("map=- active=1 state=0 focus=- pos=0,0,0 move_mul=1 skip_prompt=0 skipping=0 pad_mode=1 "
         "screen=MainMenu input=1 window=1 popup=0 ui_focus=Options voice_active=0")


def test_parse_steps_comments_and_repeat():
    steps = tour.parse_tour("""
        # open options
        pad down x3      # three presses
        wait ui_focus=Options timeout=5
        pad a
        shot options
        sleep 0.5
        exit
        script SetPlayerActive(true);
    """)
    assert [s.op for s in steps] == ["pad", "pad", "pad", "wait", "pad", "shot", "sleep", "exit", "script"]
    assert steps[0].arg == "down" and steps[0].line == 3
    assert steps[3].conds == {"ui_focus": "Options"} and steps[3].timeout == 5.0
    assert steps[5].arg == "options"
    assert steps[6].seconds == 0.5
    assert steps[8].arg == "SetPlayerActive(true);"


def test_window_names_map_to_ids():
    steps = tour.parse_tour("wait window=options\nwait window=title\nwait window=profiles")
    assert [s.conds["window"] for s in steps] == ["1", "6", "0"]


@pytest.mark.parametrize("bad", ["pad", "pad nosuchbutton", "wait", "wait foo", "shot", "sleep x", "fly away",
                                 "pad a x0", "wait a=1 timeout=z"])
def test_bad_lines_fail_with_line_number(bad):
    with pytest.raises(tour.TourError, match="line 1"):
        tour.parse_tour(bad)


def test_state_matches():
    assert tour.state_matches(STATE, {"window": "1", "ui_focus": "Options"})
    assert not tour.state_matches(STATE, {"window": "0"})
    assert not tour.state_matches(STATE, {"missing": "1"})
    assert tour.state_matches(STATE, {"screen": "MainMenu", "pad_mode": "1"})


def test_parse_state():
    kv = tour.parse_state(STATE)
    assert kv["ui_focus"] == "Options" and kv["pos"] == "0,0,0"


def test_shipped_tours_parse():
    for f in (Path(tour.__file__).parent / "tours").glob("*.tour"):
        assert tour.parse_tour(f.read_text(encoding="utf-8")), f


class FakeBridge:
    """Answers state from a scripted list; records commands."""

    def __init__(self, states):
        self.states, self.sent = list(states), []

    def send(self, name, args=""):
        self.sent.append((name, args))
        if name == "state":
            return self.states.pop(0) if len(self.states) > 1 else self.states[0]
        return "ok"


def test_run_waits_then_presses(tmp_path):
    b = FakeBridge(["window=6 ui_focus=-", "window=6 ui_focus=Options"])
    log = tour.run_tour(b, tour.parse_tour("wait ui_focus=Options timeout=2\npad a"), tmp_path,
                        poll=0.0, pad_gap=0.0, flatten=lambda p: None)
    assert ("pad", "a") in b.sent
    assert log[-1].startswith("pad a")


def test_run_wait_timeout_raises_with_state(tmp_path):
    b = FakeBridge(["window=6"])
    with pytest.raises(tour.TourError, match="window=6"):
        tour.run_tour(b, tour.parse_tour("wait window=options timeout=0.05"), tmp_path,
                      poll=0.01, pad_gap=0.0, flatten=lambda p: None)
    assert ("screenshot", str(tmp_path / "FAIL_line1.png")) in b.sent


def test_pad_until_presses_until_match(tmp_path):
    steps = tour.parse_tour("pad down until ui_focus=Options window=title")
    assert steps[0].op == "pad_until" and steps[0].conds == {"ui_focus": "Options", "window": "6"}
    b = FakeBridge(["ui_focus=Continue window=6", "ui_focus=Load window=6", "ui_focus=Options window=6"])
    tour.run_tour(b, steps, tmp_path, poll=0.0, pad_gap=0.0)
    assert b.sent.count(("pad", "down")) == 2


def test_pad_until_gives_up(tmp_path):
    b = FakeBridge(["ui_focus=Exit"])
    with pytest.raises(tour.TourError, match="never matched"):
        tour.run_tour(b, tour.parse_tour("pad down until ui_focus=Options"), tmp_path, poll=0.0, pad_gap=0.0)


def test_axis_step():
    steps = tour.parse_tour("axis rx 1\naxis rx 0")
    assert [(s.op, s.arg) for s in steps] == [("axis", "rx 1.0"), ("axis", "rx 0.0")]
    with pytest.raises(tour.TourError, match="line 1"):
        tour.parse_tour("axis zz 1")
    with pytest.raises(tour.TourError, match="line 1"):
        tour.parse_tour("axis rx fast")


def test_bridge_step_sends_raw_command_with_out_dir(tmp_path):
    # e.g. the comfort tour: switch profile, record a camera trace into the run folder
    steps = tour.parse_tour("bridge comfort original\nbridge camtrace 120 {out}/roll.txt FadePlayerRollTo(45, 5, 100);")
    assert [s.op for s in steps] == ["bridge", "bridge"]
    b = FakeBridge(["window=6"])
    tour.run_tour(b, steps, tmp_path, poll=0.0, pad_gap=0.0)
    assert ("comfort", "original") in b.sent
    name, args = b.sent[-1]
    assert name == "camtrace" and args.startswith("120 " + str(tmp_path.resolve()).replace("\\", "/") + "/roll.txt ")


def test_bridge_step_error_stops_the_tour(tmp_path):
    class Refuses(FakeBridge):
        def send(self, name, args=""):
            return "error no" if name == "comfort" else super().send(name, args)
    with pytest.raises(tour.TourError, match="comfort"):
        tour.run_tour(Refuses(["x=1"]), tour.parse_tour("bridge comfort nope"), tmp_path, poll=0.0, pad_gap=0.0)
