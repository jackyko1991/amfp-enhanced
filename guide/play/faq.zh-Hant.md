# 常見問題

## 這是官方版本嗎？ { #is-this-an-official-release }

不是。AMFP Enhanced 是以 GPL v3 釋出的原始碼製作的非官方同好專案，並非由 Frictional Games 或
The Chinese Room 製作、認可或提供支援。遇到問題請不要向他們求助。

## 我需要擁有這款遊戲嗎？ { #do-i-need-to-own-the-game }

需要。AMFP Enhanced 不包含任何遊戲檔案：沒有美術、聲音、地圖或文字。它在你自己的 Steam 或 GOG
版遊戲上執行。

## 它會改變劇情嗎？ { #does-it-change-the-story }

不會。地圖、腳本、文字、配音與音樂都是遊戲原本的，完全沒動。劇情場景照舊播放；你可以跳過，但必須
按兩次。

## 會弄壞我的存檔或原版遊戲嗎？ { #will-it-break-my-saves-or-my-original-game }

不會。它安裝在遊戲旁邊，從不修改遊戲檔案。存檔與設定共用，可以來回切換；原版遊戲不認得的選項會被
直接忽略。要移除 AMFP Enhanced，用 `--uninstall` 執行安裝程式即可。

## 怎麼恢復原汁原味？ { #how-do-i-get-the-original-experience-back }

**選項 > 增強版 > 預設組合 > 原版。** 它會關閉所有新增功能。「原版」舒適設定檔直接寫在程式裡，就是
出廠時的遊戲。

## 我還是會暈，還能怎麼辦？ { #i-still-feel-motion-sick-what-else-can-i-try }

使用「舒適」設定檔，把視野調到 75–80°，開啟**穩定視角**與**中心點**，並在輸入分頁關閉滑鼠平滑。各項
設定移除了什麼，請見[舒適與動暈症](comfort.md#measured-in-the-game)。

## 為什麼沒有地圖或目標標記？ { #why-is-there-no-map-or-objective-marker }

因為迷失本來就是這款遊戲的一部分，而標記會直接告訴你該往哪走。引導選項會在你要求或看似卡關時，安靜地
把遊戲自己的提示文字帶回來。見[引導](guidance.md)。

## 為什麼不能超過每秒 60 格？ { #why-not-more-than-60-frames-per-second }

遊戲的物理、動畫與腳本都以固定每秒 60 步運行。畫得比這更多，就得在步與步之間用猜的，可能造成鏡頭抖動、
物體互相穿透、門卡住。穩定的 60 格是比較安全的選擇。

## Steam 成就與浮層能用嗎？ { #do-steam-achievements-and-the-overlay-work }

不能。釋出的原始碼中沒有任何 Steam 程式碼。Steam 仍會啟動遊戲並記錄遊玩時數。

## 可以用中文、日文或韓文玩嗎？ { #can-i-play-in-chinese-japanese-or-korean }

AMFP Enhanced 只附英文，但它能正確讀取並排版東亞文字，翻譯模組可以利用這一點。繁體中文翻譯正以獨立模組
的形式製作中。

## 地圖快取在哪裡？可以刪嗎？ { #where-are-the-map-caches-and-can-i-delete-them }

和存檔放在一起，位於「文件」中遊戲存檔目錄下的 `amfp_map_cache` 資料夾。所有地圖走過一遍後約佔
1.2 GB。刪除這個資料夾很安全；每張地圖的下一次讀取只會慢一次。

## 能在 Linux 或 Mac 上玩嗎？ { #does-it-run-on-linux-or-mac }

在 Linux 上可以建置與執行，在 Apple Silicon Mac 上可以建置並通過測試，但兩者都還沒完整玩過，也還沒有
安裝程式。見[安裝](install.md#other-platforms)。

## 要到哪裡回報問題？ { #where-do-i-report-a-problem }

請到專案的 [GitHub issues](https://github.com/jackyko1991/amfp-enhanced/issues)。註明你使用的平台、
改過哪些選項，可以的話附上遊戲存檔目錄中的 `hpl.log`。
