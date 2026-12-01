# Screenshots

The figures in this guide are taken from the game by a script, so they can be taken again after
a change and every pair differs only in its settings.

```
pixi run docs-shots                  # build, play three short runs, write guide/assets/shots/*.webp
pixi run docs-shots --no-build       # use the current build
pixi run docs-shots --list           # the shot list, and which files are still missing
pixi run docs-shots --with-tc        # also the Chinese shots (needs the TC mod's tchinese.lang)
pixi run docs-shots --convert-only   # convert the last runs' PNGs again, without the game
```

`tools/dev/doc_shots.py` runs the [dev runner](dev-runner.md) with the step file
`tools/dev/tours/doc_shots.tour` once per run:

| Run | Settings | Shots |
|---|---|---|
| `original` | the Original preset (main and profile settings), comfort profile Original | the left side of each pair |
| `enhanced` | the Modern preset, comfort profile Comfort | the right side of each pair, and the single shots |
| `story` | Modern, without skipping the opening | the skip prompt |
| `tc` (optional) | Modern, Traditional Chinese | the Chinese shots |

Each run starts in the same place and repeats the same steps, so the two sides of a pair show the
same view. The PNGs are kept in `_tour/doc_shots_<run>/` (with a contact sheet) and converted to
WebP, at most 1280 pixels wide, into `guide/assets/shots/`. The head bob chart is drawn from two
camera traces as SVG.
