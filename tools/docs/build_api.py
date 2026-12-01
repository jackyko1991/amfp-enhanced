"""Build the C++ and Rust API reference for the documentation website.

    pixi run -e docs docs-api       # -> build/docs-api/cpp (Doxygen), build/docs-api/rust (rustdoc)

The MkDocs hook (tools/docs/hooks.py) copies both folders into the built site under ``api/``;
the Reference pages link to them. Only the code AMFP Enhanced added is documented:

* C++: every header under ``Game/src/game`` and ``HPL2/core`` whose first comment starts with
  ``AMFP-2026:`` (the files the fork added; stock engine files that only carry a marked change
  are left out), plus the C header of the Rust text library.
* Rust: the ``hpl-cjk-text`` crate (no dependencies are documented).
* Python: the text module's type stub, copied to build/docs-api/py for mkdocstrings.
"""
from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "build" / "docs-api"

CPP_DIRS = ["Game/src/game", "HPL2/core/include"]  # headers: the interfaces, not the engine glue
CPP_EXTRA = ["crates/hpl-cjk-text/include/hpl_cjk_text.h"]


def is_fork_file(path: Path) -> bool:
    """True for a file the fork added: its first comment starts with ``AMFP-2026:``.

    Added files open with ``/*`` and `` * AMFP-2026: ...`` or with ``// AMFP-2026: ...``. Stock
    engine files carry the marker only next to a change, so they are left out.
    """
    try:
        with path.open(encoding="utf-8", errors="replace") as f:
            head = [f.readline() for _ in range(2)]
    except OSError:
        return False
    if head[0].startswith("// AMFP-2026:"):
        return True
    return head[0].strip() == "/*" and head[1].strip().startswith("* AMFP-2026:")


def cpp_inputs() -> list[Path]:
    """The C++ files to document, sorted, as paths relative to the repository root."""
    files: list[Path] = []
    for d in CPP_DIRS:
        for p in (ROOT / d).rglob("*"):
            if p.suffix == ".h" and is_fork_file(p):
                files.append(p.relative_to(ROOT))
    files += [Path(p) for p in CPP_EXTRA]
    return sorted(files, key=lambda p: p.as_posix())


def build_cpp() -> Path:
    out = OUT / "cpp"
    shutil.rmtree(out, ignore_errors=True)
    OUT.mkdir(parents=True, exist_ok=True)
    inputs = cpp_inputs()
    config = (ROOT / "tools" / "docs" / "Doxyfile").read_text(encoding="utf-8")
    config += "\nOUTPUT_DIRECTORY = " + OUT.as_posix()
    config += "\nSTRIP_FROM_PATH = " + ROOT.as_posix()
    config += "\nINPUT = " + " \\\n    ".join(p.as_posix() for p in inputs) + "\n"
    proc = subprocess.run(["doxygen", "-"], input=config, text=True, cwd=ROOT,
                          capture_output=True, encoding="utf-8")
    sys.stdout.write(proc.stdout)
    if proc.returncode != 0:
        sys.stderr.write(proc.stderr)
        raise SystemExit(f"doxygen failed ({proc.returncode})")
    warnings = [line for line in proc.stderr.splitlines() if line.strip()]
    for line in warnings:
        print("doxygen:", line)
    print(f"C++ reference: {len(inputs)} files -> {out}")
    return out


def build_rust() -> Path:
    out = OUT / "rust"
    target = OUT / "target"
    env = dict(os.environ)
    env["CARGO_TARGET_DIR"] = str(target)
    env["RUSTDOCFLAGS"] = " ".join([
        "--default-theme=ayu",
        "--extend-css", str(ROOT / "tools" / "docs" / "rustdoc.css"),
        "-D", "warnings",
    ])
    subprocess.run(["cargo", "doc", "-p", "hpl-cjk-text", "--no-deps", "--locked"],
                   cwd=ROOT, env=env, check=True)
    shutil.rmtree(out, ignore_errors=True)
    shutil.copytree(target / "doc", out)
    print(f"Rust reference -> {out}")
    return out


def build_py_stub() -> Path:
    """The text module's type stub as a stub-only package, the form mkdocstrings (griffe) reads.

    maturin wants the stub as ``hpl_cjk_text.pyi`` next to pyproject.toml; griffe finds a
    compiled module's stub only as ``<name>/__init__.pyi``. mkdocs.yml lists this folder.
    """
    out = OUT / "py" / "hpl_cjk_text"
    out.mkdir(parents=True, exist_ok=True)
    shutil.copy2(ROOT / "crates" / "hpl-cjk-text-py" / "hpl_cjk_text.pyi", out / "__init__.pyi")
    print(f"Python stub -> {out}")
    return out


def main(argv: list[str]) -> int:
    which = set(argv[1:]) or {"cpp", "rust", "py"}
    if "py" in which:
        build_py_stub()
    if "cpp" in which:
        build_cpp()
    if "rust" in which:
        build_rust()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
