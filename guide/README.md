# The AMFP Enhanced guide (sources)

This folder is the documentation website, built with MkDocs + Material and published to
https://jackyko1991.github.io/amfp-enhanced/ by `.github/workflows/docs.yml`. This README is not
part of the site (`exclude_docs` in `mkdocs.yml`).

    pixi run -e docs docs-serve    # live preview on http://127.0.0.1:8765/amfp-enhanced/
    pixi run -e docs docs-check    # strict build + link check (what CI runs)

- English pages are `page.md`; the Traditional Chinese twin is `page.zh-Hant.md` next to it.
  Translators: read `TRANSLATING.md`.
- How the site, the API reference and the figures are made: `dev/docs.md` and
  `dev/screenshots.md` (also on the site, under Develop).

## Screenshots

All figures are captured (`assets/shots/`, English only): stills as WebP, the comfort pairs as
animated WebP recorded in the game at 30 fps, the head bob as an SVG chart. Every spot is placed
exactly (dev bridge `place`), so both sides of a pair show the same view. To take them again, on a
machine with the game (Windows, macOS, or Linux with `~/amfp_game`):

    pixi run docs-shots            # Original + Enhanced + story runs -> assets/shots/*.webp
    pixi run docs-shots --list     # the list, and anything missing

