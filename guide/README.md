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

## Screenshots still missing

No screenshot has been captured yet. Every figure in the guide shows a marked placeholder box
(dashed border, "Screenshot not captured yet") until its file exists in `assets/shots/`. To take
them, on a machine with the game (Windows, or Linux with `~/amfp_game`):

    pixi run docs-shots            # Original + Enhanced + story runs -> assets/shots/*.webp
    pixi run docs-shots --with-tc  # also the two Chinese shots (needs the TC mod)
    pixi run docs-shots --list     # what is still missing

| Shot | Kind | Files |
|---|---|---|
| comfort-roll | pair | `comfort-roll-original.webp`, `comfort-roll-enhanced.webp` |
| comfort-zoom | pair | `comfort-zoom-original.webp`, `comfort-zoom-enhanced.webp` |
| comfort-blur | pair | `comfort-blur-original.webp`, `comfort-blur-enhanced.webp` |
| comfort-headbob | chart (camera traces) | `comfort-headbob.svg` |
| hud-controls | pair | `hud-controls-original.webp`, `hud-controls-enhanced.webp` |
| hud-toast | single | `hud-toast.webp` |
| guidance-objective | single | `guidance-objective.webp` |
| gamepad-journal | single | `gamepad-journal.webp` |
| display-gui-aspect | pair | `display-gui-aspect-original.webp`, `display-gui-aspect-enhanced.webp` |
| options-enhanced | single | `options-enhanced.webp` |
| options-comfort | single | `options-comfort.webp` |
| options-input | single | `options-input.webp` |
| loading-screen | pair | `loading-screen-original.webp`, `loading-screen-enhanced.webp` |
| quality-cellar | pair | `quality-cellar-original.webp`, `quality-cellar-enhanced.webp` |
| quality-factory | pair | `quality-factory-original.webp`, `quality-factory-enhanced.webp` |
| story-skip | single (story run) | `story-skip.webp` |
| cjk-objective | single (optional TC run) | `cjk-objective.webp` |
| cjk-options | single (optional TC run) | `cjk-options.webp` |

Spots to confirm on the first capture (written from the existing tours, not yet run for this
list): the walk towards the door for `hud-controls` must end with the door in focus, and the map
starts of `03_cellar` and `06_factory` should show shadows and texture detail well. Adjust the
steps in `tools/dev/tours/doc_shots.tour` if not; a test keeps the tour and the list in step.

The screenshots show the game's own art: keep them few and small (WebP, at most 1280 px wide),
and never add game files themselves.
