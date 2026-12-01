# 測試

```
pixi run test-cpp      # C++ 單元測試：新功能背後的純邏輯
pixi run test-rust     # Rust 文字函式庫
pixi run test-py       # Python 工具、安裝程式與 Python 文字模組
pixi run test-build    # 檢查建置出的遊戲
pixi run lint          # clippy，警告視為錯誤
pixi run test          # C++、Rust 與 Python 一起跑
```

## C++ { #c }

新邏輯放在 `Game/src/game` 與 `HPL2/core/include` 下的小標頭檔中，輸入輸出都是單純的數值，不碰引擎
物件：舒適設定檔與其數學、預設組合、引導、自動存檔時機、手把配置與視角曲線、劇情跳過、讀取進度、預先讀取
清單、自動換行、文字解碼。每個都在 `tests/cpp` 中有自己的測試檔（`test_comfort.cpp`、
`test_presets.cpp`、`test_autosave.cpp` 等），由 CTest 執行。它們不需要遊戲資料，幾秒內就跑完。

有些測試涵蓋得更廣：

- `test_cjk_ffi.cpp` 透過 C 介面呼叫 Rust 函式庫。
- `test_script_calls.cpp` 以遊戲常見的函式簽章（大量浮點數、超出暫存器的整數、傳參考與傳值的字串、
  虛擬方法）驅動真正的 AngelScript 引擎，守護各平台的原生呼叫程式碼。
- `test_fbx_decompose.cpp` 與 `test_fbx_anim_times.cpp` 涵蓋 ufbx 動畫讀取。

## Rust { #rust }

`cargo test` 涵蓋解碼的邊界情況、斷行規則、C 介面與產生的標頭檔，以及與繁體中文翻譯工具的一致性。

## Python { #python }

`tests/python` 測試安裝程式（對照一個複製的遊戲資料夾）、開發執行器與導覽腳本解析器、文件截圖清單，
以及 Python 文字模組。`test_parity.py` 檢查模組的輸出與翻譯工具逐位元組相同。

## 在遊戲中 { #in-the-game }

有些東西只能在執行中的遊戲裡看到：請使用[開發執行器](dev-runner.md)與它的導覽腳本，每次都以相同步驟
執行，並留下可比對的截圖與鏡頭軌跡。
