# Options reference

Every option AMFP Enhanced adds, by the tab it is on. The game's own options are unchanged.

## Presets

The **Preset** box at the top of **Options > Enhanced** sets everything below at once:

- **Original**: the game as it shipped.
- **Modern**: every fix and comfort option on. New profiles start here.
- **Custom**: shown as soon as any single value differs from both presets.

| Setting | Original | Modern |
|---|---|---|
| Correct text width on widescreens | off | on |
| Same mouse speed at every resolution | off | on |
| Readable loading text | off | on |
| Smooth shadow edges | off | on |
| Sharper shadows | off | on |
| Show control hints | off | on |
| Show new hint / note shortcut | off | on |
| Quick transitions | off | on |
| Guidance | Off | Normal |
| Autosave | Off | Every 10 min |
| Text size | Normal | Large |
| Comfort profile | Original | Comfort |
| Mouse smoothing (Input tab) | on | off |
| Gamepad look acceleration (Input tab) | off | on |
| Texture filtering (Graphics tab) | bilinear | trilinear, 16× anisotropic |
| Shadow quality (Graphics tab) | Medium | High |
| Parallax quality (Graphics tab) | simple | relief |
| Ambient occlusion samples | 8 | 16 |

## Enhanced tab

{{ shot("options-enhanced", "Options > Enhanced.") }}

| Option | What it does | More |
|---|---|---|
| Preset | Original / Modern / Custom, as above. | |
| Text | Size of hints, control prompts and the objective line: Normal, Large, Larger. Subtitles keep their size. | [Guidance](guidance.md#text-size) |
| Same mouse speed at every resolution | Without it, turning gets slower the higher the resolution. | [Display](display.md#mouse) |
| Readable loading text | An outline that lifts the loading label off the picture. | [Display](display.md#loading-screen-text) |
| Correct text width on widescreens | The original squeezes menus and text by about 8 %. | [Display](display.md#widescreen-text-and-menus) |
| Smooth shadow edges | Softens the stepped edges of shadows. | [Display](display.md#shadows-and-textures) |
| Sharper shadows | Doubles shadow detail at High shadow quality. | [Display](display.md#shadows-and-textures) |
| Fog thickness | How thick each level's haze is; 100 % is the original. | [Display](display.md#fog) |
| Fog colour | How much of the haze's tint is kept; 0 % is neutral grey. | [Display](display.md#fog) |
| Show control hints | The button prompt when something can be used or carried. | [Gamepad](gamepad.md#button-prompts) |
| Show new hint / note shortcut | A brief line with the button that opens a new hint or note. | [Guidance](guidance.md#new-hint-new-note) |
| Quick transitions | Shorter fades around map changes; any key continues once loaded. | [Saves and loading](saves-loading.md#the-loading-screen) |
| Guidance | Off, Light, Normal, Full. | [Guidance](guidance.md#guidance-levels) |
| Autosave | Off, Map change, Every 5 / 10 / 15 min. | [Saves and loading](saves-loading.md#autosave) |

## Comfort tab

{{ shot("options-comfort", "Options > Comfort: the profile, ten sliders and three switches.") }}

The **Profile** box (Original, Reduced, Comfort, Custom), ten sliders (head bob, camera tilt,
screen shake, blur and smear, zoom pulses, hit jolt, forced turns, lantern sway, arm lag, field
of view) and three switches (centre dot, edge darkening, steady view). Each is explained in
[Comfort and motion sickness](comfort.md#what-each-slider-does).

## Input tab

{{ shot("options-input", "Options > Input, with the gamepad settings.") }}

| Option | What it does |
|---|---|
| Gamepad layout | Classic (original buttons) or Modern. See [Layouts](gamepad.md#layouts). |
| Look acceleration | Finer aim with small stick moves; faster turns at full tilt. |
| Gamepad vertical look speed | Up and down look speed on its own. |
| Stick dead zone | Raise it if the view drifts on its own. |

The key configuration also lists two actions the original had hidden or lacked:
**Last note** (<kbd>N</kbd>, reopens the last note, hint or diary you read) and **Show objective**
(<kbd>O</kbd>).

## Settings files

The options are stored with the game's own settings, in your profile folder under Documents, so
they are shared with the original game. The original game ignores the ones it does not know.
