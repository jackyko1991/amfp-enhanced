"""Figures for the guide (mkdocs-macros): screenshots and before / after comparisons.

In a page::

    {{ compare("comfort-roll", "A scripted tilt: Original (left), Comfort (right).") }}
    {{ shot("hud-toast", "A new hint and a new note, each with its button.") }}
    {{ shot_table() }}

``compare`` shows a pair from guide/assets/shots (``<id>-original.webp`` and
``<id>-enhanced.webp``) with a drag slider (guide/javascripts/compare.js; without
JavaScript, side by side). ``shot`` shows one picture (``<id>.webp`` or ``<id>.svg``). ``api`` links into the
generated C++ / Rust reference. The ids
are the ones in tools/dev/doc_shots.py; an unknown id fails the build. A shot that has not
been captured yet is drawn as a marked placeholder box with its caption, never a stand-in
picture. Labels and the placeholder text follow the page's language.
"""
from __future__ import annotations

import html
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "dev"))
import doc_shots  # noqa: E402  (pure data; Pillow is only imported when converting)

TEXT = {
    "en": {
        "original": "Original",
        "enhanced": "Enhanced",
        "slider": "Drag to compare",
        "pending": "Screenshot not captured yet",
        "pending_pair": "Comparison not captured yet",
        "id": "Shot",
        "what": "Shows",
        "where": "Where",
        "runs": "Runs",
        "state": "File",
        "ok": "captured",
        "missing": "missing",
    },
    "zh-Hant": {
        "original": "原版",
        "enhanced": "增強版",
        "slider": "拖曳以比較",
        "pending": "截圖尚未拍攝",
        "pending_pair": "比較圖尚未拍攝",
        "id": "編號",
        "what": "內容",
        "where": "位置",
        "runs": "執行",
        "state": "檔案",
        "ok": "已拍攝",
        "missing": "缺少",
    },
}


def _lang(page) -> str:
    src = getattr(getattr(page, "file", None), "src_uri", "") or ""
    return "zh-Hant" if src.endswith(".zh-Hant.md") else "en"


def _prefix(page) -> str:
    """Relative path from the page's source file to the docs root."""
    src = getattr(getattr(page, "file", None), "src_uri", "") or ""
    return "../" * src.count("/")


def _shot(shot_id: str) -> doc_shots.Shot:
    try:
        return doc_shots.SHOTS_BY_ID[shot_id]
    except KeyError:
        raise ValueError(f"unknown shot id {shot_id!r} (tools/dev/doc_shots.py SHOTS)") from None


def _exists(name: str) -> bool:
    return (doc_shots.SHOTS_DIR / name).exists()


def _placeholder(t: dict[str, str], title: str, caption: str, shot: doc_shots.Shot) -> str:
    return (
        f'<figure class="amfp-figure amfp-figure--pending" data-shot="{html.escape(shot.id)}">\n'
        f'<div class="amfp-placeholder" role="img" aria-label="{html.escape(title)}: {html.escape(caption)}">'
        f'<span class="amfp-placeholder__tag">{html.escape(title)}</span>'
        f'<span class="amfp-placeholder__id">{html.escape(shot.id)}</span></div>\n'
        f"<figcaption>{caption}</figcaption>\n</figure>\n"
    )


def define_env(env) -> None:
    @env.macro
    def shot(shot_id: str, caption: str, alt: str | None = None) -> str:
        """One screenshot (or chart) with a caption; a placeholder until it is captured."""
        s = _shot(shot_id)
        t = TEXT[_lang(env.page)]
        name = s.files()[0] if s.chart or not s.is_pair else s.files()[1]
        if not _exists(name):
            return _placeholder(t, t["pending"], caption, s)
        src = f"{_prefix(env.page)}assets/shots/{name}"
        # Captions sit over the bottom of a screenshot; a chart keeps its caption below.
        kind = " amfp-figure--chart" if s.chart else " amfp-figure--overlay"
        return (
            f'<figure class="amfp-figure{kind}" markdown="span">\n'
            f'![{html.escape(alt or caption)}]({src}){{ loading=lazy }}\n'
            f"<figcaption>{caption}</figcaption>\n</figure>\n"
        )

    @env.macro
    def compare(shot_id: str, caption: str, before: str | None = None, after: str | None = None) -> str:
        """An Original / Enhanced pair with a drag slider; a placeholder until captured."""
        s = _shot(shot_id)
        if not s.is_pair or s.chart:
            raise ValueError(f"{shot_id!r} is not a screenshot pair")
        t = TEXT[_lang(env.page)]
        before, after = before or t["original"], after or t["enhanced"]
        a, b = s.files()
        if not (_exists(a) and _exists(b)):
            return _placeholder(t, t["pending_pair"], f"{before} / {after}: {caption}", s)
        p = f"{_prefix(env.page)}assets/shots/"
        # Clips (animated WebP) are restarted together by compare.js.
        animated = " data-animated" if getattr(s, "clip", False) else ""
        # The caption sits over the bottom of the pair unless that is where the subject is.
        below = " amfp-compare--caption-below" if getattr(s, "caption_below", False) else ""
        return (
            f'<figure class="amfp-figure amfp-compare{below}" markdown="span" '
            f'data-slider-label="{html.escape(t["slider"])}"{animated}>\n'
            f'![{html.escape(before)}]({p}{a}){{ .amfp-compare__before loading=lazy }}\n'
            f'![{html.escape(after)}]({p}{b}){{ .amfp-compare__after loading=lazy }}\n'
            f'<span class="amfp-compare__label amfp-compare__label--before">{html.escape(before)}</span>'
            f'<span class="amfp-compare__label amfp-compare__label--after">{html.escape(after)}</span>\n'
            f'<figcaption>{caption}</figcaption>\n</figure>\n'
        )

    @env.macro
    def api(target: str, text: str | None = None, code: bool = True) -> str:
        """A link into the generated API reference (``api/cpp/...``, ``api/rust/...``).

        Those pages are not MkDocs pages, so the link is written as HTML with the right number
        of ``../`` for this page and language; tools/docs/check_links.py checks it after the build.
        """
        if not target.startswith(("cpp/", "rust/")):
            raise ValueError(f"api() target must start with cpp/ or rust/: {target!r}")
        url = getattr(env.page, "url", "") or ""
        href = "../" * url.count("/") + "api/" + target
        label = html.escape(text or target.rsplit("/", 1)[-1])
        return f'<a href="{html.escape(href)}">{"<code>" + label + "</code>" if code else label}</a>'

    @env.macro
    def shot_table() -> str:
        """The shot list from tools/dev/doc_shots.py, with what is captured so far."""
        t = TEXT[_lang(env.page)]
        rows = [f"| {t['id']} | {t['what']} | {t['where']} | {t['runs']} | {t['state']} |",
                "|---|---|---|---|---|"]
        for s in doc_shots.SHOTS:
            ok = all(_exists(f) for f in s.files())
            rows.append(f"| `{s.id}` | {s.what} | {s.where} | {' + '.join(s.runs)} | "
                        f"{t['ok'] if ok else t['missing']} |")
        return "\n".join(rows) + "\n"
