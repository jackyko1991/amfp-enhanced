# 建置

每個平台都從[pixi](https://pixi.sh)（conda-forge）取得CMake、Ninja、Rust與函式庫，所以只要一個指令就能建置：

```
pixi run build
```

實際做的事依平台而異。

=== "Windows"

    使用CMake的`windows` preset：Visual Studio 2026（Build Tools或任何含C++的版本）、64位元、函式庫來自conda-forge、Rust來自[rustup](https://rustup.rs)。遊戲、啟動器與所需的DLL會放在`build\windows\Game\src\Release`。

    CI使用`windows-ci` preset：透過Ninja使用執行環境上現有的MSVC。

=== "Linux"

    使用CMake的`linux` preset與GCC。編譯器、CMake、Ninja、Rust與所有函式庫都來自conda-forge，不需要安裝到系統。DevIL會自動下載並從原始碼建置。聲音透過PulseAudio或PipeWire輸出（WSLg也可以）。

=== "macOS（Apple Silicon）"

    使用CMake的`macos` preset與Clang，全部來自conda-forge。OpenAL Soft來自pixi，而非Apple已棄用的框架。要製作獨立的App（函式庫放在`Contents/Frameworks`，以臨時簽章簽署）：

    ```
    pixi run bundle-macos
    ```

    它能建置並通過所有單元測試，但還沒有實際遊玩過。

## 直接使用preset { #presets-directly }

也可以不透過pixi任務直接使用CMake preset，或用能讀取preset的IDE（VS Code、CLion、Visual Studio）開啟資料夾：

```
cmake --preset linux
cmake --build --preset linux
ctest --preset linux
```

## 為了在今天建置所做的修改 { #what-had-to-change-to-build-today }

釋出的原始碼是2013年的。要在現今的編譯器與64位元上建置，需要做的事包括：

- **64位元。**Windows只支援64位元；舊的32位元Visual Studio專案已移除。Newton物理引擎從原始碼編譯為64位元，並與原版32位元遊戲比對（見[架構](architecture.md#physics)）。
- **角色動畫。**原版以一套已無法取得的封閉SDK讀取`.FBX`動畫檔，現在在所有平台上改用開源的[ufbx](https://github.com/ufbx/ufbx)讀取。
- **Apple Silicon。**AngelScript的ARM64原生呼叫從較新的AngelScript版本移植回來；Newton在非x86平台使用純量運算路徑。
- **Linux與現代編譯器。**合併自[shamazmazum/AmnesiaAMachineForPigs](https://github.com/shamazmazum/AmnesiaAMachineForPigs)的修正。

## 持續整合 { #continuous-integration }

每次推送與pull request都會在GitHub Actions上針對Linux、Windows 64位元與Apple Silicon的macOS建置並執行單元測試（`.github/workflows/build.yml`），使用與上面相同的pixi環境與CMake preset。每次執行建置出的遊戲都會上傳為artifact。
