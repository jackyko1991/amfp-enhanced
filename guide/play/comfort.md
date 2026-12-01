# Comfort and motion sickness

*A Machine for Pigs* moves its camera to make you feel ill on purpose: the horizon tilts, the
picture smears and shakes, the view lurches in and out in fever moments, and the story turns
your head for you. Some players find that unsettling in the intended way. Others simply feel
sick and stop playing.

AMFP Enhanced separates what makes the **body** sick from what tells the **story**. Sound is
never touched: the heartbeat, the breathing, the ringing ears all stay. Only the camera holds
steadier, and where an effect is taken away, the edges of the screen darken softly so the moment
still reads.

## The three profiles

Open **Options > Comfort** and pick a profile. Each one fills in the sliders below; changing any
slider afterwards shows *Custom*.

| | Original | Reduced | Comfort |
|---|---|---|---|
| Head bob | 100 % | 25 % | 0 % |
| Camera tilt | 100 % | 35 % | 0 % |
| Screen shake | 100 % | 35 % | 15 % |
| Blur and smear | 100 % | 35 % | 20 % |
| Zoom pulses | 100 % | 35 % | 20 % |
| Hit jolt | 100 % | 35 % | 15 % |
| Forced turns | 100 % | 50 % | 15 % |
| Lantern sway | 100 % | 60 % | 30 % |
| Arm lag | 100 % | 50 % | 20 % |
| Field of view | 70° | 70° | 75° |
| Centre dot, edge darkening, steady view | off | on | on |

- **Original** is the game exactly as it shipped. It is built into the program, so no settings
  file can make it differ.
- **Reduced** keeps every effect, softer.
- **Comfort** is the default under the *Modern* preset: a level horizon, no bob, gentle turns.

## What each slider does

Head bob
:   The up-and-down movement when walking, running and landing, and the panting when hurt.
    At 0 % your head stays level.

Camera tilt
:   Every tilt of the view: in scripted scenes, when leaning, when dying. At 0 % the horizon
    stays level.

Screen shake
:   Shaking from quakes, machines and blows. Lower values also smooth the jitter.

Blur and smear
:   Radial blur and the smearing trail. Lower values keep the centre of the screen sharp.

Zoom pulses
:   The sudden zooms and stretches of the view in fever moments. Lower values keep them in a
    narrow range.

Hit jolt
:   How far the view jerks when you are hit. The sound and the flash stay.

Forced turns
:   How fast the camera turns when the story turns it for you. Lower turns more gently; the
    turn still ends where the scene wants it.

Lantern sway, arm lag
:   How much the lantern swings, and how far your arms trail behind when you turn.

Field of view
:   The vertical angle of view, from 60° to 90°. The original is 70°. A little wider (75°)
    helps many players. On wider screens the picture widens, it does not zoom.

Centre dot
:   A faint dot in the middle of the screen while the game hides the crosshair: something
    steady for the eye to rest on.

Edge darkening
:   Where a distortion is removed or reduced, the edges of the screen darken softly instead,
    for a moment. The centre stays clear.

Steady view
:   At high infection the original adds lag to your look. With this on, the view follows the
    mouse and the stick at once.

## Before and after

{{ compare("comfort-roll", "A scripted tilt of 40 degrees. Under Comfort the horizon stays level and the edges darken instead.", "Original", "Comfort") }}

{{ compare("comfort-zoom", "A fever zoom pulse. Comfort keeps the view within a narrow range.", "Original", "Comfort") }}

{{ compare("comfort-blur", "Blur, smear and shake together. Comfort keeps the centre sharp.", "Original", "Comfort") }}

{{ shot("comfort-headbob", "Camera height while walking forward: Original bobs about 14 cm, Reduced about 3.5 cm, Comfort stays level.") }}

## Measured in the game

The comfort settings were checked with recorded camera traces, the same scripted moments played
under each profile:

| Moment | Original | Reduced | Comfort |
|---|---|---|---|
| Head bob while walking (up and down) | 13.7 cm | 3.4 cm | 0.1 cm |
| Scripted camera tilt | 36° | 14° | 0° |
| A forced turn | 76° per second | 75° per second | 52.5° per second |
| The jolt when hit | 42° | 14° | 5.5° |
| A fever zoom pulse | 37°–69° field of view | 58°–70° | 68°–75° |
| Shake jitter | 0.19 m per frame | 0.01 m | 0.01 m |

For scale: a person's head rises and falls about 4–5 cm per step when walking, and most
first-person games use less than that. *Reduced* stays just under real walking; the original
game's bob is about three times it.

!!! tip "If you still feel unwell"
    Try *Comfort* with the field of view at 75–80°, turn on **Steady view** and the **Centre
    dot**, and play in a lit room at a comfortable distance from the screen. In **Options >
    Input**, turning off mouse smoothing also removes a small lag from the view. Take breaks
    early, before the feeling builds.

!!! note "Still being watched"
    A few things are still being checked in real play: scenes whose timing depends on a forced
    turn finishing, the feel of the lantern and arms, and how strong the edge darkening looks in
    bright scenes.
