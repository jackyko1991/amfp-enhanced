# Install

AMFP Enhanced is installed **next to** the original game. It never replaces or edits any of the
game's files, and removing it leaves the game exactly as it was.

## What you need

- *Amnesia: A Machine for Pigs* from Steam or GOG, installed.
- A 64-bit Windows PC. (Linux and macOS builds exist but are not ready for play; see
  [Other platforms](#other-platforms).)
- A build of AMFP Enhanced. There is no tagged release yet: build it yourself
  ([Build](../dev/build.md)) or take the Windows build from the latest successful run of the
  project's GitHub Actions.
- [pixi](https://pixi.sh), which runs the installer with the right Python.

## Install on Windows

1. Open a terminal in the AMFP Enhanced folder.
2. Install it into your game folder (use your own path):

    ```
    pixi run install-enhanced --game "D:\SteamLibrary\steamapps\common\Machine for Pigs"
    ```

3. To start it from Steam, open the game's **Properties > Launch Options** and paste the line the
   installer prints, for example:

    ```
    "D:\SteamLibrary\steamapps\common\Machine for Pigs\aamfp_enhanced.exe" %command%
    ```

    The installer also makes Desktop and Start Menu shortcuts (leave them out with
    `--no-shortcuts`).

That is all. Start the game as usual; the title menu shows a small version line in the bottom
right corner when AMFP Enhanced is running.

## What goes where

Everything AMFP Enhanced adds lives in its own `amfp_enhanced` folder inside the game folder,
apart from one small launcher at the top:

| Path in the game folder | What it is |
|---|---|
| `aamfp_enhanced.exe` | The launcher that Steam and the shortcuts start. |
| `amfp_enhanced\bin\` | The 64-bit game and the libraries it needs. They stay apart from the original game's 32-bit files of the same names. |
| `amfp_enhanced\*.cfg` | Its own settings files, made from your install's own files. |
| `amfp_enhanced\lang\` | Copies of the game's text files, plus the English text of the new options. |

The installer builds its settings from **your** copy of the game: nothing from the game is
shipped with AMFP Enhanced.

## Saves and settings

Saves, settings and profiles are **shared** with the original game, so you can switch between
the two. A profile played with AMFP Enhanced for the first time starts on the *Modern* preset;
its gamepad layout becomes *Modern* once, and the previous key settings are kept in a backup
file next to them (`user_keys.pre_enhanced.cfg`).

!!! note "Steam features"
    The game's source code contains no Steam code, so the Steam overlay and achievements do
    not work in AMFP Enhanced. Steam still starts it, tracks play time and syncs the game files.

## Remove it

Run the same command with `--uninstall`:

```
pixi run install-enhanced --game "D:\SteamLibrary\steamapps\common\Machine for Pigs" --uninstall
```

Only the files it added are removed, and only if they are unchanged. Then clear the Steam
launch option.

## Other platforms

**Linux (x86-64).** The game builds and runs: it reaches the first map with graphics and sound.
Gameplay testing is in progress and there is no installer yet. Developers can run it with the
[dev runner](../dev/dev-runner.md).

**macOS (Apple Silicon).** AMFP Enhanced runs natively on Apple Silicon Macs, using the game
files from Steam.

The Mac version of the game on Steam is a 32-bit app, which current macOS can no longer start:
Steam warns about this, but it still downloads the game files, and those are all AMFP Enhanced
needs. Install the game in Steam, then:

1. Build the self-contained app: `pixi run bundle-macos`.
2. Install it into the game folder:

        pixi run install-enhanced --game "$HOME/Library/Application Support/Steam/steamapps/common/Machine for Pigs"

    This adds `AMFP Enhanced.app` and the `amfp_enhanced` folder next to the game's own files and
    changes none of them.
3. Open `AMFP Enhanced.app` from the game folder, or paste the line the installer prints into
   Steam's **Launch Options**.

Saves and settings live in `~/Library/Application Support/Frictional Games/Amnesia`, shared with
the original game. The game draws at the Retina screen's full resolution, and the menus keep
their proportions on it. Mouse, trackpad and gamepad all work. To remove it, run the install
command again with `--uninstall`.

If you also use the Traditional Chinese translation, install AMFP Enhanced first and the
translation after it: reinstalling AMFP Enhanced replaces the language files the translation
added to.
