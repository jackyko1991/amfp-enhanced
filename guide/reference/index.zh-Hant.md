# 參考資料

本分支新增的程式碼，每次建置網站時從原始碼產生。

| 語言 | 內容 | 產生工具 |
|---|---|---|
| [C++](cpp.md) | 新的遊戲與引擎標頭檔：舒適、預設組合、引導、手把、存檔、讀取、文字、FBX。 | Doxygen |
| [Rust](rust.md) | `hpl-cjk-text`：UTF-8 解碼與 CJK 斷行，以及它的 C 介面。 | rustdoc |
| [Python：文字模組](python/hpl_cjk_text.md) | `hpl_cjk_text`，提供給 Python 工具的 Rust 規則。 | mkdocstrings |
| [Python：工具](python/tools.md) | 安裝程式與素材產生器。 | mkdocstrings |
| [Python：開發工具](python/dev.md) | 開發執行器、導覽腳本、檢查工具與文件截圖。 | mkdocstrings |

API 說明在原始碼中以英文撰寫，不另外翻譯。

只涵蓋新程式碼。從原版繼承的引擎與遊戲程式碼不在此記錄；這些檔案中被改動的行，在原始碼裡都帶有
`AMFP-2026` 註解。
