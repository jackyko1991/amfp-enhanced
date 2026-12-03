# 常見問題

## 這是官方版本嗎？ { #is-this-an-official-release }

不是。AMFP Enhanced是以GPL v3釋出的原始碼製作的非官方同好專案，並非由Frictional Games或The Chinese Room製作、認可或提供支援。遇到問題請不要向他們求助。

## 我需要擁有這款遊戲嗎？ { #do-i-need-to-own-the-game }

需要。AMFP Enhanced不包含任何遊戲檔案：沒有美術、聲音、地圖或文字。它在你自己的Steam或GOG版遊戲上執行。

## 它會改變劇情嗎？ { #does-it-change-the-story }

不會。地圖、腳本、文字、配音與音樂都是遊戲原本的，完全沒動。劇情場景照舊播放；你可以跳過，但必須按兩次。

## 會弄壞我的存檔或原版遊戲嗎？ { #will-it-break-my-saves-or-my-original-game }

不會。它安裝在遊戲旁邊，從不修改遊戲檔案（Mac上可選、可還原的[Steam Play](install.md#start-it-from-steam-on-a-mac)設定除外）。存檔與設定共用，可以來回切換；原版遊戲不認得的選項會被直接忽略。要移除AMFP Enhanced，刪除你解壓縮的內容即可（見[安裝](install.md#remove-it)）。

## 怎麼恢復原汁原味？ { #how-do-i-get-the-original-experience-back }

**選項 > 增強版 > 預設組合 > 原版。**它會關閉所有新增功能。「原版」舒適設定檔直接寫在程式裡，就是出廠時的遊戲。

## 我還是會暈，還能怎麼辦？ { #i-still-feel-motion-sick-what-else-can-i-try }

使用「舒適」設定檔，把視野調到75–80°，開啟**穩定視角**與**中心點**，並在輸入分頁關閉滑鼠平滑。各項設定移除了什麼，請見[舒適與動暈症](comfort.md#measured-in-the-game)。

## 為什麼沒有地圖或目標標記？ { #why-is-there-no-map-or-objective-marker }

因為迷失本來就是這款遊戲的一部分，而標記會直接告訴你該往哪走。引導選項會在你要求或看似卡關時，安靜地把遊戲自己的提示文字帶回來。見[引導](guidance.md)。

## 為什麼不能超過每秒60格？ { #why-not-more-than-60-frames-per-second }

遊戲的物理、動畫與腳本都以固定每秒60步運行。畫得比這更多，就得在步與步之間用猜的，可能造成鏡頭抖動、物體互相穿透、門卡住。穩定的60格是比較安全的選擇。

## Steam成就與浮層能用嗎？ { #do-steam-achievements-and-the-overlay-work }

不能。釋出的原始碼中沒有任何Steam程式碼。Steam仍會啟動遊戲並記錄遊玩時數。

## 可以用中文、日文或韓文玩嗎？ { #can-i-play-in-chinese-japanese-or-korean }

AMFP Enhanced只附英文，但它能正確讀取並排版東亞文字，翻譯模組可以利用這一點。**繁體中文翻譯**已以獨立模組的形式在Nexus Mods上提供：[AMFP Traditional Chinese Translation](https://www.nexusmods.com/amnesiaamachineforpigs/mods/10)。它有原版遊戲用與AMFP Enhanced用兩個檔案：先安裝並啟動一次AMFP Enhanced，再把翻譯解壓縮到遊戲資料夾，然後在**選項 > 遊戲 > 語言**中選擇繁體中文。搭配AMFP Enhanced時，中文會原生斷行。

## 地圖快取在哪裡？可以刪嗎？ { #where-are-the-map-caches-and-can-i-delete-them }

在存檔資料夾旁邊的`AMFP Enhanced/map_cache`資料夾（Windows：「文件\Amnesia\AMFP Enhanced」；Mac：`~/Library/Application Support/Frictional Games/Amnesia/AMFP Enhanced`）。所有地圖走過一遍後約佔1.2 GB。刪除這個資料夾很安全；每張地圖的下一次讀取只會慢一次。

## 能在Linux或Mac上玩嗎？ { #does-it-run-on-linux-or-mac }

Apple Silicon的Mac可以：下載macOS檔案，解壓縮到Steam下載的遊戲資料夾即可（參見[在macOS上安裝](install.md#install-on-macos)與[在Mac上遊玩](mac.md)）。目前已玩過前幾張地圖，完整通關測試尚待進行。Linux可以從原始碼建置與執行，但還沒有正式版本檔案（[其他平台](install.md#other-platforms)）。

## 要到哪裡回報問題？ { #where-do-i-report-a-problem }

請到專案的[GitHub issues](https://github.com/jackyko1991/amfp-enhanced/issues)。註明你使用的平台、改過哪些選項，可以的話附上遊戲存檔目錄中的`hpl.log`。
