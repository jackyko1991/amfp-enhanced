# 建置

每個平台都從 [pixi](https://pixi.sh)（conda-forge）取得 CMake、Ninja、Rust 與函式庫，所以只要一個
指令就能建置：

```
pixi run build
```

實際做的事依平台而異。

=== "Windows"

    使用 CMake 的 `windows` preset：Visual Studio 2026（Build Tools 或任何含 C++ 的版本）、
    64 位元、函式庫來自 conda-forge、Rust 來自 [rustup](https://rustup.rs)。遊戲、啟動器與所需的
    DLL 會放在 `build\windows\Game\src\Release`。

    CI 使用 `windows-ci` preset：透過 Ninja 使用執行環境上現有的 MSVC。

=== "Linux"

    使用 CMake 的 `linux` preset 與 GCC。編譯器、CMake、Ninja、Rust 與所有函式庫都來自
    conda-forge，不需要安裝到系統。DevIL 會自動下載並從原始碼建置。聲音透過 PulseAudio 或
    PipeWire 輸出（WSLg 也可以）。

=== "macOS（Apple Silicon）"

    使用 CMake 的 `macos` preset 與 Clang，全部來自 conda-forge。OpenAL Soft 來自 pixi，而非 Apple
    已棄用的框架。要製作獨立的 App（函式庫放在 `Contents/Frameworks`，以臨時簽章簽署）：

    ```
    pixi run bundle-macos
    ```

    它能建置並通過所有單元測試，但還沒有實際遊玩過。

## 直接使用 preset { #presets-directly }

也可以不透過 pixi 任務直接使用 CMake preset，或用能讀取 preset 的 IDE（VS Code、CLion、Visual Studio）
開啟資料夾：

```
cmake --preset linux
cmake --build --preset linux
ctest --preset linux
```

## 為了在今天建置所做的修改 { #what-had-to-change-to-build-today }

釋出的原始碼是 2013 年的。要在現今的編譯器與 64 位元上建置，需要做的事包括：

- **64 位元。** Windows 只支援 64 位元；舊的 32 位元 Visual Studio 專案已移除。Newton 物理引擎從
  原始碼編譯為 64 位元，並與原版 32 位元遊戲比對（見[架構](architecture.md#physics)）。
- **角色動畫。** 原版以一套已無法取得的封閉 SDK 讀取 `.FBX` 動畫檔，現在在所有平台上改用開源的
  [ufbx](https://github.com/ufbx/ufbx) 讀取。
- **Apple Silicon。** AngelScript 的 ARM64 原生呼叫從較新的 AngelScript 版本移植回來；Newton 在非
  x86 平台使用純量運算路徑。
- **Linux 與現代編譯器。** 合併自
  [shamazmazum/AmnesiaAMachineForPigs](https://github.com/shamazmazum/AmnesiaAMachineForPigs) 的修正。

## 持續整合 { #continuous-integration }

每次推送與 pull request 都會在 GitHub Actions 上針對 Linux、Windows 64 位元與 Apple Silicon 的 macOS
建置並執行單元測試（`.github/workflows/build.yml`），使用與上面相同的 pixi 環境與 CMake preset。
每次執行建置出的遊戲都會上傳為 artifact。
