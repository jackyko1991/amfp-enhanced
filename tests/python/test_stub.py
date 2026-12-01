"""The type stub of the Python text module (crates/hpl-cjk-text-py/hpl_cjk_text.pyi) must list
exactly what the compiled module exports, with the same parameters: editors, type checkers and
the documentation read the stub, not the module."""
import ast
import re
from pathlib import Path

import pytest

hpl = pytest.importorskip("hpl_cjk_text", reason="run `pixi run develop-py` first")

STUB = Path(__file__).resolve().parents[2] / "crates" / "hpl-cjk-text-py" / "hpl_cjk_text.pyi"


def stub_names() -> tuple[dict[str, list[str]], set[str]]:
    tree = ast.parse(STUB.read_text(encoding="utf-8"))
    funcs = {n.name: [a.arg for a in n.args.args] for n in tree.body if isinstance(n, ast.FunctionDef)}
    consts = {n.target.id for n in tree.body if isinstance(n, ast.AnnAssign)}
    return funcs, consts


def module_names() -> set[str]:
    # maturin's package also exposes the extension itself under its own name
    return {n for n in dir(hpl) if not n.startswith("_") and n != "hpl_cjk_text"}


def params(func) -> list[str]:
    """Parameter names from PyO3's text signature (inspect cannot parse its '\\u{3000}' default)."""
    sig = func.__text_signature__.strip("()")
    return [re.split(r"[=:]", p.strip(), maxsplit=1)[0].strip() for p in sig.split(",") if p.strip()]


def test_stub_lists_the_module_exports():
    funcs, consts = stub_names()
    assert set(funcs) | consts == module_names()


def test_stub_parameters_match():
    funcs, _ = stub_names()
    for name, expected in funcs.items():
        assert params(getattr(hpl, name)) == expected, name


def test_stub_constants_have_the_right_types():
    assert isinstance(hpl.NO_LINE_START, str) and isinstance(hpl.NO_LINE_END, str)
    assert isinstance(hpl.DEFAULT_ICON_PAD, dict) and isinstance(hpl.ABI_VERSION, int)
