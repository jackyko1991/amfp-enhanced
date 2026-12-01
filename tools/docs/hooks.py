"""MkDocs hook: put the C++ and Rust API reference into the built site.

tools/docs/build_api.py (``pixi run -e docs docs-api``) writes Doxygen's HTML to
build/docs-api/cpp and rustdoc's to build/docs-api/rust; this hook copies both to
``<site>/api/cpp`` and ``<site>/api/rust`` after the build, once, at the site root (the
Traditional Chinese pages link to the same copy). The Reference pages link there.

If the folders are missing (docs-serve without docs-api), the build goes on and logs where
they would come from; ``docs-build`` always runs docs-api first.
"""
from __future__ import annotations

import logging
import shutil
from pathlib import Path

log = logging.getLogger("mkdocs.hooks.api")
ROOT = Path(__file__).resolve().parents[2]
API = ROOT / "build" / "docs-api"
PARTS = ("cpp", "rust")


def _site_root(config) -> Path:
    """The site root, also when mkdocs-static-i18n builds a language into <site>/<locale>."""
    site = Path(config["site_dir"])
    for plugin in config["plugins"].values():
        languages = getattr(getattr(plugin, "config", None), "languages", None)
        if languages and site.name in {getattr(lang, "locale", None) for lang in languages}:
            return site.parent
    return site


def on_post_build(config, **kwargs) -> None:
    root = _site_root(config)
    for part in PARTS:
        src = API / part
        dest = root / "api" / part
        if not src.is_dir():
            log.info("API reference %s not built (pixi run -e docs docs-api); skipped", part)
            continue
        shutil.rmtree(dest, ignore_errors=True)
        shutil.copytree(src, dest)
