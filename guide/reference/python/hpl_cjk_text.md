# hpl_cjk_text

The Python module of the Rust text library: the same line-breaking and decoding rules the game
uses, for translation tooling. Build it into the pixi environment with `pixi run develop-py`.

The module is compiled, so this page is generated from its type stub,
`crates/hpl-cjk-text-py/hpl_cjk_text.pyi`, which a test keeps in step with the module.

```python
import hpl_cjk_text as cjk

cjk.break_allowed("字", "。")   # False: never break before a full stop
cjk.break_allowed("字", "字")   # True: between two CJK characters
text, invalid, astral = cjk.decode_utf8("中文".encode())
```

::: hpl_cjk_text
    options:
      show_root_heading: false
      members_order: source
