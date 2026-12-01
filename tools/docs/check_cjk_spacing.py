"""Check (or fix) spaces next to Chinese text in the Traditional Chinese pages.

    python tools/docs/check_cjk_spacing.py         # list every stray space; exit 1 if any
    python tools/docs/check_cjk_spacing.py --fix   # remove them in place

The convention (guide/TRANSLATING.md): no space between two Chinese characters, between Chinese
and full-width punctuation, or between Chinese and Latin text, numbers or code ("AMFP Enhanced是",
"1080p的", "執行`pixi run`"). A space the reader would see counts, so this also catches a line
break inside a paragraph (browsers show it as a space) and a space hidden behind Markdown markup
("**舒適。** 鏡頭"). The insides of code spans, fenced code blocks, link targets and URLs are
never changed.

Checked: guide/**/*.zh-Hant.md and the Chinese strings in mkdocs.yml (nav titles, description).
Run by ``pixi run -e docs docs-check`` and by tests/python/test_docs_cjk_spacing.py.
"""
from __future__ import annotations

import re
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# Han, kana, CJK and full-width punctuation (。，、「」（）…), full-width forms.
_CJK_RANGES = [(0x2E80, 0x2FFF), (0x3000, 0x303F), (0x3040, 0x30FF), (0x3400, 0x4DBF),
               (0x4E00, 0x9FFF), (0xF900, 0xFAFF), (0xFE30, 0xFE4F), (0xFF00, 0xFFEF)]
CJK = re.compile("[" + "".join(f"{chr(a)}-{chr(b)}" for a, b in _CJK_RANGES) + "]")
NBSP = chr(0xA0)
OPAQUE = chr(0)  # stands in for code spans and URLs: counted as Latin text, never changed
MARKUP = chr(1)  # stands in for link targets; skipped like * _ [ ]
SKIP = set("*_[]" + MARKUP)
FENCE = re.compile(r"^\s*(```|~~~)")
# A line that starts a new Markdown block: the line break before it is not a space in the text.
BLOCK_START = re.compile(r"^\s*([-*+]\s|\d+[.)]\s|#|>|\||<|!!!|\?\?\?|===|\{\{|\{%|:|\$\$|```|~~~|$)")
# A line that is a block of its own (heading, table row, HTML, macro, admonition title, blank).
BLOCK_LINE = re.compile(r"^\s*(#|\||<|!!!|\?\?\?|===|\{\{|\{%|```|~~~|$)")
GAP_MD = re.compile(f"[ \t{NBSP}]+|[ \t]*\n[ \t]*")
GAP_TEXT = re.compile(f"[ \t{NBSP}]+")


@dataclass
class Hit:
    path: Path
    line: int  # 1-based
    kind: str  # "cjk-cjk" or "cjk-latin"
    context: str

    def __str__(self) -> str:
        rel = self.path.relative_to(ROOT).as_posix() if self.path.is_relative_to(ROOT) else self.path
        return f"{rel}:{self.line}: {self.kind}: {self.context}"


def _mask_line(line: str) -> str:
    """The line with code spans and URLs made opaque and link targets skippable (same length)."""
    line = re.sub(r"(`+)(.+?)\1", lambda m: OPAQUE * len(m.group(0)), line)
    line = re.sub(r"(?<=\])\([^)\s]*(\s+\"[^\"]*\")?\)", lambda m: MARKUP * len(m.group(0)), line)
    line = re.sub(r"https?://\S+", lambda m: OPAQUE * len(m.group(0)), line)
    return line


def _mask(text: str, markdown: bool) -> str:
    """The whole text masked line by line; fenced code blocks (Markdown) become opaque."""
    out, fenced = [], False
    for line in text.split("\n"):
        if markdown and FENCE.match(line):
            fenced = not fenced
            out.append(OPAQUE * len(line))
        elif fenced:
            out.append(OPAQUE * len(line))
        else:
            out.append(_mask_line(line))
    return "\n".join(out)


def _visible(masked: str, i: int, step: int) -> str:
    """The first character from i in direction step (+1/-1) that is not Markdown markup."""
    while 0 <= i < len(masked) and masked[i] in SKIP:
        i += step
    if step < 0:  # "C++", "C#", "50%" end in Latin text
        j = i
        while j >= 0 and masked[j] in "+#%":
            j -= 1
        if j < i and j >= 0 and masked[j].isascii() and masked[j].isalnum():
            i = j
    return masked[i] if 0 <= i < len(masked) else ""


def _latin(c: str) -> bool:
    return c == OPAQUE or (c.isascii() and c.isalnum())


def _gaps(text: str, markdown: bool):
    """(start, end, kind) of each whitespace run the reader sees as a stray space."""
    masked = _mask(text, markdown)
    lines = text.split("\n")
    for m in (GAP_MD if markdown else GAP_TEXT).finditer(masked):
        s, e = m.start(), m.end()
        if "\n" in m.group(0):
            row = masked.count("\n", 0, s)
            here, nxt = lines[row], lines[row + 1] if row + 1 < len(lines) else ""
            # A line break is a space only inside a paragraph: not between blocks, not after a
            # hard break (two trailing spaces).
            if BLOCK_START.match(nxt) or BLOCK_LINE.match(here) or here.endswith("  "):
                continue
        elif s == 0 or masked[s - 1] == "\n" or e == len(masked) or masked[e] == "\n":
            continue  # indentation or trailing spaces
        a, b = _visible(masked, s - 1, -1), _visible(masked, e, +1)
        if CJK.match(a) and CJK.match(b):
            yield s, e, "cjk-cjk"
        elif (CJK.match(a) and _latin(b)) or (_latin(a) and CJK.match(b)):
            yield s, e, "cjk-latin"


def check_text(text: str, path: Path, markdown: bool = True) -> list[Hit]:
    hits = []
    for s, e, kind in _gaps(text, markdown):
        line = text.count("\n", 0, s) + 1
        ctx = text[max(0, s - 8):e + 8].replace("\n", " / ")
        hits.append(Hit(path, line, kind, ctx))
    return hits


def fix_text(text: str, markdown: bool = True) -> str:
    for s, e, _ in sorted(_gaps(text, markdown), reverse=True):
        text = text[:s] + text[e:]
    return text


def files(root: Path = ROOT) -> list[tuple[Path, bool]]:
    """The checked files and whether each is Markdown."""
    pages = sorted((root / "guide").rglob("*.zh-Hant.md"))
    return [(p, True) for p in pages] + [(root / "mkdocs.yml", False)]


def check(root: Path = ROOT) -> list[Hit]:
    return [h for p, md in files(root) for h in check_text(p.read_text(encoding="utf-8"), p, md)]


def main(argv: list[str]) -> int:
    if "--fix" in argv:
        n = 0
        for p, md in files():
            text = p.read_text(encoding="utf-8")
            found = len(check_text(text, p, md))
            if found:
                p.write_text(fix_text(text, md), encoding="utf-8")
                print(f"{p.relative_to(ROOT).as_posix()}: {found} fixed")
                n += found
        print(f"{n} space(s) removed")
    hits = check()
    for h in hits:
        print(h)
    print(f"{len(hits)} stray space(s) next to Chinese text" if hits else "Chinese spacing ok")
    return 1 if hits else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
