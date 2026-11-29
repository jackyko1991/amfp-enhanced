AMFP Enhanced
=============

A modernised build of *Amnesia: A Machine for Pigs* that keeps the story exactly as it was
and makes the game more comfortable to play today.

You need your own copy of the game (Steam or GOG). This repository holds source code only:
no game files, art, sound or text from the game.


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

The Enhanced exe is installed next to the original one and never replaces it. Saves, settings
and the Steam launcher settings are shared with the original game.

1. Build or download `aamfp_enhanced.exe` (see *Build it* below).
2. Install it into your game folder:

       pixi run install-enhanced --game "D:\SteamLibrary\steamapps\common\Machine for Pigs"

3. To start it from Steam, open the game's **Properties > Launch Options** and paste the line
   the installer prints, for example:

       "D:\SteamLibrary\steamapps\common\Machine for Pigs\aamfp_enhanced.exe" %command%

To remove it, run the same install command with `--uninstall`. Only the files it added are
removed.


Platform status
---------------

| Platform | Status |
|---|---|
| Windows (32-bit) | Playable. This is the build in use today. |
| Linux (x86-64) | Runs: reaches the first map with graphics and sound. Gameplay testing in progress; no installer yet. |
| macOS (Apple Silicon) | Planned, after Linux. |
| Windows (64-bit) | Builds and passes the unit tests; in-game testing next. It replaces the 32-bit build once it passes the same checks. |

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
- **Windows:** `pixi run build` still makes the 32-bit exe with Visual Studio 2019 (MSVC v142,
  through `tools\build_msvc.cmd`). The 64-bit build uses the `windows` CMake preset with
  Visual Studio 2026 and conda-forge libraries: `pixi run build-x64` and `pixi run test-cpp-x64`.
  Once it is tested in game it becomes the only Windows build.

Compilers: GCC on Linux, Clang on macOS, MSVC on Windows.

You can also use the presets directly, or open the folder in an IDE that reads CMake presets
(VS Code, CLion, Visual Studio):

    cmake --preset linux
    cmake --build --preset linux
    ctest --preset linux

Every push is built and tested on GitHub Actions: Linux, Windows 64-bit, and macOS on Apple
Silicon (still experimental, so its result does not fail the run).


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
