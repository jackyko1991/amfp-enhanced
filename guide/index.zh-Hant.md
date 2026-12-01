---
hide:
  - navigation
---

<div class="amfp-hero" markdown>
![一塊雕刻的黃銅銘牌：兩個咬合的齒輪、一條附閥輪的蒸汽管與一具壓力錶，中間是AMFP Enhanced的名稱](assets/img/hero-dark.svg#only-dark){ width="1200" height="300" }
![一塊雕刻的黃銅銘牌：兩個咬合的齒輪、一條附閥輪的蒸汽管與一具壓力錶，中間是AMFP Enhanced的名稱](assets/img/hero-light.svg#only-light){ width="1200" height="300" }
</div>

# AMFP Enhanced { .amfp-visually-hidden }

<p class="amfp-lead">同樣的沉淪，同一部機器。更穩的視角、聽話的手把，以及合乎螢幕寬度的文字。</p>

AMFP Enhanced是《失憶症：豬玀機器》（*Amnesia: A Machine for Pigs*）的現代化版本，以發行商依GPL v3釋出的原始碼為基礎製作。劇情、地圖、聲音與節奏都保持原貌；改變的，是遊戲在現代電腦上的表現，以及它對待坐在螢幕前那位玩家的方式。

<div class="amfp-plate" markdown>
**這是非官方的同好專案。**AMFP Enhanced並非由Frictional Games或The Chinese Room製作、認可或提供支援。你需要自行擁有這款遊戲（Steam或GOG版）；本專案只提供原始碼，從不包含遊戲的檔案、美術、聲音或文字。
</div>

## 功能更新 { #features-update }

- **舒適。**鏡頭傾斜、晃動、震動、拖影與突然的縮放，都能各用一個滑桿減弱或移除，而不會抽走劇情裡的那股高燒感。[舒適與動暈症](play/comfort.md)
- **真正好用的手把。**只有在能互動時才出現的按鍵提示、經典或現代按鍵配置，以及能完整操作選單與日誌。[手把](play/gamepad.md)
- **溫和的引導。**迷失方向時，遊戲自己的提示會以一行安靜的文字回到你眼前。沒有地圖，也沒有標記。[引導、提示與筆記](play/guidance.md)
- **現代螢幕。**寬螢幕上文字寬度正確、各種解析度下滑鼠速度一致、陰影更平滑。[畫面與圖形](play/display.md)
- **更短的等待。**再次進入同一張地圖時，讀取快二到五倍；遊玩時會預先讀取下一張地圖；讀取畫面會顯示進度。[存檔與讀取](play/saves-loading.md)
- **自己的存檔。**隨時可從暫停選單存檔；也可選擇在平靜的時刻額外自動存檔。
- **劇情優先。**劇情場景可以跳過，但必須按兩次。
- **中、日、韓文字**能正確斷行，供翻譯模組使用。

所有新增的功能都能關閉。在**選項 > 增強版**中選擇「原版」預設組合，遊戲就會回到出廠時的模樣。

[安裝](play/install.md){ .md-button .md-button--primary }
[所有功能](play/index.md){ .md-button }

## 支援的平台 { #where-it-runs }

| 平台 | 狀態 |
|---|---|
| Windows（64位元） | 可以遊玩。已在遊戲中測試：選單與手把、腳本、角色動畫，以及與原版比對的物理表現。 |
| Linux（x86-64） | 可以執行：能進入第一張地圖，畫面與聲音正常。遊玩測試進行中，尚無安裝程式。 |
| macOS（Apple Silicon） | 以Steam的遊戲檔案原生執行，並以Retina螢幕的完整解析度繪製。已在遊戲中測試：選單、前幾張地圖、滑鼠、觸控板與手把提示。完整通關測試尚待進行。 |

## 給開發者 { #for-developers }

[開發](dev/index.md)一節說明如何在各平台建置遊戲、執行測試、以腳本操控遊戲，以及新程式碼的架構。[參考資料](reference/index.md)一節則收錄本分支新增的C++、Rust與Python程式碼文件。
