# 截圖

本指南中的圖片由腳本從遊戲中拍攝，改動之後可以重拍，而且每一組對照圖只在設定上有差異。

```
pixi run docs-shots                  # 建置、跑三段短短的遊戲，寫出 guide/assets/shots/*.webp
pixi run docs-shots --no-build       # 使用現有的建置
pixi run docs-shots --list           # 截圖清單，以及還缺哪些檔案
pixi run docs-shots --with-tc        # 另外拍中文截圖（需要翻譯模組的 tchinese.lang）
pixi run docs-shots --convert-only   # 不開遊戲，重新轉換上次的 PNG
```

`tools/dev/doc_shots.py`會以步驟檔`tools/dev/tours/doc_shots.tour`，對每一段執行各啟動一次[開發執行器](dev-runner.md)：

| 執行 | 設定 | 拍攝內容 |
|---|---|---|
| `original` | 原版預設組合（主設定與設定檔設定），舒適設定檔為原版 | 每組對照圖的左側 |
| `enhanced` | 現代預設組合，舒適設定檔為舒適 | 每組對照圖的右側，以及單張截圖 |
| `story` | 現代，不跳過開場 | 跳過提示 |
| `tc`（選用） | 現代，繁體中文 | 中文截圖 |

每段執行都從同一處開始、重複相同步驟，所以對照圖的兩側是同一個視角。PNG保留在`_tour/doc_shots_<run>/`（附總覽圖），並轉成最寬1280像素的WebP放進`guide/assets/shots/`。走路晃動的圖表則由兩段鏡頭軌跡畫成SVG。
