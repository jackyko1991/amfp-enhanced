AMFP-2026
=========

A modernised fork of *Amnesia: A Machine for Pigs* (GPL v3 source from Frictional Games).
Goals: less motion sickness, on-screen control hints, optional objective guidance, quick
access to hints and notes, native CJK text, and faster startup with skip.

**This repo contains no game assets.** The exe runs on your own copy of the game, installed
side by side as `aamfp_2026.exe`; the original exe is never overwritten.

Building (Windows, 32-bit)
--------------------------
Requirements: Visual Studio 2019 (MSVC v142) and Windows 10 SDK 10.0.19041.

    tools\build_msvc.cmd

Output: `Game\redist\aamfp.exe`. The FBX loader is compiled out (`HPL_NO_FBX`), and the
bundled AngelScript 2.24.1 is rebuilt from source because the shipped lib targets VS2010.
See `PLAN.md` for the full plan and roadmap.

Layout
------
- `tools/` – build scripts
- `poc/rust-ffi/` – proof that a Rust (i686-pc-windows-msvc) staticlib links into the 32-bit exe
- `PLAN.md` – plan, feature map and roadmap

---

Original upstream README
------------------------

Amnesia: A Machine For Pigs Source Code
=======================

Currently the engine uses fbx sdk 2012 which isn't avalable anymore which means the engine wont compile. If you want to give a shot anyway you can find the sdk here:
https://www.autodesk.com/fbx


Other than that, here is almost everything you need to build  Amnesia: A Machine For Pigs. Included are project files for Visual Studio 2010 and CMake for Linux & macOS.

Contributing Code
-----------------
We encourage everyone to contribute code to this project, so just sign up for a github account, create a fork and hack away at the codebase.

License Information
-------------------
All code is under the GPL Version 3 license. Read the LICENSE file for terms of use of the license.

