"""No stray spaces next to Chinese text in the Traditional Chinese guide (guide/TRANSLATING.md)."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "docs"))
import check_cjk_spacing as cjk  # noqa: E402

P = Path("page.zh-Hant.md")


def kinds(text: str) -> list[str]:
    return [h.kind for h in cjk.check_text(text, P)]


def test_guide_has_no_stray_spaces():
    hits = cjk.check()
    assert hits == [], "\n".join(map(str, hits)) + "\nfix: python tools/docs/check_cjk_spacing.py --fix"


def test_finds_spaces_and_line_breaks_between_chinese():
    assert kinds("遊戲在現代電腦上的 表現。") == ["cjk-cjk"]
    assert kinds("遊戲在現代電腦上的\n表現。") == ["cjk-cjk"]
    assert kinds("- **舒適。** 鏡頭傾斜") == ["cjk-cjk"]
    assert kinds("讀取 / 載入") == []


def test_finds_spaces_between_chinese_and_latin():
    assert kinds("AMFP Enhanced 是 64 位元") == ["cjk-latin"] * 3
    assert kinds("執行 `pixi run` 即可") == ["cjk-latin"] * 2
    assert kinds("改用 [ufbx](https://github.com/ufbx/ufbx) 讀取") == ["cjk-latin"] * 2
    assert kinds("C++ 程式碼") == ["cjk-latin"]


def test_leaves_markdown_and_code_alone():
    text = "\n".join([
        "## 功能更新 { #features-update }",
        "",
        "- 第一項",
        "- 第二項",
        "",
        "| 選項 | 說明 |",
        "|---|---|",
        "",
        "```",
        "中文 中文",
        "```",
        "`中文 中文`",
    ])
    assert kinds(text) == []


def test_fix():
    assert cjk.fix_text("以發行商依\nGPL v3 釋出的 原始碼") == "以發行商依GPL v3釋出的原始碼"
