"""Doxygen INPUT_FILTER for the files AMFP Enhanced added (the source files stay unchanged).

* The leading header comment becomes the file's description. The files open with a plain
  block comment (``/*`` then `` * AMFP-2026: ...``) or a run of ``// AMFP-2026: ...`` lines,
  which Doxygen would ignore; the filter turns it into a ``@file`` block.
* Placeholders in comments such as ``<game>/amfp_enhanced/bin`` or ``<map>`` are escaped, so
  Doxygen does not read them as unknown HTML tags.

Doxygen runs it as ``python tools/docs/doxy_filter.py <file>`` and reads the result.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

_LEAD_BLOCK = re.compile(r"\A/\*(?!\*)(\s*\n\s*\*\s*)AMFP-2026:\s*")
_LEAD_LINES = re.compile(r"\A(?://[^\n]*\n)+")
# Tags Doxygen understands and our comments may use on purpose.
_KNOWN_TAGS = {"b", "i", "em", "strong", "code", "pre", "br", "p", "tt", "a", "ul", "ol", "li", "sub", "sup"}
_TAG = re.compile(r"<(/?)([A-Za-z_][\w.:-]*)([^<>\n]*)>")
_COMMENT_OR_STRING = re.compile(
    r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


def _escape_tags(comment: str) -> str:
    def repl(m: re.Match[str]) -> str:
        if m.group(2).lower() in _KNOWN_TAGS:
            return m.group(0)
        return "\\<" + m.group(0)[1:-1] + "\\>"
    return _TAG.sub(repl, comment)


def _lead_comment(text: str) -> str:
    m = _LEAD_BLOCK.match(text)
    if m:
        return _LEAD_BLOCK.sub(lambda m: "/** @file" + m.group(1), text, count=1)
    m = _LEAD_LINES.match(text)
    if m and text.startswith("// AMFP-2026:"):
        # "// AMFP-2026: a" / "// b" -> "/** @file a" / " * b */" (same line count)
        lines = m.group(0).splitlines()
        out = ["/** @file " + lines[0][len("// AMFP-2026:"):].strip()]
        out += [" * " + line[2:].strip() for line in lines[1:]]
        out[-1] += " */"
        return "\n".join(out) + "\n" + text[m.end():]
    return text


def filter_text(text: str) -> str:
    """The file text with its header comment made a ``@file`` block and placeholders escaped."""
    text = _lead_comment(text)

    def fix(m: re.Match[str]) -> str:
        s = m.group(0)
        return _escape_tags(s) if s.startswith("/") else s
    return _COMMENT_OR_STRING.sub(fix, text)


def main(argv: list[str]) -> int:
    data = Path(argv[1]).read_text(encoding="utf-8", errors="replace")
    sys.stdout.reconfigure(encoding="utf-8", newline="")
    sys.stdout.write(filter_text(data))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
