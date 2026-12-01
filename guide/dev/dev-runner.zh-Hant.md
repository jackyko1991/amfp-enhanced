# 開發執行器

需要在遊戲中親眼確認的改動，可以交給開發執行器：它會建置、啟動一份沙盒中的遊戲、操控它並存下截圖。它從不寫入你安裝的遊戲或你的存檔。

```
pixi run dev --quick --keep --shot a.png           # 約3秒就能行動，遊戲保持執行
pixi run dev --attach --script "..." --shot b.png  # 再次操控同一個遊戲：每張截圖約2秒
pixi run dev --skip-story                          # 用遊戲內的跳過功能播完劇情場景
pixi run dev --tour tools/dev/tours/menus.tour     # 用手把依腳本走過所有選單
pixi run dev --map 03_cellar.map --wait-active --shot out.png
```

| 參數 | 作用 |
|---|---|
| `--quick` | 略過開場，直接從玩家能行動的地方開始：設定檔的`Debug.ScriptDebugOn`開啟時，每張地圖都會略過開場，這個參數會開啟它（沒有這個參數的執行會再關閉）。地圖載入不到1秒。 |
| `--attach` | 操控以`--keep`留下的遊戲：不建置、不重新啟動。 |
| `--user Section.Key=value` | 測試設定檔的使用者設定值（可重複）。 |
| `--skip-story` | 用遊戲內的跳過功能略過劇情場景，直到玩家能行動（約10秒）。 |
| `--map <file>` | 從指定地圖開始。 |
| `--menu` | 停在標題選單。 |
| `--tour <file>` | 執行導覽腳本（見下文）；截圖與總覽圖放在`_tour/<name>/`。 |
| `--script <line>` | 在目前地圖執行一行AngelScript（可重複）。 |
| `--shot <file>` | 結束時截圖。 |
| `--set Section.Key=value` | 本次執行的主設定值（可重複）。 |
| `--lang <file>` | 以其他語言啟動。 |
| `--keep` | 讓遊戲保持執行。 |
| `--no-build` | 使用現有的建置。 |

## 沙盒 { #the-sandbox }

執行器會把遊戲的資料資料夾連結到一個沙盒（Windows是`_stage64`，Linux是`~/amfp_stage`），旁邊放著受測的建置，並有自己的存檔資料夾與`dev`設定檔。開發執行時使用虛擬手把，所以不論有沒有接控制器都能運作。

在Linux（包括WSL）上，請在Linux磁碟的`~/amfp_game`放一份遊戲副本：透過Windows磁碟讀取會讓啟動花上好幾分鐘。也可以用`AMFP_GAME_DIR`指向別處。

在macOS上沙盒同樣是`~/amfp_stage`，連結到Steam資料夾（`~/Library/Application Support/Steam/steamapps/common/Machine for Pigs`），受測的建置會放成`AMFP Enhanced.app`。執行器啟動後會把遊戲視窗帶到最前面，否則macOS會讓它留在終端機後方。執行結束時（包括出錯時）遊戲會關閉；加上`--keep`則保持執行。

## 開發橋接 { #the-dev-bridge }

主設定中設定`[Dev] Bridge="true"`（執行器會自動設定）時，遊戲會從存檔資料夾中的一個檔案讀取指令，並把回應寫在旁邊。沒開啟這項設定時它不會運作，而且這項設定從不會被存回去。指令包括：

| 指令 | 作用 |
|---|---|
| `ping` | 回應`pong`。 |
| `state` | 地圖、玩家狀態、焦點、位置、視角、舒適設定檔、選單視窗與焦點、跳過狀態等，以`key=value`列出。 |
| `script <line>` | 在目前地圖執行AngelScript。 |
| `screenshot <file>` | 存下畫面緩衝區。 |
| `pad <button>`、`axis <axis> <value>` | 按下虛擬手把按鍵；推住搖桿或扳機。 |
| `keys` | 各動作綁定的手把輸入。 |
| `comfort original\|reduced\|comfort` | 立即切換舒適設定檔。 |
| `camtrace <steps> <file> [script]` | 每個邏輯步記錄鏡頭（角度、視野、位置）。 |
| `trace <entity> <steps> <file>` | 每步記錄一個物理物體。 |
| `perf` | 畫面更新率與每格時間。 |
| `quit` | 關閉遊戲。 |

## 導覽腳本 { #tours }

導覽腳本是一個簡短的步驟檔：按一個鍵、等待某個遊戲狀態、截一張圖。每次都以同樣方式執行，最後在`_tour/<name>/`產生一張總覽圖。

```
pad down until ui_focus=Options    # 一直按，直到狀態符合
pad a
wait window=options                # 等到橋接狀態符合（預設 15 秒）
shot options_game                  # -> _tour/<name>/NN_options_game.png
script FadePlayerRollTo(40, 3, 120);
bridge camtrace 240 {out}/roll.txt
```

`tools/dev/tours/`中的導覽腳本：`menus`（用手把走過所有選單）、`hud`（提示與日誌）、`guidance`、`comfort`（每種鏡頭效果在原版與舒適下各跑一次）、`loading`、`loading_screen`、`saves`，以及`doc_shots`（本指南的截圖，見[截圖](screenshots.md)）。完整語法請見[`tour`模組](../reference/python/dev.md)。

## 檢查工具 { #checks }

| 腳本 | 檢查內容 |
|---|---|
| `tools/dev/comfort_check.py` | 舒適導覽的鏡頭軌跡：地平線水平、轉向不超過上限、受擊晃動小、縮放和緩。 |
| `tools/dev/physics_check.py` | 以相同方式推動一扇門、一張椅子、一個瓶子與一根拉桿，比對本64位元版本與使用原版物理引擎的32位元版本。 |
| `tools/dev/fbx_oracle.py` | 以ufbx讀取的每個角色動畫，與原版載入器的輸出比對。 |
