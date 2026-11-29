"""The Rust port must give byte-identical results to the TC tooling's Python original.

Runs the TC repo's `scripts/common.py` next to the `hpl_cjk_text` extension over:
- generated strings covering every rule and token kind (always), and
- every translated entry in the private translation repo, when it is checked out locally.
  Failure output shows entry keys only, never translation text.

TC repo location: $AMFP_TC_DIR, else ../Amnesia_A_Machine_for_Pigs_TC, else mods/tc.
"""
import itertools
import os
import random
import sys
from pathlib import Path

import pytest

hpl = pytest.importorskip("hpl_cjk_text", reason="run `pixi run develop-py` first")

ROOT = Path(__file__).resolve().parents[2]
CANDIDATES = [os.environ.get("AMFP_TC_DIR"), ROOT.parent / "Amnesia_A_Machine_for_Pigs_TC", ROOT / "mods" / "tc"]
TC_DIR = next((Path(p) for p in CANDIDATES if p and (Path(p) / "scripts" / "common.py").is_file()), None)
if TC_DIR is None:
    pytest.skip("TC tooling repo not found", allow_module_level=True)
sys.path.insert(0, str(TC_DIR / "scripts"))
import common as tc  # noqa: E402

EN_SP, IDEO = " ", "　"
VARIANTS = [
    dict(),
    dict(breaks=False),
    dict(wide_space=EN_SP),
    dict(wide_space=EN_SP, breaks=False),
    dict(wide_space=" "),
    dict(icon_pad={}),
    dict(wide_space=EN_SP, icon_pad={"ZoomIn": IDEO + EN_SP, "Jump": IDEO}),
]


def both(text, **kw):
    return tc.insert_break_spaces(text, **kw), hpl.insert_break_spaces(text, **kw)


def test_constants_match():
    assert set(hpl.NO_LINE_START) == set(tc.NO_LINE_START)
    assert set(hpl.NO_LINE_END) == set(tc.NO_LINE_END)
    assert hpl.DEFAULT_ICON_PAD == tc.DEFAULT_ICON_PAD


def test_is_cjk_matches_over_the_bmp_and_beyond():
    probe = itertools.chain(range(0x20, 0x3400), range(0x4E00, 0x4F00), range(0xF900, 0x10000),
                            range(0x20000, 0x20100), range(0x3FFF0, 0x40010))
    bad = [hex(o) for o in probe if not 0xD800 <= o <= 0xDFFF and hpl.is_cjk(chr(o)) != tc.is_cjk(chr(o))]
    assert bad == []


ALPHABET = list("你好世界豬機器aZ09 ，。、！？：；…—「」『』（）“”’") + [IDEO, EN_SP, "[br]", "[u268]", "[u12x]",
            "$ButInteract", "$ButJump", "$ButForward", "$ButZoomIn", "$ButExit", "$But", "$Butx1", "[b", "[u"]


def test_generated_strings():
    rng = random.Random(2026)
    failures = []
    for n in range(4000):
        text = "".join(rng.choice(ALPHABET) for _ in range(rng.randint(0, 14)))
        for kw in VARIANTS:
            py, rs = both(text, **kw)
            if py != rs:
                failures.append((text, kw, py, rs))
    assert failures[:5] == []


def test_translation_corpus():
    tc_dir = TC_DIR / "translation" / "tc"
    if not tc_dir.is_dir():
        pytest.skip("private translation repo not checked out")
    entries = tc.load_translations(tc_dir)
    texts = [(key, str(v.get("tc") or "")) for key, v in entries.items()]
    texts = [(k, t) for k, t in texts if t.strip()]
    assert len(texts) > 1000
    mismatched = []
    for key, text in texts:
        for kw in VARIANTS[:4]:
            py, rs = both(text, **kw)
            if py != rs:
                mismatched.append(("/".join(key), {k: v for k, v in kw.items() if k != "icon_pad"}))
                break
    # keys only: the translation text is private
    assert mismatched == [], f"{len(mismatched)} entries differ, e.g. {mismatched[:10]}"


def test_break_allowed_agrees_with_inserted_spaces_on_plain_text():
    rng = random.Random(7)
    plain = list("你好世界豬機器aZ09，。、！？：；…—「」『』（）“”’")
    for _ in range(3000):
        s = "".join(rng.choice(plain) for _ in range(rng.randint(1, 12)))
        expected = "".join((" " if i and hpl.break_allowed(s[i - 1], c) else "") + c for i, c in enumerate(s))
        assert tc.insert_break_spaces(s) == expected, s


def test_decode_utf8():
    text, invalid, astral = hpl.decode_utf8("豬\U00020000a".encode() + b"\x80")
    assert text == "豬�a�"
    assert (invalid, astral) == (1, 1)
