"""Tests for the dev-cycle driver (tools/dev/amfp_dev.py), with a fake game on the bridge."""
import sys
import threading
import time
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "dev"))
import amfp_dev  # noqa: E402


class FakeGame(threading.Thread):
    """Plays the game's side of the bridge: consume dev_bridge_in.txt, append results."""

    def __init__(self, folder: Path, handler):
        super().__init__(daemon=True)
        self.folder, self.handler, self.stop = folder, handler, threading.Event()

    def run(self):
        inp, out = self.folder / "dev_bridge_in.txt", self.folder / "dev_bridge_out.txt"
        while not self.stop.is_set():
            if inp.exists():
                text = inp.read_text(encoding="utf-8")
                inp.unlink()
                with out.open("a", encoding="utf-8") as f:
                    for line in text.splitlines():
                        cid, name, *rest = line.split(" ", 2)
                        f.write(f"{cid} {self.handler(name, rest[0] if rest else '')}\n")
            time.sleep(0.01)


@pytest.fixture
def game(tmp_path):
    g = FakeGame(tmp_path, lambda name, args: {"ping": "pong", "script": "ok"}.get(name, f"echo {name} {args}"))
    g.start()
    yield tmp_path
    g.stop.set()


def test_send_returns_matching_result(game):
    bridge = amfp_dev.Bridge(game, timeout=2)
    assert bridge.send("ping") == "pong"
    assert bridge.send("script", 'GiveHint("a", "b", "c", 0);') == "ok"
    assert bridge.send("state") == "echo state "


def test_ids_are_unique_and_old_results_are_ignored(game):
    (game / "dev_bridge_out.txt").write_text("1 stale\n", encoding="utf-8")
    bridge = amfp_dev.Bridge(game, timeout=2)
    assert bridge.send("ping") == "pong"   # must not pick up "1 stale"
    assert bridge.send("ping") == "pong"


def test_timeout_when_nobody_answers(tmp_path):
    bridge = amfp_dev.Bridge(tmp_path, timeout=0.3)
    with pytest.raises(TimeoutError):
        bridge.send("ping")


def test_dev_settings_skip_menus_and_enable_bridge():
    base = ('<Main ShowMenu="true" ExitMenuDirectly="false" SaveConfig="true" DefaultProfileName="dev_user" />\n'
            '<Screen Width="0" Height="0" Display="0" FullScreen="true" Vsync="true" AdaptiveVsync="true" />\n')
    out = amfp_dev.dev_main_settings(base, language="tchinese.lang", width=1280, height=720)
    assert 'ShowMenu="false"' in out and 'ShowPreMenu="false"' in out
    assert 'DefaultProfileName="dev"' in out
    assert 'StartLanguage="tchinese.lang"' in out
    assert 'Width="1280" Height="720"' in out and 'FullScreen="false"' in out
    assert 'Bridge="true"' in out and 'VirtualGamepad="true"' in out  # scripted pad for dev runs
    # background test windows must not throttle the game (voices would stall, subtitles linger)
    assert 'SleepWhenOutOfFocus="false"' in out
    # the stock fast-load options swap every material texture for a placeholder: always off
    assert 'FastPhysicsLoad="false"' in out and 'FastStaticLoad="false"' in out and 'FastEntityLoad="false"' in out
    # idempotent
    assert amfp_dev.dev_main_settings(out, language="tchinese.lang", width=1280, height=720) == out


def test_launch_args_put_the_map_where_the_exe_expects_it():
    # The exe accepts only an explicit "-map <file>" (LuxStartMapFromCommandLine).
    assert amfp_dev.launch_args("00_rainy_hall.map") == ["-map", "00_rainy_hall.map"]
    assert amfp_dev.launch_args(None) == []


def test_wait_active_survives_a_busy_game(tmp_path):
    # While a map loads the game answers nothing for a long time; keep asking.
    calls = {"n": 0}

    def handler(name, args):
        calls["n"] += 1
        return "map=x active=1 state=0 focus=- pos=0,0,0" if calls["n"] > 1 else "map=x active=0 state=0 focus=- pos=0,0,0"

    g = FakeGame(tmp_path, handler)
    bridge = amfp_dev.Bridge(tmp_path, timeout=0.3)
    timer = threading.Timer(0.8, g.start)  # game busy (silent) for 0.8 s
    timer.start()
    try:
        assert " active=1 " in amfp_dev.wait_active(bridge, timeout=10)
    finally:
        g.stop.set()


def test_extra_settings_are_applied():
    base = '<Main ShowMenu="true" />\n<Graphics TextureFilter="1" />\n'
    out = amfp_dev.dev_main_settings(base, extra=["Graphics.TextureFilter=2", "Graphics.SmoothShadows=false"])
    assert 'TextureFilter="2"' in out and 'SmoothShadows="false"' in out
    with pytest.raises(ValueError):
        amfp_dev.dev_main_settings(base, extra=["nonsense"])


def test_skip_story_presses_twice_and_waits_for_control(tmp_path):
    # Fake game: a story scene until it has been skipped (two exit presses), then playable.
    st = {"presses": 0, "polls": 0}

    def handler(name, args):
        if name == "press":
            st["presses"] += 1
            return "ok"
        st["polls"] += 1
        playing = st["presses"] >= 2 and st["polls"] > 3
        return ("map=m active=1 state=0 focus=- pos=0,0,0 move_mul=" + ("1" if playing else "0") +
                " skip_prompt=0 skipping=" + ("0" if playing else str(int(st["presses"] >= 2))))

    g = FakeGame(tmp_path, handler)
    g.start()
    try:
        bridge = amfp_dev.Bridge(tmp_path, timeout=2)
        state = amfp_dev.skip_story(bridge, timeout=20, poll=0.05)
        assert st["presses"] == 2 and "move_mul=1" in state
    finally:
        g.stop.set()


def test_player_in_control_needs_movement_not_just_active():
    assert amfp_dev.player_in_control("active=1 move_mul=1 skipping=0")
    assert not amfp_dev.player_in_control("active=1 move_mul=0 skipping=0")   # scripted standstill
    assert not amfp_dev.player_in_control("active=0 move_mul=1 skipping=0")
    assert not amfp_dev.player_in_control("active=1 move_mul=1 skipping=1")
