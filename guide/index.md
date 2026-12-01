---
hide:
  - navigation
---

<div class="amfp-hero" markdown>
![An engraved brass plate: two meshing gears, a steam pipe with a valve wheel and a pressure gauge, around the name AMFP Enhanced](assets/img/hero-dark.svg#only-dark){ width="1200" height="300" }
![An engraved brass plate: two meshing gears, a steam pipe with a valve wheel and a pressure gauge, around the name AMFP Enhanced](assets/img/hero-light.svg#only-light){ width="1200" height="300" }
</div>

# AMFP Enhanced { .amfp-visually-hidden }

<p class="amfp-lead">The same descent, the same machine. A steadier view, a gamepad that answers,
and text that fits the screen.</p>

AMFP Enhanced is a modernised build of *Amnesia: A Machine for Pigs*, made from the source code
the publisher released under the GPL v3. The story, the maps, the sound and the pacing are left
exactly as they were. What changes is how the game sits on a modern computer and how kindly it
treats the player who sits in front of it.

<div class="amfp-plate" markdown>
**An unofficial fan project.** AMFP Enhanced is not made, approved or supported by Frictional
Games or The Chinese Room. You need your own copy of the game (Steam or GOG); this project
ships source code only, never the game's files, art, sound or text.
</div>

## Features Update

- **Comfort.** Camera tilt, sway, shake, smearing and sudden zooms can be softened or removed,
  each on its own slider, without taking the fever out of the story.
  [Comfort and motion sickness](play/comfort.md)
- **A gamepad that works.** Button prompts that appear only when something can be used, a
  Classic or Modern layout, and full control of menus and the journal.
  [Gamepad](play/gamepad.md)
- **Gentle guidance.** If you lose the thread, the game's own hint can come back to you, in a
  quiet line. No map, no markers. [Guidance, hints and notes](play/guidance.md)
- **Modern displays.** Correct text width on widescreen, the same mouse speed at every
  resolution, smoother shadows. [Display and graphics](play/display.md)
- **Shorter waits.** Maps load two to five times faster on a second visit, the next map is read
  ahead while you play, and the loading screen tells you how far along it is.
  [Saves and loading](play/saves-loading.md)
- **Your own saves.** Save from the pause menu whenever you like; optional extra autosaves at
  calm moments.
- **Story first.** A scene can be skipped, but only if you ask twice.
- **Chinese, Japanese and Korean text** with proper line breaking, for translation mods.

Everything new can be switched off. Under **Options > Enhanced**, the *Original* preset returns
the game as it shipped.

[Install it](play/install.md){ .md-button .md-button--primary }
[See every feature](play/index.md){ .md-button }

## Where it runs

| Platform | Status |
|---|---|
| Windows (64-bit) | Playable. Tested in game: menus and gamepad, scripts, character animations, and physics against the original game. |
| Linux (x86-64) | Runs: reaches the first map with graphics and sound. Gameplay testing in progress; no installer yet. |
| macOS (Apple Silicon) | Runs natively with the Steam game files, at the Retina screen's full resolution. Tested in game: menus, the first maps, mouse, trackpad and gamepad prompts. A full playthrough is still to come. |

## For developers

The [Develop](dev/index.md) section explains how to build the game on each platform, run the
tests, drive the game from scripts, and how the new code is laid out. The
[Reference](reference/index.md) section documents the C++, Rust and Python code this fork added.
