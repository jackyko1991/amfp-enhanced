"""The documentation shot list (tools/dev/doc_shots.py) and its step file must agree, and every
figure in the guide must name a known shot."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "dev"))
import doc_shots  # noqa: E402
import tour  # noqa: E402


def tour_text() -> str:
    return doc_shots.TOUR.read_text(encoding="utf-8")


def test_tour_and_shot_list_agree():
    assert doc_shots.check(tour_text()) == []


def test_each_run_is_a_valid_tour():
    for run in doc_shots.RUNS:
        steps = tour.parse_tour(doc_shots.tour_for(tour_text(), run))
        assert steps, run.name


def test_variant_lines_and_comfort_are_resolved():
    text = ("#@section main\nbridge comfort {comfort}\nshot a  #@enhanced note\nshot b #@original\n"
            "#@section other\nshot c\n")
    orig = doc_shots.tour_for(text, doc_shots.RUNS[0])
    enh = doc_shots.tour_for(text, doc_shots.RUNS[1])
    assert orig == "bridge comfort original\nshot b\n"
    assert enh == "bridge comfort comfort\nshot a\n"


def test_pairs_and_files():
    pair = doc_shots.SHOTS_BY_ID["comfort-roll"]
    assert pair.is_pair and pair.files() == ["comfort-roll-original.webp", "comfort-roll-enhanced.webp"]
    assert doc_shots.SHOTS_BY_ID["hud-toast"].files() == ["hud-toast.webp"]
    assert doc_shots.SHOTS_BY_ID["comfort-headbob"].files() == ["comfort-headbob.svg"]


def test_guide_uses_only_known_shots():
    used = set()
    for page in (ROOT / "guide").rglob("*.md"):
        used |= set(re.findall(r'\{\{\s*(?:shot|compare)\("([^"]+)"', page.read_text(encoding="utf-8")))
    assert used <= set(doc_shots.SHOTS_BY_ID), used - set(doc_shots.SHOTS_BY_ID)


def test_headbob_chart():
    rows = [[i, 0, 0, 0, 70, 1.7, 0, 1.6 + 0.02 * ((i % 20) / 10 - 1), i * 0.01] for i in range(120)]
    flat = [[i, 0, 0, 0, 75, 1.7, 0, 1.6, i * 0.01] for i in range(120)]
    svg = doc_shots.headbob_svg(rows, flat)
    assert svg.startswith("<svg") and svg.count("<path") == 2
