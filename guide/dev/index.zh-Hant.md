# 開發

AMFP Enhanced是《豬玀機器》的GPL v3原始碼（HPL2引擎與名為*Lux*的遊戲程式碼），外加一個小型Rust函式庫與Python工具。所有東西都以[pixi](https://pixi.sh)與CMake preset建置，在開發者電腦與CI上方式相同。

| 頁面 | 內容 |
|---|---|
| [建置](build.md) | 在Windows、Linux與macOS上建置遊戲。 |
| [測試](tests.md) | C++、Rust、Python與建置測試。 |
| [開發執行器](dev-runner.md) | 啟動沙盒中的遊戲、用腳本操控、截圖與檢查。 |
| [架構](architecture.md) | 新程式碼的組織方式與理由。 |
| [截圖](screenshots.md) | 拍攝本指南中的截圖。 |
| [本網站](docs.md) | 建置與翻譯這些頁面。 |

## 儲存庫結構 { #repository-layout }

| 路徑 | 內容 |
|---|---|
| `Game/src/game` | 遊戲本體（Lux）。新檔案與改動都標有`AMFP-2026`。 |
| `HPL2/core` | HPL2引擎。 |
| `HPL2/dependencies` | Newton物理、AngelScript與OALWrapper，皆從原始碼建置。 |
| `crates/` | Rust文字函式庫（CJK斷行、文字解碼）與它的Python模組。 |
| `overlay/` | 新選項的文字（英文）與我們自己的材質。翻譯放在各自的模組中。 |
| `tools/` | 安裝程式、macOS App打包、開發執行器、導覽腳本與文件工具。 |
| `tests/` | C++、Python與建置測試。 |
| `guide/` | 本網站（英文與繁體中文）。 |
| `PLAN.md` | 設計決策與工作紀錄。 |

## 基本原則 { #ground-rules }

- **不含遊戲素材。**儲存庫與建置結果絕不包含遊戲的檔案、美術、聲音或文字。新文字放在我們自己的語言檔中；我們自己的材質由程式產生。
- **原版就是原版。**所有新增功能都能關閉，「原版」預設組合的表現必須與出廠遊戲完全相同。
- **小而有測試。**新邏輯放在不含引擎型別的小標頭檔中，各自有單元測試；呼叫它們的引擎膠水程式碼保持精簡。
- **非官方。**品牌中不使用Frictional的商標或標誌，並註明這是非官方分支。
