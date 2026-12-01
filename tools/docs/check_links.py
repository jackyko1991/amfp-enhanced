"""Check every local link and anchor in the built documentation site.

    pixi run -e docs docs-check            # builds first, then checks site/
    python tools/docs/check_links.py site  # an existing build

MkDocs' strict mode checks links between Markdown pages, but not links written as HTML (the
API reference links), nor anchors inside the generated API pages. This walks every page the
guide itself produced (everything outside ``api/``) and checks each ``href`` and ``src`` that
points inside the site: the file must exist and, for ``#anchor`` links, the target page must
have an element with that id. External links (http, https, mailto) are not fetched.
"""
from __future__ import annotations

import re
import sys
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit

SKIP_SCHEMES = {"http", "https", "mailto", "data", "javascript", "tel"}


class _Page(HTMLParser):
    def __init__(self) -> None:
        super().__init__(convert_charrefs=True)
        self.links: list[str] = []
        self.ids: set[str] = set()

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        a = dict(attrs)
        for key in ("id", "name"):
            if a.get(key) and (key == "id" or tag == "a"):
                self.ids.add(a[key])  # type: ignore[arg-type]
        for key in ("href", "src"):
            if a.get(key) and not (tag == "link" and a.get("rel") in ("canonical", "alternate")):
                self.links.append(a[key])  # type: ignore[arg-type]


_cache: dict[Path, _Page] = {}


def parse(path: Path) -> _Page:
    if path not in _cache:
        page = _Page()
        page.feed(path.read_text(encoding="utf-8", errors="replace"))
        _cache[path] = page
    return _cache[path]


def site_base(root: Path) -> str:
    """The path the site is served under, from site_url in mkdocs.yml ("/amfp-enhanced/")."""
    cfg = root / "mkdocs.yml"
    m = re.search(r"^site_url:\s*(\S+)", cfg.read_text(encoding="utf-8"), re.M) if cfg.exists() else None
    path = urlsplit(m.group(1)).path if m else "/"
    return path if path.endswith("/") else path + "/"


def resolve(site: Path, page: Path, link: str, base: str = "/") -> tuple[Path | None, str]:
    """The file a link points to (None for external links) and its anchor.

    Absolute paths count from ``base``, the path the site is served under."""
    parts = urlsplit(link)
    if parts.scheme in SKIP_SCHEMES or parts.netloc:
        return None, ""
    if not parts.path:
        return page, unquote(parts.fragment)
    path = unquote(parts.path)
    if path.startswith("/"):
        if not path.startswith(base):
            return site.parent / "__outside__", ""
        target = (site / path[len(base):]).resolve()
    else:
        target = (page.parent / path).resolve()
    if parts.path.endswith("/") or target.is_dir():
        target = target / "index.html"
    return target, unquote(parts.fragment)


def check(site: Path, base: str = "/") -> list[str]:
    """All broken local links of the guide's pages, as readable lines."""
    site = site.resolve()
    problems: list[str] = []
    pages = [p for p in site.rglob("*.html") if "api" not in p.relative_to(site).parts[:1]]
    for page in sorted(pages):
        for link in parse(page).links:
            target, anchor = resolve(site, page, link, base)
            if target is None:
                continue
            where = page.relative_to(site).as_posix()
            if site not in target.parents and target != site:
                problems.append(f"{where}: {link} leaves the site")
            elif not target.exists():
                problems.append(f"{where}: {link} -> missing {target.relative_to(site).as_posix()}")
            elif anchor and target.suffix == ".html" and anchor not in parse(target).ids:
                problems.append(f"{where}: {link} -> no #{anchor}")
    return problems


def main(argv: list[str]) -> int:
    site = Path(argv[1] if len(argv) > 1 else "site")
    if not site.is_dir():
        print(f"no site at {site}; build it first (pixi run -e docs docs-build)")
        return 2
    problems = check(site, site_base(Path(__file__).resolve().parents[2]))
    pages = sum(1 for _ in site.rglob("*.html"))
    for line in problems:
        print(line)
    print(f"{len(problems)} broken link(s) in {pages} pages" if problems else f"links ok ({pages} pages)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
