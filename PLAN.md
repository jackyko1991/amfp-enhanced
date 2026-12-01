# AMFP-2026 — plan

A modernised fork of *Amnesia: A Machine for Pigs* (GPL v3 source from Frictional Games).
Goals: **less motion sickness, on-screen control hints, optional objective guidance, quick
access to hints and notes, native CJK text, faster startup with skip**. It runs on the player's
own Steam assets and never ships game assets.

Status (2026-11-29): **feasible, already built and booted.** A modified exe compiled on this
machine reached the main menu using the Steam assets.

---

## 1. Verdict

| Question | Answer |
|---|---|
| Builds on this PC? | **Yes.** VS2019 (MSVC 14.29, v142) + Win10 SDK 19041. A full rebuild takes about 2 min, and 6 small source fixes were needed (§3). |
| Runs with Steam assets? | **Yes.** Smoke test: engine init, shaders, sound and script functions all loaded and the game reached "Game Running" with the main-menu cursor. A sandbox save folder was used, so real saves were not touched. |
| Steam needed? | **No.** The source has no Steamworks code. Steam also ships `aamfp_NoSteam.exe`. Steam overlay and achievements will not work in our exe. |
| Architecture | **32-bit only.** `dependencies.zip` has Windows libs only under `lib/win32`, the shipped DLLs are x86, and the Steam `aamfp.exe` is PE 0x14c. Our exe is x86 as well. A 64-bit port is possible later (see Amnesia64) but is not needed. |
| Base on a community fork? | **No, stay on upstream** and borrow patches selectively. See below. |

Community forks checked (all GPL-3.0, so compatible):

- [atsb/NakedMachineForPigs](https://github.com/atsb/NakedMachineForPigs): AMFP, last push 2025-04. Modern dependencies and FBX 2020. However, Newton is replaced with a "customised 2.31", which risks changing the physics feel. Its Windows build is "manual effort". Useful as a reference for fixes.
- [shamazmazum/AmnesiaAMachineForPigs](https://github.com/shamazmazum/AmnesiaAMachineForPigs): Linux/BSD only.
- [buzer2020/Amnesia64](https://github.com/buzer2020/Amnesia64): TDD, 64-bit, VS2019, SDL 2.0.12. Inactive since 2021. Reference if we ever go 64-bit.
- [OSS-Cosmic/AmnesiaTheDarkDescent](https://github.com/OSS-Cosmic/AmnesiaTheDarkDescent): TDD, active (2026-11), renderer rewrite. Too divergent for AMFP.

## 2. Repo layout

```
D:\Projects\Game_Mods\AMFP-2026        (clone of FrictionalGames/AmnesiaAMachineForPigs)
  origin   = upstream (read-only; later rename to `upstream` and add our own `origin`)
  master   = pristine upstream
  amfp2026/msvc-build   <- current branch: build fixes + 16:9 GUI fix + modern-display quick fixes (committed locally)
  amfp2026/<feature>    <- one branch per feature, merged into amfp2026/main
  tools/build_msvc.cmd  reproducible build (tested)
  poc/rust-ffi/         Rust staticlib to 32-bit C++ proof of concept (works)
  rust/                 (planned) cargo workspace: amfp_core + amfp_py
  data/objectives/      (planned) per-map objective files we author
  overlay/amfp2026/     (planned) our cfg/lang/gui files, installed next to the exe
```
The following are git-ignored: `HPL2/dependencies/` (unpacked zip), `HPL2/lib/`, `Game/redist/`, `_stage/`, and `Intermediate/`.

### Umbrella + submodules (maintainer decision, 2026-11-29)
AMFP-2026 is the **umbrella** repo and produces one combined release: the exe, the 繁中 translation and comfort presets. Each component still ships on its own.

```
AMFP-2026/                         public, GPL v3
├── crates/hpl-cjk-text  (or a separate tiny repo)   shared Rust: UTF-8 + CJK line breaking (避頭尾)
│                                                     used natively by the exe AND via PyO3 by the TC build
├── mods/tc/            → submodule: amfp-traditional-chinese (public tooling)
│   └── translation/    → nested submodule: amfp-tc-text (PRIVATE translation text)
└── dist/               combined release zip
```
- **TC keeps working on the stock exe.** It gets two build targets:
  - `stock`: the current output, with `[uNNNN]` escapes, break-space hack and superset fonts;
  - `2026`: plain UTF-8 with natural spaces, relying on the fork's native CJK.
- **Translation text stays private** (maintainer decision). Tooling and the fork are fully open. Outsiders get the built text only inside release zips, and invited contributors get submodule access. A public clone of the umbrella builds everything except the TC text; the TC step falls back to English or skips with a clear message.
- **No dependency loop.** The shared CJK crate depends on neither repo. TC consumes it as a PyO3 wheel and the exe links it statically.
- Submodules are pinned to commits, so every AMFP-2026 release records the exact TC version it ships.
- Set up after both repos have their first commits and remotes; until then they stay separate local repos.

## 3. Build approach

Run `tools\build_msvc.cmd`. It calls MSBuild on the VS2010 projects with `PlatformToolset=v142`. The upstream CMake files cover only Linux and macOS.

Fixes applied on `amfp2026/msvc-build`:
1. FBX SDK 2012 is unobtainable, so the FBX loader is compiled out behind `HPL_NO_FBX` (`MeshLoaderFBX.cpp`, `LowLevelResourcesSDL.cpp`), and `fbxsdk-*.lib` is dropped from `Lux.vcxproj`. The game's assets do not use FBX.
2. `const` comparators for modern STL: `Renderer.h/.cpp` (`cRendererNodeSortFunc`), `GuiSet.h/.cpp`, and `InputTypes.h` (`cGamepadInputData::operator==`).
3. `LowLevelInputSDL.cpp`: include `<windows.h>` before SDL 2.0.3's `begin_code.h` `pack(4)`, which avoids the C2338 error.
4. `Lux.rc`: replace `afxres.h` with `winres.h` (MFC is not installed).
5. The prebuilt `angelscript.lib` is VS2010 (`_MSC_VER 1600`), so it is rebuilt from the bundled 2.24.1 source.

Follow-ups: move to CMake with presets (Windows branch plus corrosion for Rust), add a GitHub Actions `windows-2022` build, and remove the VS2019 hard path.

## 4. How players install it (side by side, nothing overwritten)

```
<Steam>\Machine for Pigs\
  aamfp.exe, aamfp_NoSteam.exe, Launcher.exe   (untouched)
  aamfp_2026.exe                               (ours)
  amfp2026\main_init.cfg, game.cfg, resources.cfg, lang\, gui\, objectives\
```
- **The exe hard-codes `config/main_init.cfg`** (`LuxBase.cpp:690`, no command-line option). Our exe will read `amfp2026/main_init.cfg` instead. That file points to our `game.cfg` and to our `resources.cfg`, which lists `/amfp2026/override` **first**. `cFileSearcher` keeps the first path it registers (`FileSearcher.cpp:90-99`), so our files win without editing the install. **Verified in game (2026-11-29):** the exe picks `amfp2026/main_init.cfg` when present (`LuxInitConfigPath.h`, unit-tested) and otherwise falls back to `config/main_init.cfg`. In `_stage`, a marker in `amfp2026/lang/base_english.lang` showed on the gamma screen, and `amfp2026/override/welcome_bg05.jpg` replaced the stock background. `amfp2026/game.cfg` loaded cleanly. Caveat: that test used a filename-only lookup. Lookups that include a path (`GetFilePath` with dirs) choose by directory match, so mirror the stock sub-folder names inside `override/` when overriding those.
- Use a separate `MainSaveFolder` (e.g. `Pig2026`) at first, so a crash or new save fields can't corrupt vanilla saves. Offer save import later.
- Runtime needs: the stock DLLs already in the folder, plus the VC++ 2015–2022 **x86** redistributable (most PCs have it, and this one does).
- Steam: players can set the launch option to `aamfp_2026.exe` (`"…\aamfp_2026.exe" %command%`) or use a shortcut.
- Package: a zip containing exe + `amfp2026\` + `LICENSE` + source link, with an optional tiny installer script. Uninstall means deleting those two items.

## 5. Feature map: where in the source, and what works without a rebuild

### (a) Motion sickness ("ship sickness")

| Cause | Source | Config only? |
|---|---|---|
| Head bob | `LuxMoveState_Normal.cpp:107-109` reads `Player_Movement_Normal/*BobMax`. `UpdateHeadBob` is at `:576`, which applies the bob at `:673-674`. Ground bounce: `:122` | Yes (game.cfg) |
| FOV (vertical, 70° ≈ 102° horizontal at 16:9) | `LuxPlayer.cpp:73-75`, plus the multiplier at `:360/:552/:1295` | Yes (game.cfg) |
| Mouse smoothing lag | `LuxInputHandler.cpp:331` (`MaxSmoothMousePos`), user toggle at `:383` | **Yes, Documents only:** `user_settings.cfg` `SmoothMouse="false"` |
| Infection sway | `LuxPlayerHelpers.cpp:539, 565-660` | Yes (`StartSwayMinInfection`) |
| Infection waves and hit zoom | `LuxPlayerHelpers.cpp:1392-1403, 1517-1551` | Yes (`InfectionWaveAlphaMul`, `HitZoom*`) |
| Image trail / radial blur / infection shader | Post effects | **Yes, Documents only:** `main_settings.cfg` `PostEffectImageTrail/RadialBlur/Infection="false"` |
| Scripted roll, FOV and shake in maps (134 image trail, 72 shake, 54 roll, 31 FOV and 27 radial-blur calls across `.hps`) | `LuxScriptHandler.cpp:1208` ImageTrail, `:1222` RadialBlur, `:1565` ScreenShake, `:1759` FOVMul, `:1769` Roll | **No.** Needs the exe: one comfort multiplier at these 5 choke points |
| Collapse roll (35°) | `LuxPlayerHelpers.cpp:462-466` | Partly (`RollCollapseSpeed`) |
| Dead config: `MaxCameraSmoothAngles` is read nowhere | n/a | n/a |

Options-menu toggle or slider: add a "Comfort" block to `cLuxMainMenu_Options::AddGameOptions` (`LuxMainMenu_Options.cpp:283`). The pattern to copy is the crosshair checkbox at `:320`. Save and apply in `ApplyChanges` at `:1362`.

### (b) Bottom-right context controls HUD

- Draw it in `cLuxPlayer::DrawHud` (`LuxPlayer.cpp:1171`), next to the crosshair and focus text.
- Inputs: `GetCurrentState()` (`LuxPlayer.h:117`, states `LuxTypes.h:292-303`: grab, push, swing door, lever, wheel, slide, ladder, use item), `GetEntityInFocus()` (`:251`), `GetFocusCrosshair()` per entity (`LuxEntity.h:179`), and the lantern/crouch state.
- Key names: `cLuxInputHandler::GetInputName` (`LuxInputHandler.cpp:562`). Gamepad glyphs: reuse `cLuxHintHandler::ParseStringForGamepadIcons` (`LuxHintHandler.cpp:319`, `$GamepadButton.X$` syntax, `LuxHelpFuncs.cpp:345-385`).
- Config only? **No.** The stock game only shows tutorial hint pop-ups (`GiveHint`), and only 3 exist.

### (c) Objective guidance (toggle)

- How progress is tracked: AMFP **never uses quests** (`AddQuest`: 0 calls). Instead there are **50 `AddHint` journal entries** (`LuxJournal.cpp:791`, stored in `mvHints`, `GetHint/GetHintNum` `LuxJournal.h:209-210`) plus 667 `SetLocalVarInt` / 8 `SetGlobalVarInt` script flags (`cLuxMap::GetVar` `LuxMap.cpp:1087`).
- The **current-objective text** comes from the newest hint, with an optional override from our data. This works with no data at all.
- **Direction arrow or marker:** add a per-map file we author, `amfp2026/objectives/<map>.toml`. Rules look like `when var X == n / hint H present → text key, target = entity "door_cellar" | area | xyz`. Resolve targets with `cLuxMap::GetEntityByName` (`LuxMap.h:114`). Use player position from `GetCharacterBody()` (`LuxPlayer.h:133`) and yaw from `GetCamera()` (`:132`). Draw a compass arrow at the screen edge in `DrawHud`. Add an option to turn it off.
- Config or script only? **Partly.** Editing `.hps` could add more `AddHint` calls, but that means editing the install. Use our override folder instead (§4).

### (d) Shortcut to the latest hint or note: **already in the engine**

- **M** (`QuestLog` action) opens the latest hint (`LuxInputHandler.cpp:1078-1090`, `OpenLatestHint` `LuxJournal.cpp:1023`).
- **N** (`RecentText`) reopens the last read note, hint or diary (`:1092-1097`, `OpenLastReadText` `LuxJournal.cpp:1081`).
- **X** toggles the crosshair.
- These bindings are in `config/default_user_keys_sdl2.cfg`. Players simply don't know they exist. Fix: show them in the HUD (b), and add a gamepad binding for `RecentText`. Config only? **Yes** for the binding, via `user_keys.cfg` in Documents.

### (e) Native CJK

- **Root cause found:** the `.lang` loader decodes **only 2-byte UTF-8** (`LanguageFile.cpp:223-233`). 3-byte CJK is mangled, which is why the translation needs `[uNNNN]` (handled at `:203`). Fix: a full UTF-8 decoder (3 and 4 bytes; BMP fits Windows' 16-bit `wchar_t`).
- **Line breaking:** `iFontData::GetWordWrapRows` (`FontData.cpp:212`) breaks only at `' '` and `'\n'`. It is used by 18 game call sites plus `GuiSet.cpp:2526` and `WidgetLabel.cpp:132`. Fix: get break opportunities from UAX #14 plus 避頭尾 (no line may start with 、。，」』）！？ etc., and none may end with 「『（). This would let the translation drop its space-insertion hack.
- Config only? **No.** It needs the exe. The current `[uNNNN]` plus spaces workaround keeps working with the stock exe.

## 6. Startup & skipping

**Today:** the pre-menu shows 2 logos of 2 s each, plus a welcome and gamma screen on first start only (`config/pre_menu.cfg`). ESC or UI-Primary fast-fades a section (`LuxInputHandler.cpp:1425-1438` → `LuxPreMenu.cpp:487-491`) unless `AllowSkipping=false`.

Phase 1, config only:
- `main_settings.cfg` (Documents) `ShowPreMenu="false"` skips the whole pre-menu (`LuxBase.cpp:932`). It is safe after the first run.
- Launch `aamfp.exe` (or ours) directly, not `Launcher.exe`. The launcher is the quality chooser, using the Steam launch option or a shortcut.
- Keep `ForceCacheLoadingAndSkipSaving="true"` (default, `LuxConfigHandler.cpp:73`), which uses shipped map caches. `SleepWhenOutOfFocus="false"` helps alt-tab during loads.

Phase 2, exe:
- **Profile first.** Wrap `cPlatform::GetApplicationTime()` timers (or the existing macros, `LowLevelSystem.h:33`) around `cLuxBase::InitEngine` (`LuxBase.cpp:1101`), `InitGame` (`:1225`), `LoadLanguage` (`:1506`), `cResources::LoadResourceDirsFile` (`Resources.cpp:460`; it scans every asset folder recursively, a likely hotspot), GLSL program compile, `cLuxMapHandler::LoadMap` (`LuxMapHandler.cpp:420`) and the menu background map. Log the timings to `hpl.log`.
- Candidate speedups:
  - cache the directory scan (file index keyed by folder mtimes);
  - load textures and sounds asynchronously on a worker thread (DevIL decode off the main thread);
  - link compiled GL programs with `glGetProgramBinary` caching;
  - offer a lighter main-menu background option;
  - drop the launcher entirely by putting quality presets in the options menu.
- **Consistent skip key, ESC / gamepad B:**

| What | Skippable today? | Where | Proposal |
|---|---|---|---|
| Logos | Yes (fast fade) | `LuxPreMenu.cpp:487` | Skip instantly; mark the welcome screen skippable after the first view |
| Loading-screen text wait | Partly: ESC zeroes the extra time, but the fade remains | `LuxLoadScreenHandler.cpp:285-290`, `:200` extra time, `:391` fade | Also shorten the fade on skip |
| Credits | Only in the text roll or "The End", after 3 s | `LuxCredits.cpp:261-268` | Allow at any time with a hold |
| Scripted cutscenes and fades (player inactive) | **No.** ESC opens the pause menu, gameplay input returns early | `LuxInputHandler.cpp:984-986`, `:1062` | **Hold ESC/B for 1.5 s to fast-forward** (run extra fixed engine steps, ×4–8, so scripts and timers stay consistent) with an on-screen "Hold to skip" ring. A tap still pauses |
| Voice flashbacks | No | `cLuxEffect_PlayVoice` (`LuxEffectHandler.h:425`) | Same hold-to-fast-forward. Subtitles still logged to the journal |

## 7. Rust strategy

**Why:** agents and humans get `cargo test`, clippy, strong types and fast feedback on pure logic without launching the game.

**Toolchain proven:** rustc 1.98.1 with target `i686-pc-windows-msvc` (added). `poc/rust-ffi/build_poc.cmd` runs cargo test, builds a staticlib, links it into a 32-bit `cl` program and prints `abi=1 sizeof(void*)=4 -> hello from Rust: 6 chars, 3 CJK`.

**Integration pattern:**
- One crate, `amfp_core` (`staticlib` + `rlib`), exposes `extern "C"` functions. The header is generated by **cbindgen** and committed. cxx is not needed, because the boundary is small and C-shaped.
- Linking: now, a custom MSBuild/cargo pre-build step; once CMake exists, **corrosion**. Link with `ws2_32 userenv ntdll bcrypt advapi32`.
- **No panic crosses FFI:** every export body is wrapped in `catch_unwind` and returns an error code or NULL. Release profile: `panic = "unwind"`.
- **Strings:** input is a borrowed `ptr + len` UTF-8 (or UTF-16 for `tWString`) that Rust never keeps. Output is either caller-provided buffers (preferred for per-frame calls, so nothing is allocated) or Rust-allocated memory that is freed **only** by `amfp_string_free`. Opaque handles are created and destroyed in pairs (`amfp_objectives_load` / `_free`).
- No Rust code touches engine objects. C++ passes plain structs (player pos/yaw, state enum, focus type, var lookups via callback).

**Split (rough share of new code: Rust 55–65 %, C++ 35–45 %)**

| Rust (pure, unit-tested) | C++ glue (thin) |
|---|---|
| UTF-8 decode + UAX #14 / 避頭尾 line breaking (`unicode-linebreak` crate, Apache-2.0) | Call sites in `LanguageFile.cpp`, `FontData.cpp` |
| Objective data parsing (TOML), rule evaluation, current-objective resolution, bearing and distance math | Feeding vars, entity positions and camera; drawing the arrow |
| Context-controls logic: (state, focus, holding, lantern) → action list | HUD drawing, key names, glyphs |
| Comfort presets, settings parse/validate, effect multipliers | Options widgets, applying values to the engine |
| Skip and fast-forward state machine (hold timing) | Input polling, engine step loop |

**Rust or C++? (maintainer rule, 2026-11-29; supersedes the 55–65 % estimate above).** Rust only when the logic is algorithmically complex, needs many unit tests, or is shared with the Python tooling: CJK decoding and line breaking (done), objective-data parsing and bearing maths. Everything short and close to engine state stays C++: the comfort multipliers and presets, the context-controls HUD (a switch over `GetCurrentState()` / `GetEntityInFocus()`), and the hold-to-skip timer. FFI glue must never outweigh the logic it wraps.

**Design rules (maintainer review, 2026-11-29):**
- **BMP only.** `tWString` is 16-bit `wchar_t` and BMFont lookups are per code unit. The decoder maps code points above U+FFFF (4-byte UTF-8, e.g. CJK Extension B) to U+FFFD and reports a warning, never a surrogate pair. Line breaking therefore can never split a pair. The TC build fails validation on such characters.
- **Fixed-width FFI types.** The same workspace builds i686 (game) and x86_64 (PyO3). Every exported struct field and parameter uses `u8/u16/u32/i32` (and pointers). No `usize`/`isize`/`bool` in `#[repr(C)]` structs; lengths cross the ABI as `u32`. A layout test asserts `size_of`/`align_of` for each exported struct.
- **No text in binaries.** All new UI strings (comfort menu, HUD, objectives) live in external `amfp2026/lang/*.lang`. Never `include_str!` or hard-code translation text in the exe or crates. This keeps the GPL code and the private translation a clean aggregate.

**Risks:** debugging across the boundary (keep the boundary tiny, mixed PDBs work in VS); build complexity (one script, later CMake + corrosion); i686 is Tier 1 and fine; crate licences (allow MIT/Apache/BSD/Zlib, check with `cargo-deny`; all compatible with GPL-3.0).

### Python bridges

1. **PyO3 bindings (`amfp_py` crate, built for 64-bit host Python) — adopt in Phase 2a.** The translation repo's `build.py` and validators then use the *same* line breaker and objective parser as the exe. pytest covers the bindings, and objective-file authoring tools reuse them.
2. **Dev-only debug/IPC bridge — adopt in Phase 2b.** A localhost TCP or named pipe, compiled in only with `AMFP_DEV` and enabled with `--dev-bridge`, and never in release builds. Commands: load map, teleport, show text entry, query player state and objective, toggle settings, screenshot. This turns `scripts/ingame/` (translation repo) from "patch main_init + generated .hps + log markers" into a scriptable test API.
3. **Embedding Python in the exe — not recommended.** It would need 32-bit CPython (an extra download of about 10–25 MB), GIL and frame-time latency, a crash in Python takes the game down, and it adds a large attack and support surface. Reconsider only for modding, never for shipped features.

## 8. Roadmap

**Phase 0 — base (done or next):** commit the build fixes, CI build, `amfp2026/main_init.cfg` override folder, separate save folder, staged-install script (the `_stage/` junction method used for the smoke test).

**Phase 1 — quick wins, config only (works with the stock exe too)**

| File | Setting | Stock | Recommended |
|---|---|---|---|
| Documents `user_settings.cfg` | `SmoothMouse` | true | **false** |
| Documents `main_settings.cfg` | `PostEffectImageTrail` / `RadialBlur` | true | **false** |
|  | `PostEffectInfection` | true | false (or keep, with waves reduced below) |
|  | `ShowPreMenu` | true | false |
| game.cfg `Player_Movement_Normal` | `WalkBobMax` / `CrouchBobMax` | 0.04 0.06 | **0.01 0.015** |
|  | `RunBobMax` | 0.04 0.06 | 0.015 0.02 |
|  | `GroundBounceSize` | 0.08 | 0.02 |
| game.cfg `Input` | `MaxSmoothMousePos` | 7 | 2 |
| game.cfg `Player_Infection` | `StartSwayMinInfection` | 15 | 101 (off) |
|  | `InfectionWaveAlphaMul` | 1 | 0.3 |
|  | `HitZoomInFOVMul` / `HitZoomInAspectMul` | 0.06 / 0.15 | 0.02 / 0.05 |
| game.cfg `Player_General` | `FOV` (vertical) | 70 | 70–75 (already wide; never use a non-native or stretched resolution) |
| Documents `user_keys.cfg` | `RecentText` Secondary | none | a gamepad button (e.g. D-pad) |

The Documents files are per-user and never touch the install. For `game.cfg`, we ship our own copy in `amfp2026/` for our exe. For stock-exe users, a backup-and-restore patcher like the translation installer would be needed.

**Phase 2 — exe features (each its own branch, tests first)**
- 2a: Rust core + CJK UTF-8/避頭尾 + PyO3 bindings (the translation repo benefits immediately). **Crate done (2026-11-29):** `crates/hpl-cjk-text` (C ABI, header `include/hpl_cjk_text.h`, linked and tested from 32-bit C++ in `tests/cpp/test_cjk_ffi.cpp`) and `crates/hpl-cjk-text-py` (module `hpl_cjk_text`). `tests/python/test_parity.py` shows byte-identical output to the TC tooling's `insert_break_spaces` over the full private translation corpus and 4,000 generated strings. **Engine wired (2026-11-29):** `.lang` text decodes through `LangTextDecode.h` (stock 2-byte path kept bit-for-bit when off), and `GetWordWrapRows` uses `WordWrap.h` with `hpl_cjk_break_allowed`. Both are unit-tested and controlled by main config `[Text] NativeCJK` (default true). Verified in `_stage`: raw UTF-8 Chinese renders and wraps with 避頭尾; with the toggle off it is garbled as in stock. Side effect: German's two 3-byte characters in `base_german.lang` now decode correctly. The pre-menu font (TC `font_default` superset) lacks some characters, a TC font-charset matter. **Next:** the TC `2026` target.
- 2b: Comfort menu (multipliers at the 5 script choke points, bob/FOV sliders, presets) + dev IPC bridge.
- 2c: Bottom-right controls HUD with key and gamepad glyphs and a toggle.
- 2d: Objective text + compass arrow from authored per-map data, with a toggle. Author the data map by map using the IPC bridge.
- 2e: Startup profiling and speedups, unified skip and hold-to-fast-forward.

### Scope decisions (maintainer review, 2026-11-29)

Some items take one or two table rows here but would mean engine-level refactoring. They are cut or deferred:

| Item | Decision | Reason | Do instead |
|---|---|---|---|
| P1 uncap 60 fps / render interpolation | **Deferred indefinitely** | Newton physics, camera smoothing, animation and script timers are all tied to the fixed 60 Hz step. Interpolation risks camera micro-jitter, clipping and stuck doors. | A stable 60 fps plus the mouse and motion-sickness fixes is smooth enough for a slow horror walker. |
| 2e async texture/sound loading | **Deferred until profiling shows it's needed** | Moving single-threaded 2010 OpenGL + DevIL decoding to worker threads breeds race conditions and random crashes. | Profile first. A cached directory scan is probably enough on an SSD. |
| 2d hand-written objective arrows for ~30 maps | **Cut to text first** | The code is easy, but matching 667 script vars and entity names per map is a huge content effort. | Show the latest hint text plus the shortcut-key prompts (zero data, solves most getting-lost). Add arrows later, only for the maps where players get lost. |
| 2e hold-to-fast-forward cutscenes (×4–8 steps) | **Last, optional** | Extra engine steps risk voice desync, missed triggers and the player stuck in a cutscene. | First do instant logo skip and shorter load-screen fades. |
| P3 4K UI scale, P8 shader/shadow changes | **Deferred** | Changing GuiSet virtual coordinates and GLSL shaders can knock menu layouts out of place. | Rely on P2 (DPI, done) and P7 (high-resolution fonts via the TC font tooling). Revisit only if text is unreadable at 4K. |

Kept: the dev IPC bridge (2b), which is high value for automated testing, and the umbrella with nested private submodules. Remember to commit and update the nested submodule pointers together.

## 9. Test strategy

- **Unit (Rust, `cargo test` + clippy, CI):** line breaker golden cases (避頭尾 tables, mixed Latin/CJK, `[br]`), UTF-8 edge cases, objective rule evaluation, bearing math, HUD action tables, skip timing. Property tests where cheap. **Python (pytest):** PyO3 parity with the translation repo's expectations.
- **C++ glue:** small, reviewed. Optional doctest harness for `LanguageFile` parsing.
- **In-game loop:** reuse the translation repo's `scripts/ingame/` (screenshot + `hpl.log` markers), then switch it to the IPC bridge. Keep a golden screenshot per feature: HUD per state, arrow, CJK wrap, comfort toggles.
- **Smoke per build:** boot to the menu in `_stage/` with a sandbox save folder, and check `hpl.log` for new errors.

## 10. Distribution (GPL v3)

Source is public (our fork repo, created when the user decides). We build the exe in CI and attach it to releases together with `LICENSE` and the matching commit. **No assets** are distributed: the exe runs from the player's Steam folder, and `amfp2026/` contains only our own cfg, lang, gui and objective files. Do not use Frictional trademarks or logos in branding, and state that the fork is unofficial.

## 11. Risks

| Risk | Mitigation |
|---|---|
| Behaviour drift vs. stock exe (Steam's build may differ from the 2020 source drop) | Playtest key maps; keep the same Newton/AngelScript; compare `hpl.log` |
| Save incompatibility as we add fields | Separate save folder; version our extra data in a separate file |
| Old deps (SDL 2.0.3, 2013-era libs) | Fine for now; upgrade SDL2 (drop-in DLL) later if gamepad issues appear |
| Objective data authoring effort (~30 maps) | Text fallback from hints works with zero data; author the arrows progressively |
| Fast-forward breaking scripted sequences | Opt-in, hold-only, test per cutscene; fall back to "skip disabled" per map |
| Anti-virus flags on an unsigned exe | Reproducible CI builds, checksums, optional signing |
| Rust/C++ boundary bugs | Tiny C ABI, `catch_unwind`, fuzz the parsers |

## Modern displays (audit 2026-11-29)

Ranked by player impact. Most items are small, isolated changes.

| # | Problem | Evidence | Fix |
|---|---|---|---|
| P1 | 60 fps hard cap (one render per 60 Hz logic tick, no interpolation) | `EngineInitVars.h:40`, `Engine.cpp:337,441,480` | cheap: configurable `mlUpdateRate` + time-based smoothing (`game.cfg` MaxSmoothMousePos etc. are per tick); proper: render every loop with interpolation |
| P2 | Not DPI-aware: blurry or oversized window at 125–200% scaling | no manifest; SDL 2.0.3 has no hint | PerMonitorV2 manifest or `SetProcessDpiAwarenessContext` before `SDL_Init` |
| P3 | Main menu / options sized in screen pixels, tiny at 4K; no UI scale | `LuxMainMenu.cpp:101`, `LuxMainMenu_Options.cpp:104` | virtual size for MainMenu set + `UIScale` option (also for HUD) |
| P4 | Mouse sensitivity depends on resolution; small moves rounded away | `LuxInputHandler.cpp:1229-1231` | divide by a fixed reference height, keep floats |
| P5 | Exe not large-address-aware (2 GB limit; 4K targets ≈ 0.5 GB) | `Lux.vcxproj` link section | `<LargeAddressAware>true</LargeAddressAware>` |
| P6 | Hor+ FOV fixed at 70° vertical; 32:9 ≈ 136° horizontal | `Math.cpp:2936`, `game.cfg` FOV | FOV option, cap horizontal FOV on super-wide |
| P7 | 24–48 px bitmap fonts upscaled ~2.3× at 4K | `SDLFontData.cpp:93-162` | regenerate fonts at 2–3× (drop-in; TC font tooling can do it) |
| P8 | Bloom / SSAO blur fixed in texels; radial blur scales with width; shadows max 1024² | `PostEffect_Bloom.cpp:148`, `deferred_ssao_blur_frag.glsl:42`, `PostEffect_RadialBlur.cpp:137` | scale by screen height; 2048 shadow tier; half-res SSAO above 1440p |
| P9 | Refresh rate hard-coded to 1, never applied; adaptive vsync failure unchecked; gamma via desktop ramp | `PlatformSDL.cpp:124`, `LuxMainMenu_Options.cpp:1069` (`[i]`→`[j]` bug), `LowLevelGraphicsSDL.cpp:700,746` | store/apply refresh rate, vsync fallback, shader gamma |
| P10 | Pause dimmer covers only the 4:3 centre | `LuxMessageHandler.cpp:321` | use `mvHudVirtualStartPos/Size` |

Fine already: resolution list includes all monitor modes plus Fullscreen Desktop; pre-menu backgrounds pillarbox cleanly; full-screen overlays span the width.

Done (commit 68f43a7): P2 DPI manifest, P4 mouse scale (`[Input] FixMouseScale`), P5 large-address-aware, the P9 resolution-list bug and real refresh rate, and P10 the pause dimmer. Guarded by `pixi run test-cpp` and `pixi run test-build`. **Out of scope (maintainer, 2026-11-29): 4K and >60 Hz.** The maintainer's monitor is neither, so P1, P3, P7, P8 and applying refresh rates (rest of P9) are dropped unless a contributor with that hardware picks them up. P6 (FOV option) stays as a comfort item in 2b. The display track is done; back to the feature roadmap.

## Progress log (2026-11-29, end of session)

Done, committed locally on `amfp2026/msvc-build` (nothing pushed):
- Build, widescreen GUI fix, modern-display fixes, override folder, native CJK (crate + engine), scripted-motion setting, control-hints HUD (interact-only, keycaps / pad icons), working "last note" key, Xbox 360 defaults (hint D-pad ▶, note D-pad ◀, inventory Back), readable loading label, graphics batch (PCF shadows, 2048 tier, shader override dir, new-player defaults), side-by-side installer (`pixi run install-2026`), dev bridge + `pixi run dev`.
- TC repo: `2026` target, subtitle spacing fix (stock), pre-broken subtitles, fonts per the user's picks (menu/header GenRyuMin2 TW Heavy 85 %), OFL texts, fork UI strings drafted in the private translation repo (review pending).

Design rules (maintainer, 2026-11-29):
- Options tab "Enhanced" (增強版): preset box Original / Modern / Custom (LuxPresets.h). Default Modern; scripted camera effects Reduced under Modern and adjustable on their own; any single change shows Custom.
- Story first: the skip prompt is hidden during story scenes and appears only after the player presses Esc (keyboard) or B (gamepad).

Open:
- In-game HUD check from a save past the intro (the intro disables interaction).
- Same-spot A/B screenshots for the graphics batch (use the dev bridge `TeleportPlayer` / `StartPlayerLookAt`).
- Objective text (latest hint on screen), startup profiling and logo skip, FXAA via the shader override dir.
- English HUD/UI font: user marked Cinzel SemiBold, IM Fell DW Pica, Noto Serif as "maybe".
- GitHub repos, submodules and CI: waiting for the maintainer's OK.

### Gamepad pass (2026-11-29, later)
- Windows reads the pad in the SDL1 order (HPL2 GamepadSDL2.cpp remap); the game code used the
  SDL2 names, so right-stick look, bumpers, View, L3/R3 and the D-pad were broken for new profiles.
  Game code now takes the numeric branch on Windows (measured with the bridge's `axis` command).
- Layouts (Input tab): Classic (original buttons) and Modern (RT interact, LT lean, RB throw,
  View journal, L3 sprint toggle, Y latest hint, D-pad up lantern). Each profile gets Modern once
  on its first Enhanced start, keys backed up to user_keys.pre_enhanced.cfg.
- Look: acceleration (curve + full-tilt boost, preset Modern), vertical speed, dead zone.
- HUD: one label (Interact / 互動) for every focus; brief New hint / New note rows (Enhanced
  option, preset Modern), drawn above screen fades and the stock journal icon.
- Journal: LB / RB / B glyphs; the D-pad hint shortcut is a quick look (B back to the game).
- Dev: [Dev] VirtualGamepad (engine-side virtual pad), tours `menus.tour` / `hud.tour`,
  bridge `keys` and `axis`.

### 64-bit only (2026-11-29)
- The 32-bit VS2019 build is gone (Lux.vcxproj, _HPL2_2010.vcxproj, dependencies.zip,
  tools/build_msvc.cmd, run_cpp_tests.cmd). Windows builds with the `windows` CMake preset.
- Install layout: <game>/aamfp_enhanced.exe is a launcher importing only Windows; the 64-bit game
  and its DLLs live in <game>/amfp_enhanced/bin, apart from the original game's 32-bit DLLs of
  the same names. The game switches to the game folder when started from bin directly.
- Checked before dropping 32-bit: physics parity (tools/dev/physics_check.py), scripts, FBX,
  menu / HUD tours, launcher and install layout in a replica game folder.

### Guidance vs. the original mood (decision 2026-11-29)
- No map and no objective markers: the game ships no map art, and knowing exactly where you
  are works against its mood. Puzzle hint steps (new per-puzzle text) are also out for now.
- Objective reminder: when a hint is added, the HUD briefly shows its first line; holding View
  shows the current objective line, then it fades. Only the game's own hint text.
- Stuck nudge: after a few minutes without progress, one quiet line pointing to the journal
  hint (D-pad right).
- Both are Enhanced options, on under Modern, off under Original, each with its own switch.

### Guidance levels and clue colour (decision 2026-11-30, supersedes the two switches)
- One Enhanced combo, Guidance: Off (Original) / Light / Normal (Modern) / Full.
  - Light: the objective line (latest hint's title and first sentence) on new hints and on
    D-pad down / O.
  - Normal: also the stuck nudge. After 3 minutes without progress the objective comes back
    plain; after 6 minutes again, now with clue words coloured, until the player progresses.
    The colour is the second hint layer, so it only appears when someone is really stuck.
  - Full: clue words always coloured; nudge every 3 minutes.
- Clue words: a translatable list (AMFP2026/Keywords, "|" separated), puzzle objects and places
  only (winch, fuse box, candlestick, altar...). Words that appear everywhere (machine, steam,
  engine) are left out so the colour keeps its meaning. Bitmap fonts have no bold or italic, so
  colour (warm amber) is the emphasis. Drawn in hints, journal notes and the objective line.

### Comfort pass: anti motion sickness (design for review, 2026-11-30, not started)

**Principle.** Separate what makes the body sick (vestibular triggers) from what tells the story
(the fever, the injuries, the panic).
- Never break the player's spatial reference. Under Comfort: no camera roll (level horizon), no
  view or input lag, no sudden fast turns, and the centre 70 % of the screen stays sharp.
- Keep the feeling by other means. All audio stays (heartbeat, tinnitus, breathing). Where a visual
  distortion is clamped or removed, keep or substitute a peripheral-only cue (vignette, mild
  desaturation or tint) only if the engine already does it cleanly (to verify: the sepia/colour
  fade behind FadeSepiaColorTo, the screen fade overlay; no new shader unless it is cheap).
- Comfort by default (Modern preset); Original must stay 100 % vanilla.

**Scale on output, not on input.** Today ScriptedMotion scales the goal values inside six script
wrappers (LuxScriptHandler.cpp:1212, 1226, 1569, 1763, 1768, 1773). That misses effects the C++
code starts itself, bakes scaled values into save games, and does not react when the option
changes mid-effect. Instead, the effects keep the vanilla goal values, and the comfort values
are applied where each one reaches the camera or the post effect. The six wrappers then go back
to vanilla (otherwise the scale would apply twice).

#### Interception points (from the camera motion audit; line numbers as of 51791a4)
| # | What | Where | How (values from the schema below) |
|---|---|---|---|
| 1a | Screen shake | cLuxEffect_ShakeScreen, LuxEffectHandler.cpp:1003-1076 (scripts, and slime damage LuxArea_SlimeDamage.cpp:145) | amount x ShakeAmount where the offset reaches the camera; ShakeSmoothing low-passes the per-frame random jitter |
| 1b | Image trail (smear) | cLuxEffect_ImageTrail, LuxEffectHandler.cpp:1108-1157, incl. the infection floor :1136-1142 | value x ImageTrail when handed to the post effect |
| 1c | Radial blur | cLuxEffect_RadialBlur, LuxEffectHandler.cpp:613-672, incl. the infection floor :643-656 | size x RadialBlur; start distance raised to at least RadialBlurMinStart (0.7 keeps the centre 70 % sharp) |
| 1d | FOV and aspect animation | cLuxPlayer::FadeFOVMulTo / FadeAspectMulTo and their update, LuxPlayer.cpp:1088-1098, 1535-1556 | final multiplier = 1 + (m - 1) x FovAnim, clamped to [FovMulMin, FovMulMax] |
| 1e | Scripted roll | cLuxPlayer::FadeRollTo and its update, LuxPlayer.cpp:1100-1105, 1561-1572 | roll x Roll (0 under Comfort) |
| 1f | Covered by 1a-1e for free | voice flashbacks LuxPlayerHelpers.cpp:251-270; flashback areas :1176-1218; emotion flash LuxEffectHandler.cpp:444-484; infection hit zoom LuxPlayerHelpers.cpp:1738-1765; enemy-in-view blur pulse :1769-1796; melee charge LuxHandObject_Melee.cpp:227-269 | nothing extra; a tour checks each one |
| 2 | Hit head spin | LuxPlayer.cpp:683, 1688-1718 (mfHeadSpinDamageSpeed; about 46 deg in 0.2 s) | speed x HeadSpin, total angle capped at HeadSpinMaxDeg (6-8); hit sound and damage flash stay |
| 3 | Landing bounce, hurt bob | LuxMoveState_Normal.cpp:687-702 and :901-902 (fall damage x3.5); hurt panting LuxPlayerHelpers.cpp:1012-1053 | follow the walk bob multiplier (:612-613), with their own LandingBounce / HurtBob keys for tuning |
| 4 | Field of view | base mfFOV LuxPlayer.cpp:95-97; re-apply in Reset (:382) and on load (LuxSavedGameTypes.cpp:1567) | per-player vertical FOV (default 70, the vanilla value); under Comfort the animated multipliers are clamped (1d) |
| 5 | Lean tilt | roll LuxPlayerHelpers.cpp:2744-2755 (mfMaxRotation, 15 deg), LuxPlayer.cpp:1593-1607 | roll x LeanRoll; the 0.5 m sideways step is untouched |
| 6 | Forced camera turns (66 StartPlayerLookAt, 4 FadePlayerPitchTo, 31 MovePlayerHeadPos) | look-at LuxPlayerHelpers.cpp:1305-1339; pitch LuxPlayer.cpp:1107-1122, 1576-1589; head move :1493-1521 | kept; per-frame angular step capped by ForcedTurnMaxDegPerSec (45-60), head moves by ForcedHeadMoveMaxSpeed. First check the units of the script speed values |
| 7 | Rest frame (centre dot) | crosshair draw LuxPlayer.cpp:1197-1216; scripts hide it with ShowPlayerCrossHairIcons(false) (:1200, 14 calls) | CentreDot option: a small low-alpha dot drawn even while scripts hide the crosshair; never over the journal, menus or death screen |
| 8a | Infection look lag | LuxPlayerHelpers.cpp:565-658 (used at LuxPlayer.cpp:752, 766); max-infection mouse LuxInputHandler.cpp:844-859, 1458-1461 | InfectionLookLag false: raw input, no averaging (mouse and pad) |
| 8b | Lantern pendulum | LuxHandObject_LightSource.cpp:276-355 | swing velocity and max angle x LanternSway; the light follows the damped swing |
| 8c | Arms trailing on turns | LuxPlayerHands.cpp:48-49, 517-565 (13-sample average) | sample count = HandLagSamples |
| 8d | Death roll, collapse roll | LuxPlayerHelpers.cpp:2208-2211, 2357-2373; :459-466 (unused) | x Roll; the fade to black stays |

#### Config schema
- **Profile values** live in our own file, `amfp_enhanced/comfort.cfg` (source:
  overlay/amfp_enhanced/comfort.cfg; installed side by side; read at start, so tuning needs no
  recompile). Original is not in the file: it is the built-in identity, so no edit can make
  Original differ from vanilla.

  ```xml
  <Comfort>
    <!-- multipliers: 1 = vanilla, 0 = none -->
    <Profile Name="Reduced"
      HeadBob="0.3" LandingBounce="0.3" HurtBob="0.3"
      Roll="0.35" LeanRoll="0.35"
      ShakeAmount="0.35" ShakeSmoothing="0.5"
      ImageTrail="0.35" RadialBlur="0.35" RadialBlurMinStart="0.5"
      FovAnim="0.35" FovMulMin="0.85" FovMulMax="1.15"
      HeadSpin="0.35" HeadSpinMaxDeg="15"
      ForcedTurnMaxDegPerSec="120" ForcedHeadMoveMaxSpeed="2.0"
      InfectionLookLag="false" LanternSway="0.6" HandLagSamples="6" />
    <Profile Name="Comfort"
      HeadBob="0" LandingBounce="0" HurtBob="0"
      Roll="0" LeanRoll="0"
      ShakeAmount="0.15" ShakeSmoothing="1"
      ImageTrail="0" RadialBlur="0.25" RadialBlurMinStart="0.7"
      FovAnim="0.2" FovMulMin="0.95" FovMulMax="1.05"
      HeadSpin="0.15" HeadSpinMaxDeg="7"
      ForcedTurnMaxDegPerSec="50" ForcedHeadMoveMaxSpeed="1.0"
      InfectionLookLag="false" LanternSway="0.3" HandLagSamples="3" />
  </Comfort>
  ```

  Values are clamped on load (no negatives, multipliers at most 1, MinStart within 0..1). A
  missing key falls back to that profile's built-in value.
- **Per-player settings** (user_settings.cfg, Game section): `Comfort` = 0 Original / 1 Reduced /
  2 Comfort; `FieldOfView` = vertical degrees (default 70, range 60-90); `CentreDot` = bool.
- **Options, Enhanced tab:** one "Comfort" combo (Original / Reduced / Comfort) replaces the
  "Scripted camera effects" combo and the "Reduce head bob" checkbox; plus a "Field of view"
  slider and a "Centre dot" checkbox. Old profiles migrate: ScriptedMotion Full with
  ReduceHeadBob off -> Original; ScriptedMotion Off -> Comfort; anything else -> Reduced.
- **Presets:** Original -> Comfort Original, FOV 70, no dot. Modern -> Comfort, FOV 75, dot on (see Decisions). Reduced
  is today's Modern (ScriptedMotion Reduced plus head bob x0.3) and stays selectable.

#### Code shape and tests
- `LuxComfort.h` (pure, unit tested): the values struct, built-in profiles, clamping, and the
  helpers (scale, FOV clamp, angular step cap, spin angle cap). Tests: Original is exactly the
  identity; Comfort <= Reduced <= Original for every value; caps hold for big time steps; old
  settings migrate as above. Reading the XML is a thin layer on top.
- Player and effect classes ask one place for the current values (`gpBase->mpPlayer->GetComfort()`).
- In-game checks with tours: add camera roll, FOV and per-frame angular speed to the dev bridge
  `state` / `trace`. A comfort tour calls FadePlayerRollTo, StartScreenShake, FadeImageTrailTo,
  FadeRadialBlurTo, FadePlayerFOVMulTo, GivePlayerDamage (head spin), StartPlayerLookAt and
  leaning under each profile, and asserts: Original matches vanilla traces, Comfort has zero
  roll, FOV within bounds, angular speed under the cap.
- Physics and story timing are untouched; Original traces must match today's.

#### Decisions (user review, 2026-11-30)
1. **Comfort is the default.** The Modern preset uses Comfort (the user still feels sick with
   today's Reduced); the Comfort box keeps all three levels to choose from. Original stays vanilla.
2. **Forced turns are capped, then checked.** Record each kind (StartPlayerLookAt,
   FadePlayerPitchTo, MovePlayerHeadPos) with the dev bridge trace and screenshots, before and
   after the cap, on the maps that use them. A turn that ends too late for its scene (still turning
   when the script moves on) gets a short fade instead of the cap; note those turns in this file.
3. **Substitute cue: subtle edge darkening, plus a mild tint.** Where Comfort removes or clamps a
   distortion (roll, blur, smear, shake, FOV pulse, head spin), the removed amount drives a
   full-screen vignette drawn on the HUD set: our own radial gradient texture
   (overlay/amfp_enhanced/textures, generated, not a game asset), edges only, centre untouched,
   eased in and out over about 0.3 s, at most about 0.35 alpha. A slight desaturated or warm tint
   uses the existing sepia/colour fade if it reads well; otherwise darkening only. Audio is untouched.
4. **Field of view.** Comfort default 75 deg vertical (about 108 deg horizontal at 16:9; vanilla is
   70, about 102). A slightly wider view lowers the visual and vestibular mismatch; past about
   110 deg horizontal the edges stretch, which brings its own discomfort. Keep the vertical angle
   fixed and widen with the screen (Hor+), so ultrawide gains width, not zoom. Slider 60-90 deg
   vertical. Original and Reduced default to 70.
   Settings: Original preset FOV 70; Modern preset FOV 75 with Comfort and the centre dot on.

#### Built (2026-11-30)
- Done as designed, with one change: the tuning lives in an in-game **Comfort tab** (profile box,
  ten sliders, three checkboxes; any change shows Custom) and in user_settings.cfg [Comfort],
  instead of a separate comfort.cfg. Original stays the built-in identity.
- Checked with tools/dev/tours/comfort.tour and tools/dev/comfort_check.py (camera traces, Original
  vs Comfort): roll 35 deg -> 0, forced turn 76 -> 52.5 deg/s, hit jolt 42 -> 5.5 deg, zoom pulse
  37-69 -> 68-75 deg FOV, shake jitter 0.20 m -> under 0.01 m per frame.
- Still to watch in real play: scenes whose timing depends on a forced turn finishing (decision 2),
  lantern and arm feel, the edge darkening's strength in bright scenes, and that stock AMFP radial
  blur fades may not animate at all (a vanilla quirk, left as is).

### Loading and saves (built 2026-11-30)
- **Map caches:** the shipped .map_cache files are an older format (version 11) the open-source
  engine rejects, so every load rebuilt static geometry and physics. The engine now writes its own
  caches once to Documents/Amnesia/AMFP Enhanced/map_cache/ (never the game folder, never the save
  folder, where every folder is listed as a profile; about 1.2 GB
  when all maps are cached) and reuses them. Second visits: Cellar 15.9 -> 2.9 s, Factory 21.7 ->
  4.6 s. Physics identical to a rebuild (door, chair, lever traces).
- **Loading (42%)...** on map changes and save loads: engine counters for static objects and
  entities, learned per-map phase times (map_cache/load_times.cfg) for the rest.
- **Quick transitions** (Modern): fades 0.75 / 1 / 1 s instead of 1.5 / 3 / 2 s; once loaded,
  any key continues; waiting keeps the reading time of the loading text.
- **Preloading:** a low-priority thread reads the next maps' files (from ChangeMap calls and level
  doors) into the OS file cache while you play: our cache file, the map, and the model, material
  and texture folders it indexes (up to 1.5 GB). File reads only; stopped before every load.
- **Saves:** pause menu "Save game" (manual, never rotated); autosaves rotate among themselves
  (20, game.cfg MaxAutoSaves); Enhanced "Autosave": Off / Map change / every 5, 10, 15 min at a
  safe moment (Modern: 10 min).
- Each map change logs one timing line in hpl.log (tools/dev/tours/loading.tour).

### Done 2026-12-01
- Autosaves: any Enhanced level keeps the newest 5 (LuxAutoSavesToKeep, LuxAutoSave.h); Off keeps
  game.cfg MaxAutoSaves (20), so Original stays as shipped. Tooltip says so.
- Mac (Apple Silicon) builds, links and passes every unit test (pixi run build / test-cpp):
  - AngelScript: native ARM64 calls backported from 2.37.0 (as_callfunc_arm64.cpp, adapted to 2.24;
    _xcode.S on Apple, _gcc.S on Linux aarch64). Also fixed for ARM64: the member-pointer base
    offset (MULTI_BASE_OFFSET read the wrong half) and the virtual-method flag in its low bit.
    tests/cpp/test_script_calls.cpp drives the real engine with game-shaped signatures (9 floats,
    12 ints/bools past the registers, strings by ref and value, virtual methods, string add-on).
  - Newton: scalar maths off x86 (_SCALAR_ARITHMETIC_ONLY; the SIMD path is SSE only), _MAC_VER
    for its Mac code (pthreads, 64-bit alignment), dgAtomicAdd returns the old value as elsewhere.
  - DevIL: no optional system libraries (a stray /usr/local JasPer broke it), C++14.
  - OpenAL Soft from pixi, not Apple's deprecated framework (EFX reverb), set in the macos preset (searching frameworks last would pick XQuartz GL).
  - pixi run bundle-macos (tools/bundle_macos.py): libraries into Contents/Frameworks, ad hoc
    signed. Bundle id io.github.amfp-enhanced.game, name "AMFP Enhanced".
  - CI: the macOS job is required now and uploads AMFP-Enhanced-macOS-arm64.zip.

- Mac in game (2026-12-01): the Steam Mac depot has the same data layout as Windows (data at the
  game root, Frictional's 32-bit apps beside it). install_enhanced.py on macOS installs
  "<game>/AMFP Enhanced.app" (starts in its parent folder, Info.plist StartFolder) plus the usual
  amfp_enhanced/ files. With the Steam data it reaches "Game Running" (engine, shaders, sound and
  every script function registered). conda-forge's SDL2 is sdl2-compat and dlopens libSDL3 from
  its own folder, so bundle_macos.py bundles it too (the first launch aborted without it).

- Reduced head bob 0.3 -> 0.25 (2026-12-01, user): measured walking bob peak to peak Original
  13.7 cm, Reduced 3.4 cm (was 4.2), Comfort 0.1 cm; real walking is 4-5 cm. The comfort tour and
  comfort_check.py now cover Reduced too. (The older design sketch above still says 0.3.)

### Pending (next session)
- Mac play check: menus, a map load, gamepad, comfort, physics feel (scalar Newton), audio/EFX.
- Docs site (agent, branch docs-site), then Nexus page and the community announcement.
- Comfort pass, real play: forced-turn scene timing, lantern and arm feel, edge darkening strength.
- Nexus packaging, tagged GitHub release, Linux pad layout strings.
