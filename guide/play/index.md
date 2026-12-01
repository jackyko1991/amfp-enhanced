# Features

Every change AMFP Enhanced makes, in one place. Each one can be switched off; the
[Options reference](options.md) lists where.

## Comfort

The game moves the camera a great deal: it tilts the horizon, shakes, smears the picture,
zooms in fever moments, and turns your head for you. For many players that is the road to
motion sickness. AMFP Enhanced separates what unsettles the body from what tells the story.
The sound, the heartbeat, the fever all stay; the camera holds steadier.

- Three comfort profiles: *Original*, *Reduced* and *Comfort* (the default).
- Ten sliders: head bob, camera tilt, screen shake, blur and smear, zoom pulses, hit jolt,
  forced turns, lantern sway, arm lag, and field of view.
- A faint centre dot when the game hides the crosshair, soft edge darkening where an effect is
  removed, and a steady view at high infection.

[Comfort and motion sickness](comfort.md)

## Gamepad

- Xbox-style button prompts that show only when something can be used, carried or climbed.
- *Classic* (the original buttons) or *Modern* layout (right trigger to interact, left trigger
  to lean, left stick click to sprint).
- Look acceleration, a separate vertical look speed, and an adjustable dead zone.
- Full control of the menus, the profile window and the journal; dialogs show the buttons of
  whatever you used last.
- A connected controller shows pad buttons from the very first screen.

[Gamepad](gamepad.md)

## Guidance, hints and notes

- When a hint or a note is added, a brief line shows the button that opens it.
- An optional objective line: the newest hint's title and first sentence, in the game's own
  words, on request or when you seem to be stuck. Clue words can be coloured as a last nudge.
- Larger HUD text, if you want it.

[Guidance, hints and notes](guidance.md)

## Display and graphics

- Menus and text at their true width on widescreen (the original squeezed them by about 8 %).
- The same mouse speed at every resolution.
- A steady 60 frames per second with vsync; sharp on high-DPI screens.
- Smoother shadow edges, sharper shadows at the High setting, better texture filtering.

[Display and graphics](display.md)

## Saves and loading

- *Save game* in the pause menu: your own saves, never deleted by the game.
- Optional extra autosaves after map changes or every few minutes, always at a calm moment.
- Maps load two to five times faster on a second visit; the next map is read ahead while you
  play; the loading screen shows a percentage; shorter fades around map changes.

[Saves and loading](saves-loading.md)

## Story first

Story scenes can be skipped, but the game never invites you to. Press <kbd>Esc</kbd> or
<kbd>B</kbd> once during a scene and a small prompt appears; press again within a few seconds
and the scene runs fast to its end. Do nothing and the prompt fades away.

{{ shot("story-skip", "One press shows the prompt. A second press skips; otherwise it fades.") }}

## Chinese, Japanese and Korean text

The original game could only read part of UTF-8, so Chinese text had to be smuggled in with
escape codes, and lines could only break at spaces. AMFP Enhanced reads the full text and breaks
lines the way East Asian typography expects: never before a closing bracket or a full stop,
never after an opening one. This is used by the separate Traditional Chinese translation mod;
AMFP Enhanced itself ships English only.

{{ shot("cjk-objective", "Traditional Chinese text, wrapped natively (with the translation mod installed).") }}

## Faithful underneath

- **Physics.** The original game used a 32-bit build of its physics engine; this build compiles
  it for 64-bit. Pushed the same way in the same scene, doors and levers swing and come to rest
  the same, within 7 mm and half a degree.
- **Character animations.** The original read its animation files with a closed library that
  no longer exists. AMFP Enhanced reads them with the open-source ufbx library; all 147
  comparable animations match the original's bones, keys and timing, their poses within
  0.6 degrees and 2 mm.
