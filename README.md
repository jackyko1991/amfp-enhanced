AMFP Enhanced
=============

A modernised build of *Amnesia: A Machine for Pigs* that keeps the story exactly as it was
and makes the game more comfortable to play today.

You need your own copy of the game (Steam or GOG). This repository holds source code only:
no game files, art, sound or text from the game.

The guide, in English and Traditional Chinese, is at
https://jackyko1991.github.io/amfp-enhanced/ (sources in `guide/`; preview with
`pixi run -e docs docs-serve`).


What you get
------------

- **Comfort:** less camera sway and head bob in scripted scenes, with an Original / Modern
  preset and every setting adjustable on its own.
- **Gamepad that works:** Xbox-style button prompts that appear only when something can be
  used, a Classic or Modern button layout, look acceleration, and full menu and journal
  control.
- **Modern displays:** correct menus and text on widescreen, a steady 60 fps with vsync, and
  the same mouse speed at every resolution.
- **Story first:** cutscenes can be skipped, but only after you ask twice, so nobody skips by
  accident.
- **Notes and hints:** a short on-screen reminder when a new hint or note arrives, with the
  button that opens it.
- **Chinese, Japanese and Korean text:** proper line breaking and fonts, used by the separate
  Traditional Chinese translation mod.

Everything new can be switched off. Under **Options > Enhanced**, the *Original* preset gives
you the game as it shipped.


Play it (Windows)
-----------------

AMFP Enhanced is installed next to the original game and never replaces any of its files. Saves,
settings and the Steam launcher settings are shared with the original game.

It is a 64-bit game. Everything it adds stays in its own `amfp_enhanced` folder, apart from one
small launcher, `aamfp_enhanced.exe`, at the top of the game folder: Steam and the shortcuts
start that, and it starts the game from `amfp_enhanced\bin`.

1. Build or download AMFP Enhanced (see *Build it* below).
2. Install it into your game folder:

       pixi run install-enhanced --game "D:\SteamLibrary\steamapps\common\Machine for Pigs"

3. To start it from Steam, open the game's **Properties > Launch Options** and paste the line
   the installer prints, for example:

       "D:\SteamLibrary\steamapps\common\Machine for Pigs\aamfp_enhanced.exe" %command%

To remove it, run the same install command with `--uninstall`. Only the files it added are
removed.


Play it (macOS, Apple Silicon)
------------------------------

The Mac version on Steam is a 32-bit app that current macOS cannot run, but Steam still
downloads its game files; AMFP Enhanced runs on those. Build it (`pixi run bundle-macos`), then:

    pixi run install-enhanced --game "$HOME/Library/Application Support/Steam/steamapps/common/Machine for Pigs"

This adds `AMFP Enhanced.app` to the game folder; open it from there (or paste the printed line
into Steam's Launch Options). `--uninstall` removes it again.


Platform status
---------------

| Platform | Status |
|---|---|
| Windows (64-bit) | Playable. Tested in game: menus and gamepad, scripts, character animations, and physics against the original 32-bit game. |
| Linux (x86-64) | Runs: reaches the first map with graphics and sound. Gameplay testing in progress; no installer yet. |
| macOS (Apple Silicon) | Runs natively with the Steam game files at full Retina resolution. Tested in game: menus, the first maps, mouse, trackpad and gamepad prompts. Full playthrough still to come. |

**Physics:** the original game used a 32-bit build of the Newton physics engine; this build
compiles Newton from source for 64-bit. Pushed the same way in the same scene, doors and levers
swing, settle and come to rest the same (within 7 mm and half a degree); a tumbling chair
follows the same path until its first bounce, where tiny rounding differences send it a
different way.

**Character animations (FBX):** the game keeps most character animations in `.FBX` files,
which the original exe read with Autodesk's closed-source FBX SDK. This build reads them with
the open-source [ufbx](https://github.com/ufbx/ufbx) library instead, on every platform. Checked
against the animation files the original loader produced, all 147 comparable animations have
the same bones, keys and timing, and their poses agree to within 0.6 degrees and 2 mm.


Build it
--------

Every platform uses [pixi](https://pixi.sh) for its tools and libraries, so one command builds:

    pixi run build

What that does depends on the platform:

- **Linux and macOS:** CMake with the `linux` or `macos` preset from `CMakePresets.json`.
  The compiler, CMake, Ninja, Rust and all libraries come from conda-forge, so nothing needs
  to be installed system-wide. DevIL is downloaded and built from source automatically.
- **Windows:** CMake with the `windows` preset: Visual Studio 2026 (it needs the Build Tools or
  any edition with C++), 64-bit, libraries from conda-forge. The game, the launcher and the
  DLLs the game needs end up in `build\windows\Game\src\Release`.

Compilers: GCC on Linux, Clang on macOS, MSVC on Windows.

You can also use the presets directly, or open the folder in an IDE that reads CMake presets
(VS Code, CLion, Visual Studio):

    cmake --preset linux
    cmake --build --preset linux
    ctest --preset linux

Every push is built and tested on GitHub Actions: Linux, Windows 64-bit, and macOS on Apple
Silicon.


Test and develop
----------------

    pixi run test-cpp      # C++ unit tests (pure logic behind the new features)
    pixi run test-rust     # Rust text library
    pixi run test-py       # Python tools and installers

New logic lives in small headers that are tested on their own (`tests/cpp`), so most changes
can be checked without starting the game.

For changes you need to see in the game, the dev runner starts a sandboxed copy, drives it,
and saves screenshots:

    pixi run dev --skip-story                          # straight to the point you can move
    pixi run dev --tour tools/dev/tours/menus.tour     # scripted gamepad walk through the menus

A tour is a short step file (press a button, wait for a game state, take a screenshot). It
runs the same way every time and ends with one contact sheet in `_tour/<name>/`. Dev runs use
a virtual gamepad, so they work whether or not a controller is connected. Details are in
`tools/dev/tour.py`.

The dev runner works the same on Linux (including WSL). Keep a copy of the game on the Linux
disk at `~/amfp_game`: reading it through a Windows drive makes startup take minutes.

To check the FBX reader against the original loader's output, start a dev run (`--menu --keep`)
and run `pixi run python tools/dev/fbx_oracle.py`. It compares every animation that has an
original `.anm` file and writes a per-file report to `_tour/fbx_oracle.txt`.


How the repository is laid out
------------------------------

| Path | What it is |
|---|---|
| `Game/src/game` | The game (Lux). New features are marked `AMFP-2026`. |
| `HPL2/core` | The HPL2 engine. |
| `HPL2/dependencies` | Newton physics, AngelScript and OALWrapper, built from source. |
| `crates/` | Rust text library (CJK line breaking and text decoding). |
| `overlay/` | The Enhanced UI text (English). Translations live in their own mods. |
| `tools/` | Build scripts, installer, dev runner and tours. |
| `tests/` | C++, Python and build tests. |
| `PLAN.md` | Design decisions and the work log. |


Credits and licence
-------------------

- *Amnesia: A Machine for Pigs* by The Chinese Room, published by Frictional Games, who
  released the source under the GPL v3.
- Linux and modern compiler fixes merged from
  [shamazmazum/AmnesiaAMachineForPigs](https://github.com/shamazmazum/AmnesiaAMachineForPigs),
  which builds on buzer2020's work finding the matching Newton sources.
- DevIL (LGPL 2.1) and ufbx (MIT / public domain) are built from their official sources.

All code here is under the GPL v3; see `LICENSE`. This is a fan project, not affiliated with
or endorsed by Frictional Games or The Chinese Room.
