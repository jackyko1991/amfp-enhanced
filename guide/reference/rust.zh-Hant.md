# Rust參考資料

`hpl-cjk-text`是一個小型Rust函式庫，一套文字規則供兩方使用：遊戲透過C介面靜態連結它，繁體中文翻譯工具則把它當作Python模組使用。

<p>{{ api("rust/hpl_cjk_text/index.html", "開啟Rust參考資料", code=False) }}</p>

| 模組 | 內容 |
|---|---|
| {{ api("rust/hpl_cjk_text/rules/index.html", "rules") }} | 哪裡可以換行：CJK字元、行首禁則與行尾禁則標點。 |
| {{ api("rust/hpl_cjk_text/decode/index.html", "decode") }} | UTF-8轉16位元文字，超出U+FFFF的字元會被替換並計數。 |
| {{ api("rust/hpl_cjk_text/breakspace/index.html", "breakspace") }} | 在每個可斷行處插入空格，供原版遊戲的自動換行使用。 |
| {{ api("rust/hpl_cjk_text/ffi/index.html", "ffi") }} | 遊戲呼叫的C介面（`hpl_cjk_text.h`）。 |

## 邊界的規則 { #rules-of-the-boundary }

- **panic不會傳進C++。**解碼器在邊界攔下panic並回傳錯誤碼；其他匯出函式不會panic。
- **只用固定寬度的型別。**匯出的結構與參數只用`u8`、`u16`、`u32`、`i32`與指標；有測試檢查它們的大小與對齊。
- **字串是借用的。**呼叫端傳入指標與長度；Rust從不保留它們。
- **標頭檔是產生的**，由cbindgen產生並提交；若過時，測試會失敗。

在本機以`pixi run -e docs docs-api`建置；頁面會產生在`build/docs-api/rust`。以`pixi run test-rust`執行測試。
