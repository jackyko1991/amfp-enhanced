# Questions

## Is this an official release?

No. AMFP Enhanced is an unofficial fan project built from the source code that was released
under the GPL v3. It is not made, approved or supported by Frictional Games or The Chinese Room.
Please do not ask them for help with it.

## Do I need to own the game?

Yes. AMFP Enhanced contains no files from the game: no art, sound, maps or text. It runs on your
own copy from Steam or GOG.

## Does it change the story?

No. The maps, scripts, text, voices and music are the game's own, untouched. Story scenes play
as they always did; you can skip one, but only by asking twice.

## Will it break my saves or my original game?

No. It installs next to the game and never edits the game's files (apart from the optional
[Steam Play](install.md#start-it-from-steam-on-a-mac) setup on a Mac, which can be undone). Saves
and settings are shared, so you can go back and forth. Options the original game does not know
are simply ignored by it. To remove AMFP Enhanced, delete what you unzipped
([Install](install.md#remove-it)).

## How do I get the original experience back?

**Options > Enhanced > Preset > Original.** It turns every addition off. The *Original* comfort
profile is built into the program and is exactly the game as shipped.

## I still feel motion sick. What else can I try?

Use the *Comfort* profile, set the field of view to 75–80°, and turn on **Steady view** and the
**Centre dot**. Turn off mouse smoothing in the Input tab. See
[Comfort and motion sickness](comfort.md#measured-in-the-game) for what each setting removes.

## Why is there no map or objective marker?

Because being lost is part of this game, and a marker would tell you exactly where to go. The
guidance options bring back the game's own hint text, quietly, when you ask or when you seem
stuck. See [Guidance](guidance.md).

## Why not more than 60 frames per second?

The game's physics, animations and scripts all run on fixed 60 steps per second. Drawing more
frames than that would mean guessing between steps, which risks jittering cameras, objects
passing through each other and doors that stick. A steady 60 is the safer choice.

## Do Steam achievements and the overlay work?

No. The released source code contains no Steam code. Steam still starts the game and counts
your play time.

## Can I play in Chinese, Japanese or Korean?

AMFP Enhanced ships English text only, but it reads and lays out East Asian text properly, so a
translation mod can use it. A **Traditional Chinese (繁體中文) translation** is available as a separate
mod on Nexus Mods: [AMFP Traditional Chinese Translation](https://www.nexusmods.com/amnesiaamachineforpigs/mods/10). It has a file for the original game and one for AMFP
Enhanced: install and start AMFP Enhanced once, unzip the translation into the game folder, then
choose 繁體中文 in **Options > Game > Language**. With AMFP Enhanced, Chinese text wraps natively.

## Where are the map caches, and can I delete them?

Next to your saves, in an `AMFP Enhanced/map_cache` folder (Windows: `Documents\Amnesia\AMFP
Enhanced`; Mac: `~/Library/Application Support/Frictional Games/Amnesia/AMFP Enhanced`). They take
about 1.2 GB once every map has been visited. Deleting the folder is safe; the next load of
each map is simply slower once.

## Does it run on Linux or Mac?

On Apple Silicon Macs, yes: download the macOS file and unzip it into the game folder Steam
downloads (see [Install on macOS](install.md#install-on-macos) and [Playing on a Mac](mac.md)).
It has been played through the first maps; a full playthrough is still to come. Linux builds and
runs from source, but there is no release file for it yet
([Other platforms](install.md#other-platforms)).

## Where do I report a problem?

On the project's [GitHub issues](https://github.com/jackyko1991/amfp-enhanced/issues). Say which
platform you use, which options you changed, and attach `hpl.log` from the game's save folder
if you can.
