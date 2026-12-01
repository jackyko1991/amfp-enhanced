# 本網站

本指南以[MkDocs](https://www.mkdocs.org)與[Material for MkDocs](https://squidfunk.github.io/mkdocs-material/)建置，提供英文與繁體中文，並由GitHub Actions發布到GitHub Pages。

```
pixi run -e docs docs-serve    # 即時預覽：http://127.0.0.1:8765/amfp-enhanced/
pixi run -e docs docs-build    # 嚴格模式建置到 site/（CI 執行的就是這個）
pixi run -e docs docs-check    # 建置後檢查所有站內連結與錨點
```

`docs`環境只包含文件工具（MkDocs、i18n與macros外掛、mkdocstrings、Doxygen、Rust），不需要遊戲的編譯器或函式庫。

## 檔案位置 { #where-things-are }

| 路徑 | 內容 |
|---|---|
| `mkdocs.yml` | 網站設定、導覽、語言。 |
| `guide/` | 頁面。`page.md`是英文，`page.zh-Hant.md`是對應的繁體中文。 |
| `guide/stylesheets/amfp.css` | 外觀：煤灰與黃銅（深色）、羊皮紙（淺色），以及字型。 |
| `guide_overrides/partials/header.html` | Material的頁首，網站名稱改為連到首頁的連結。 |
| `guide/assets/img/hero-*.svg` | 首頁橫幅（深色與淺色）：自行繪製，不含任何遊戲美術。 |
| `guide/javascripts/compare.js` | 前後對照滑桿。 |
| `guide/assets/shots/` | 截圖，由`pixi run docs-shots`產生（[截圖](screenshots.md)）。 |
| `tools/docs/build_api.py` | 建置C++（Doxygen）與Rust（rustdoc）參考資料。 |
| `tools/docs/hooks.py` | 把這些參考資料複製到網站的`api/`下。 |
| `tools/docs/macros.py` | `shot`與`compare`圖片。 |
| `tools/docs/check_links.py` | 連結檢查。 |
| `tools/docs/check_cjk_spacing.py` | 中文空格檢查（中文旁不得有多餘空格）。 |
| `.github/workflows/docs.yml` | 每個pull request都建置；`main`上建置並發布。 |

## API參考資料 { #the-api-reference }

- **C++**：Doxygen只處理本分支新增的標頭檔（第一段註解以`AMFP-2026:`開頭者），外加Rust函式庫的C標頭檔。一個過濾器會把各檔案開頭的註解轉成檔案說明，原始碼本身不變。
- **Rust**：對`hpl-cjk-text` crate執行`cargo doc`。
- **Python**：mkdocstrings讀取`tools/`、`tools/dev/`，以及文字模組的型別存根（`crates/hpl-cjk-text-py/hpl_cjk_text.pyi`），不匯入也不建置任何東西。

## 翻譯 { #translating }

每個頁面旁邊都有對應的繁體中文版。給譯者的規則在`guide/TRANSLATING.md`（不屬於網站）：保留檔名與連結、絕不翻譯程式碼、保留圖片編號、寫自然的台灣華語而非逐字翻譯。沒有對應中文版的頁面會改顯示英文。

## 發布 { #publishing }

`.github/workflows/docs.yml`會在每個觸及網站的pull request上建置（嚴格模式加連結檢查），並把結果上傳為artifact供檢視。在`main`上還會發布到GitHub Pages。儲存庫的**Settings > Pages > Source**必須先設為**GitHub Actions**一次。
