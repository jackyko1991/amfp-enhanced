"""UTF-8 decoding and CJK line breaking (避頭尾), the rules the AMFP Enhanced game uses.

A Python module built from the Rust crate ``hpl-cjk-text`` (PyO3, ``crates/hpl-cjk-text-py``),
so translation tooling breaks and decodes text exactly as the game does.

    pixi run develop-py      # build and install it into the pixi environment
    pixi run test-py         # its tests, including parity with the TC tooling

This stub describes the compiled module for editors, type checkers and the documentation;
``tests/python/test_stub.py`` checks that both list the same names.
"""

NO_LINE_START: str
"""Characters that must never start a line: closing brackets and punctuation (、。，」』）！？ ...)."""

NO_LINE_END: str
"""Characters that must never end a line: opening brackets and quotes (「『（《〈【〔“‘)."""

DEFAULT_ICON_PAD: dict[str, str]
"""Padding inserted after each ``$But<Action>`` variable whose default gamepad binding draws a
button icon, keyed by action name (LB / RB icons are two em wide)."""

ABI_VERSION: int
"""Version of the C interface the game links against (``HPL_CJK_ABI_VERSION``)."""

def insert_break_spaces(
    text: str,
    wide_space: str = "　",
    breaks: bool = True,
    icon_pad: dict[str, str] | None = None,
) -> str:
    """Insert a space wherever a line may break, for the original game's word wrap.

    The original engine breaks lines only at U+0020, so text for it gets a space at every
    allowed break. Markup tokens (``[br]``, ``[uNNNN]``, ``$But<Action>``) are kept whole.
    A port of the TC tooling's function with the same signature and defaults.

    Args:
        text: The text of one entry.
        wide_space: The wide space used for padding (default U+3000, ideographic space).
        breaks: Insert break spaces; when False, only the icon padding is applied.
        icon_pad: Padding after each ``$But<Action>``; default ``DEFAULT_ICON_PAD``.

    Returns:
        The text with spaces at the break opportunities.
    """

def break_allowed(prev: str, next: str) -> bool:
    """May a line break between ``prev`` and ``next``? The rule the Enhanced game wraps with.

    Never before a no-line-start character or a space, never after a no-line-end character,
    always after a space, between two CJK characters, and nowhere else (not inside Latin words,
    nor where Latin and CJK touch without a space).

    Args:
        prev: The character before the possible break (one character).
        next: The character after it (one character).

    Returns:
        True when a line may end after ``prev``.
    """

def is_cjk(c: str) -> bool:
    """Is ``c`` a CJK character for line-breaking purposes?

    Args:
        c: One character.

    Returns:
        True for CJK ideographs, kana, CJK symbols and punctuation, full-width forms, and
        the no-line-start / no-line-end characters.
    """

def decode_utf8(data: bytes) -> tuple[str, int, int]:
    """Decode UTF-8 the way the game reads its text files.

    The engine stores text as 16-bit units, so code points above U+FFFF are replaced with
    U+FFFD (never written as surrogate pairs), as are malformed sequences.

    Args:
        data: The raw bytes.

    Returns:
        ``(text, invalid, astral)``: the decoded text, the number of malformed sequences, and
        the number of characters above U+FFFF that were replaced.
    """
