# hpl_cjk_text

Rust 文字函式庫的 Python 模組：與遊戲相同的斷行與解碼規則，供翻譯工具使用。以 `pixi run develop-py`
建置並安裝到 pixi 環境。

這個模組是編譯過的，所以本頁由它的型別存根 `crates/hpl-cjk-text-py/hpl_cjk_text.pyi` 產生；有一項測試
確保存根與模組保持一致。以下 API 說明為英文。

```python
import hpl_cjk_text as cjk

cjk.break_allowed("字", "。")   # False：句號前不換行
cjk.break_allowed("字", "字")   # True：兩個 CJK 字元之間可以換行
text, invalid, astral = cjk.decode_utf8("中文".encode())
```

::: hpl_cjk_text
    options:
      show_root_heading: false
      members_order: source
