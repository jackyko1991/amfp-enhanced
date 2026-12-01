# Translating the AMFP Enhanced guide

This file is for translators and is not part of the website (`exclude_docs` in `mkdocs.yml`).

## How translations are stored

The site uses [mkdocs-static-i18n](https://ultrabug.github.io/mkdocs-static-i18n/) with the
**suffix** layout, as the pyHisto and Wavu guides. English is the default and has no suffix; a
translation sits next to the English page with the language code before `.md`:

| Language | Code | Example file |
|---|---|---|
| English (default) | — | `play/comfort.md` |
| 繁體中文 | `zh-Hant` | `play/comfort.zh-Hant.md` |

An untranslated page falls back to English. Menu titles come from each page's first `# Heading`;
section names (*Play*, *Develop*, ...) are translated with `nav_translations` in `mkdocs.yml`.
Preview with `pixi run -e docs docs-serve` and pick the language in the header; check with
`pixi run -e docs docs-check` (strict build plus link check) before a pull request.

## Rules

1. **Keep file names and links unchanged.** Link to `comfort.md`, not `comfort.zh-Hant.md`.
   Anchors (`comfort.md#what-each-slider-does`) are made from the English headings, so on a
   Chinese page give the heading an explicit id that matches: `## 各滑桿的作用 { #what-each-slider-does }`.
2. **Never translate code**: commands, file names, option keys, function names, URLs.
3. **Figures**: keep the shot id (`compare("comfort-roll", ...)`) and translate only the caption
   and the two labels. `{{ api(...) }}` links keep their target.
4. **Option names** follow the in-game Traditional Chinese text where it exists. The new options'
   translations live in the translation mod; until they are final, use a plain description and
   the English name in parentheses on first use where it helps.
5. **Terminology (zh-Hant, Taiwan usage)**: 手把 (gamepad), 動暈症 / 暈3D (motion sickness),
   視野 (field of view), 存檔 (save), 自動存檔 (autosave), 讀取 / 載入 (loading), 地圖 (map),
   提示 (hint), 筆記 (note), 日誌 (journal), 預設組合 (preset), 選項 (options), 原版 (Original),
   增強版 (Enhanced), 舒適 (Comfort). Natural sentences, not word for word.
6. **Spacing (zh-Hant)**: no space between two Chinese characters, between Chinese and
   full-width punctuation, or between Chinese and Latin text, numbers or code: `AMFP Enhanced是`,
   `64位元`, `` 執行`pixi run` ``. Do not break a line inside a Chinese sentence either: the browser
   shows the line break as a space, so keep each paragraph or list item on one line.
   `pixi run -e docs docs-check` runs `tools/docs/check_cjk_spacing.py`, which finds them
   (`--fix` removes them).
7. **Tone**: quiet and plain, like the English. No exclamation marks, no marketing.
8. **Never use text from the game** or from the private translation repository. Describe what
   you see in your own words.
9. **Do not add new material.** Change the English page first; then update the translation and
   mention the English commit you translated from.
