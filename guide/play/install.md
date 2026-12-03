# Install

AMFP Enhanced is installed **next to** the original game. It never replaces or edits any of the
game's files (the one exception is the optional [Steam Play](#start-it-from-steam-on-a-mac) setup
on a Mac, which can be undone), and removing it leaves the game exactly as it was.

## What you need

- *Amnesia: A Machine for Pigs* from Steam or GOG, installed.
- A 64-bit Windows PC, or a Mac with Apple Silicon.
- The AMFP Enhanced download for your system, from either place below. Both offer the same file.

| Where | What to download |
|---|---|
| [GitHub Releases](https://github.com/jackyko1991/amfp-enhanced/releases) | `AMFP-Enhanced-<version>-Windows-x64.zip` or `AMFP-Enhanced-<version>-macOS-arm64.zip` |
| [Nexus Mods](https://www.nexusmods.com/amnesiaamachineforpigs/mods/9) | the Windows or macOS file under **Files**, with **Manual download** |

The zip holds no game files: it is installed into your own copy of the game, and on the first
start AMFP Enhanced sets itself up from that copy.

## Install on Windows { #install-on-windows }

=== "GitHub Releases"

    1. Download `AMFP-Enhanced-<version>-Windows-x64.zip` from the
       [latest release](https://github.com/jackyko1991/amfp-enhanced/releases/latest).
    2. Unzip everything into the game folder, the one with `aamfp.exe`, for example
       `C:\Program Files (x86)\Steam\steamapps\common\Machine for Pigs`. It only adds files.
    3. Start `aamfp_enhanced.exe`. On the first start it sets itself up from your game files.

=== "Nexus Mods"

    1. On the [AMFP Enhanced page on Nexus Mods](https://www.nexusmods.com/amnesiaamachineforpigs/mods/9),
       open **Files** and choose **Manual download** for the Windows file. (Vortex and the Nexus
       Mods app do not manage this game, so they cannot install it for you.)
    2. Unzip everything into the game folder, the one with `aamfp.exe`, for example
       `C:\Program Files (x86)\Steam\steamapps\common\Machine for Pigs`. It only adds files.
    3. Start `aamfp_enhanced.exe`. On the first start it sets itself up from your game files.

To start it from Steam, open the game's **Properties > Launch Options** and paste:

```
"C:\Program Files (x86)\Steam\steamapps\common\Machine for Pigs\aamfp_enhanced.exe" %command%
```

(with your own game folder). The title menu shows a small version line in the bottom right corner
when AMFP Enhanced is running.

## Install on macOS { #install-on-macos }

The Mac version of the game on Steam is a 32-bit app, which current macOS can no longer start:
Steam warns about this, but it still downloads the game files, and those are all AMFP Enhanced
needs. Install the game in Steam first.

=== "GitHub Releases"

    1. Download `AMFP-Enhanced-<version>-macOS-arm64.zip` from the
       [latest release](https://github.com/jackyko1991/amfp-enhanced/releases/latest).
    2. Unzip everything into the game folder,
       `~/Library/Application Support/Steam/steamapps/common/Machine for Pigs` (in Finder:
       **Go > Go to Folder**). It only adds files.
    3. Open `AMFP Enhanced.app` there. On the first start it sets itself up from your game files.

=== "Nexus Mods"

    1. On the [AMFP Enhanced page on Nexus Mods](https://www.nexusmods.com/amnesiaamachineforpigs/mods/9),
       open **Files** and choose **Manual download** for the macOS file.
    2. Unzip everything into the game folder,
       `~/Library/Application Support/Steam/steamapps/common/Machine for Pigs` (in Finder:
       **Go > Go to Folder**). It only adds files.
    3. Open `AMFP Enhanced.app` there. On the first start it sets itself up from your game files.

The first time, macOS may say it cannot check the app, because it is not from the App Store: in
Finder, two-finger click the app, choose **Open**, then **Open** again. After that it opens
normally. See [Playing on a Mac](mac.md) for the keys and the trackpad.

### Start it from Steam { #start-it-from-steam-on-a-mac }

On a Mac, Steam's **Play** button refuses the game ("32-bit applications are no longer
supported"), even with launch options: the game's own program is a 32-bit file that current macOS
cannot run. AMFP Enhanced comes with a small fix for that:

1. In the game folder, two-finger click **AMFP Enhanced - Steam Play.command** and choose
   **Open**, then **Open** again (only the first time; macOS asks because it is not from the App
   Store).
2. Choose **Set up**. It puts a small 64-bit starter in place of the game's 32-bit program, which
   is kept in `amfp_enhanced/steam_play`.
3. Press **Play** in Steam: AMFP Enhanced starts, and Steam counts the play time for the game.
   Steam's second choice, **Run Settings Launcher**, opens AMFP Enhanced at its title menu with
   **Options** already showing: it has every setting the old launcher had, and more.

To undo it, open the same file again and choose **Undo**. Steam's **Verify integrity of game
files** and game updates also put the original program back; open the file again afterwards to
set it up once more.

If you would rather not change any of the game's files, add AMFP Enhanced to Steam as its own
entry instead: **Games > Add a Non-Steam Game to My Library**, then **Browse**, and choose
`AMFP Enhanced.app` in the game folder (press ++cmd+shift+g++ to type the path).

## What goes where

Everything AMFP Enhanced adds lives in its own `amfp_enhanced` folder inside the game folder,
apart from the program itself at the top:

| Path in the game folder | What it is |
|---|---|
| `aamfp_enhanced.exe` (Windows) | The launcher that Steam and shortcuts start. |
| `AMFP Enhanced.app` (macOS) | The game, with the libraries it needs inside. |
| `AMFP Enhanced - Steam Play.command` (macOS) | Sets up (or undoes) Steam's Play button; see [Start it from Steam](#start-it-from-steam-on-a-mac). |
| `amfp_enhanced/steam_play/` (macOS) | The 64-bit starter, and the game's original program once Steam Play is set up. |
| `amfp_enhanced/bin/` (Windows) | The 64-bit game and its libraries, apart from the original game's 32-bit files of the same names. |
| `amfp_enhanced/lang/`, `override/` | The text of the new options, and its own pictures. |
| `amfp_enhanced/*.cfg`, `lang/base_*`, `lang_main/` | Written on the first start from **your** copy of the game. |

Nothing from the game is shipped with AMFP Enhanced.

## Saves and settings

Saves, settings and profiles are **shared** with the original game, so you can switch between
the two. A profile played with AMFP Enhanced for the first time starts on the *Modern* preset;
its gamepad layout becomes *Modern* once, and the previous key settings are kept in a backup
file next to them (`user_keys.pre_enhanced.cfg`).

!!! note "Steam features"
    The game's source code contains no Steam code, so the Steam overlay and achievements do
    not work in AMFP Enhanced. Steam still starts it, tracks play time and syncs the game files.

## Remove it

Delete what you unzipped: `aamfp_enhanced.exe` (Windows) or `AMFP Enhanced.app` and
`AMFP Enhanced - Steam Play.command` (macOS), and the `amfp_enhanced` folder. On a Mac where you
set up Steam Play, open the Steam Play file and choose **Undo** first. Then clear the Steam launch option if you set one. The game is as it was.

## From a build (developers)

Built from source ([Build](../dev/build.md)), it is installed with
[pixi](https://pixi.sh), which also makes Desktop and Start Menu shortcuts on Windows:

```
pixi run install-enhanced --game "<the game folder>"
pixi run install-enhanced --game "<the game folder>" --uninstall
```

On macOS, run `pixi run bundle-macos` first. `pixi run package-release` makes the same zip as a
release.

## Other platforms

**Linux (x86-64).** The game builds and runs: it reaches the first map with graphics and sound.
Gameplay testing is in progress and there is no release file yet. Developers can run it with the
[dev runner](../dev/dev-runner.md).
