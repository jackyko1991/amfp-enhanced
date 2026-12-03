# 選項說明

AMFP Enhanced新增的所有選項，依所在分頁列出。遊戲原有的選項保持不變。選項名稱在遊戲中會隨翻譯模組顯示；以下附上英文原名，方便對照。

## 預設組合 { #presets }

**選項 > 增強版**最上方的**預設組合**（Preset）可一次設定下列所有項目：

- **原版**（Original）：遊戲出廠時的樣子。
- **現代**（Modern）：所有修正與舒適選項全開。新設定檔從這裡開始。
- **自訂**（Custom）：只要有任何一項與兩種預設組合都不同，就會顯示。

| 設定 | 原版 | 現代 |
|---|---|---|
| 寬螢幕文字寬度正確 | 關 | 開 |
| 各解析度滑鼠速度一致 | 關 | 開 |
| 清楚的讀取文字 | 關 | 開 |
| 平滑陰影邊緣 | 關 | 開 |
| 更銳利的陰影 | 關 | 開 |
| 顯示控制提示 | 關 | 開 |
| 顯示新提示／筆記捷徑 | 關 | 開 |
| 快速轉場 | 關 | 開 |
| 引導 | 關閉 | 一般 |
| 自動存檔 | 關閉 | 每10分鐘 |
| 文字大小 | 一般 | 大 |
| 舒適設定檔 | 原版 | 舒適 |
| 滑鼠平滑（輸入分頁） | 開 | 關 |
| 手把視角加速（輸入分頁） | 關 | 開 |
| 材質過濾（圖形分頁） | 雙線性 | 三線性、16倍非等向性 |
| 陰影品質（圖形分頁） | 中 | 高 |
| 視差品質（圖形分頁） | 簡易 | 浮雕 |
| 環境光遮蔽取樣 | 8 | 16 |

## 增強版分頁 { #enhanced-tab }

{{ shot("options-enhanced", "選項 > 增強版。") }}

| 選項 | 作用 | 詳見 |
|---|---|---|
| 預設組合（Preset） | 原版／現代／自訂，如上。 | |
| 文字（Text） | 提示、按鍵提示與目標提示行的大小：一般、大、更大。字幕維持原大小。 | [引導](guidance.md#text-size) |
| 各解析度滑鼠速度一致（Same mouse speed at every resolution） | 關閉時，解析度越高轉身越慢。 | [畫面](display.md#mouse) |
| 清楚的讀取文字（Readable loading text） | 替讀取標籤加上外框，讓它從圖片中浮現。 | [畫面](display.md#loading-screen-text) |
| 寬螢幕文字寬度正確（Correct text width on widescreens） | 原版會把選單與文字壓窄約8%。 | [畫面](display.md#widescreen-text-and-menus) |
| 平滑陰影邊緣（Smooth shadow edges） | 柔化陰影的鋸齒邊緣。 | [畫面](display.md#shadows-and-textures) |
| 更銳利的陰影（Sharper shadows） | 陰影品質為「高」時細節加倍。 | [畫面](display.md#shadows-and-textures) |
| 霧的濃度（Fog thickness） | 各關卡霧氣的濃度；100%是原版。 | [畫面](display.md#fog) |
| 霧的顏色（Fog colour） | 保留多少霧氣的色調；0%是中性灰。 | [畫面](display.md#fog) |
| 顯示控制提示（Show control hints） | 能使用或搬動東西時的按鍵提示。 | [手把](gamepad.md#button-prompts) |
| 顯示新提示／筆記捷徑（Show new hint / note shortcut） | 新提示或筆記出現時，短暫顯示打開它的按鍵。 | [引導](guidance.md#new-hint-new-note) |
| 快速轉場（Quick transitions） | 換地圖時淡出淡入更短；讀取完成後按任意鍵繼續。 | [存檔與讀取](saves-loading.md#the-loading-screen) |
| 引導（Guidance） | 關閉、輕度、一般、完整。 | [引導](guidance.md#guidance-levels) |
| 自動存檔（Autosave） | 關閉、換地圖時、每5／10／15分鐘。 | [存檔與讀取](saves-loading.md#autosave) |

## 舒適分頁 { #comfort-tab }

{{ shot("options-comfort", "選項 > 舒適：設定檔、十個滑桿與三個開關。") }}

**設定檔**（原版、減弱、舒適、自訂）、十個滑桿（走路晃動、鏡頭傾斜、畫面震動、模糊與拖影、縮放脈衝、受擊晃動、強制轉向、提燈擺動、手臂延遲、視野），以及三個開關（中心點、邊緣變暗、穩定視角）。各項說明請見[舒適與動暈症](comfort.md#what-each-slider-does)。

## 輸入分頁 { #input-tab }

{{ shot("options-input", "選項 > 輸入，含手把設定。") }}

| 選項 | 作用 |
|---|---|
| 手把配置（Gamepad layout） | 經典（原版按鍵）或現代。見[按鍵配置](gamepad.md#layouts)。 |
| 視角加速（Look acceleration） | 輕推時瞄得細；推到底時轉得快。 |
| 手把垂直視角速度（Gamepad vertical look speed） | 單獨調整上下的視角速度。 |
| 搖桿死區（Stick dead zone） | 視角自己飄移時把它調高。 |

按鍵設定中也多了兩個原版藏起來或沒有的動作：**最後一則筆記**（Last note，<kbd>N</kbd>，重新打開最後讀過的筆記、提示或日記）與**顯示目標**（Show objective，<kbd>O</kbd>）。

## 設定檔案 { #settings-files }

這些選項和遊戲本身的設定存在一起，位於「文件」中的設定檔資料夾，因此與原版共用。原版遊戲會忽略它不認得的項目。
