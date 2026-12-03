# 安裝

AMFP Enhanced安裝在原版遊戲**旁邊**。它不會取代或修改遊戲的任何檔案（唯一的例外是Mac上可選、可還原的[Steam Play](#start-it-from-steam-on-a-mac)設定），移除後遊戲就和原本完全一樣。

## 需要準備 { #what-you-need }

- 已安裝的《Amnesia: A Machine for Pigs》（Steam或GOG版）。
- 64位元Windows電腦，或搭載Apple Silicon的Mac。
- 適合你系統的AMFP Enhanced下載檔，從下列任一處取得；兩處提供的是同一個檔案。

| 下載處 | 要下載的檔案 |
|---|---|
| [GitHub Releases](https://github.com/jackyko1991/amfp-enhanced/releases) | `AMFP-Enhanced-<版本>-Windows-x64.zip`或`AMFP-Enhanced-<版本>-macOS-arm64.zip` |
| [Nexus Mods](https://www.nexusmods.com/amnesiaamachineforpigs/mods/9) | **Files**分頁中的Windows或macOS檔案，選擇**Manual download** |

壓縮檔中沒有任何遊戲檔案：它安裝在你自己的遊戲中，第一次啟動時會依照你的遊戲自行完成設定。

## 在Windows上安裝 { #install-on-windows }

=== "GitHub Releases"

    1. 從[最新版本](https://github.com/jackyko1991/amfp-enhanced/releases/latest)下載`AMFP-Enhanced-<版本>-Windows-x64.zip`。
    2. 把全部內容解壓縮到遊戲資料夾，也就是有`aamfp.exe`的資料夾，例如`C:\Program Files (x86)\Steam\steamapps\common\Machine for Pigs`。它只會新增檔案。
    3. 啟動`aamfp_enhanced.exe`。第一次啟動時，它會依照你的遊戲檔案自行完成設定。

=== "Nexus Mods"

    1. 在[Nexus Mods的AMFP Enhanced頁面](https://www.nexusmods.com/amnesiaamachineforpigs/mods/9)開啟**Files**，替Windows檔案選擇**Manual download**。（Vortex與Nexus Mods App不支援管理這款遊戲，無法替你安裝。）
    2. 把全部內容解壓縮到遊戲資料夾，也就是有`aamfp.exe`的資料夾，例如`C:\Program Files (x86)\Steam\steamapps\common\Machine for Pigs`。它只會新增檔案。
    3. 啟動`aamfp_enhanced.exe`。第一次啟動時，它會依照你的遊戲檔案自行完成設定。

若要從Steam啟動，請開啟遊戲的**內容 > 啟動選項**並貼上：

```
"C:\Program Files (x86)\Steam\steamapps\common\Machine for Pigs\aamfp_enhanced.exe" %command%
```

（請換成你自己的遊戲資料夾）。AMFP Enhanced執行時，標題選單右下角會顯示一行小小的版本資訊。

## 在macOS上安裝 { #install-on-macos }

Steam上的Mac版遊戲是32位元App，現在的macOS已無法啟動：Steam會顯示警告，但仍會下載遊戲檔案，而AMFP Enhanced只需要這些檔案。請先在Steam安裝遊戲。

=== "GitHub Releases"

    1. 從[最新版本](https://github.com/jackyko1991/amfp-enhanced/releases/latest)下載`AMFP-Enhanced-<版本>-macOS-arm64.zip`。
    2. 把全部內容解壓縮到遊戲資料夾`~/Library/Application Support/Steam/steamapps/common/Machine for Pigs`（在Finder中選擇**前往 > 前往檔案夾**）。它只會新增檔案。
    3. 開啟該處的`AMFP Enhanced.app`。第一次啟動時，它會依照你的遊戲檔案自行完成設定。

=== "Nexus Mods"

    1. 在[Nexus Mods的AMFP Enhanced頁面](https://www.nexusmods.com/amnesiaamachineforpigs/mods/9)開啟**Files**，替macOS檔案選擇**Manual download**。
    2. 把全部內容解壓縮到遊戲資料夾`~/Library/Application Support/Steam/steamapps/common/Machine for Pigs`（在Finder中選擇**前往 > 前往檔案夾**）。它只會新增檔案。
    3. 開啟該處的`AMFP Enhanced.app`。第一次啟動時，它會依照你的遊戲檔案自行完成設定。

第一次開啟時，macOS可能會說無法檢查這個App，因為它不是來自App Store：請在Finder中用雙指按一下該App，選擇**打開**，再按一次**打開**。之後就能正常開啟。按鍵與觸控板請參見[在Mac上遊玩](mac.md)。

### 從Steam啟動 { #start-it-from-steam-on-a-mac }

在Mac上，Steam的**開始遊戲**按鈕會拒絕啟動這款遊戲（「32-bit applications are no longer supported」），加了啟動選項也一樣：遊戲本身的程式是現在的macOS無法執行的32位元檔案。AMFP Enhanced附有一個小工具來解決這個問題：

1. 在遊戲資料夾中，用雙指按一下**AMFP Enhanced - Steam Play.command**，選擇**打開**，再按一次**打開**（只有第一次需要；因為它不是來自App Store，macOS會詢問）。
2. 選擇**Set up**。它會用一個小小的64位元啟動程式取代遊戲的32位元程式，原本的程式保留在`amfp_enhanced/steam_play`。
3. 在Steam按**開始遊戲**：AMFP Enhanced就會啟動，Steam也會把遊玩時間記在這款遊戲上。Steam的第二個選項**Run Settings Launcher**同樣會啟動AMFP Enhanced：舊啟動器的所有設定都在AMFP Enhanced自己的**選項**中。

若要還原，再次開啟同一個檔案並選擇**Undo**。Steam的**驗證遊戲檔案完整性**與遊戲更新也會放回原本的程式；之後再開啟這個檔案即可重新設定。

若你不想更動遊戲的任何檔案，也可以把AMFP Enhanced加入Steam，成為獨立的項目：選擇**遊戲 > 新增非Steam遊戲到我的遊戲庫**，按**瀏覽**，選擇遊戲資料夾中的`AMFP Enhanced.app`（按++cmd+shift+g++可以直接輸入路徑）。

## 檔案放在哪裡 { #what-goes-where }

AMFP Enhanced新增的所有東西都放在遊戲資料夾中自己的`amfp_enhanced`資料夾，只有程式本身放在最上層：

| 遊戲資料夾中的路徑 | 內容 |
|---|---|
| `aamfp_enhanced.exe`（Windows） | Steam與捷徑啟動的啟動器。 |
| `AMFP Enhanced.app`（macOS） | 遊戲本身，所需的程式庫都在裡面。 |
| `AMFP Enhanced - Steam Play.command`（macOS） | 設定（或還原）Steam的開始遊戲按鈕；見[從Steam啟動](#start-it-from-steam-on-a-mac)。 |
| `amfp_enhanced/steam_play/`（macOS） | 64位元啟動程式，以及設定Steam Play後保留的遊戲原本程式。 |
| `amfp_enhanced/bin/`（Windows） | 64位元的遊戲與其程式庫，與原版遊戲同名的32位元檔案分開存放。 |
| `amfp_enhanced/lang/`、`override/` | 新選項的文字，以及它自己的圖片。 |
| `amfp_enhanced/*.cfg`、`lang/base_*`、`lang_main/` | 第一次啟動時依照**你的**遊戲寫出。 |

AMFP Enhanced不附帶任何遊戲內容。

## 存檔與設定 { #saves-and-settings }

存檔、設定與設定檔都與原版遊戲**共用**，所以可以在兩者之間切換。第一次以AMFP Enhanced遊玩的設定檔會從「現代」預設組合開始；它的手把配置會改成「現代」一次，原本的按鍵設定則備份在旁邊的檔案中（`user_keys.pre_enhanced.cfg`）。

!!! note "Steam功能"
    遊戲的原始碼不含任何Steam程式碼，所以Steam覆蓋介面與成就在AMFP Enhanced中無法使用。Steam仍會啟動它、記錄遊玩時間並同步遊戲檔案。

## 移除 { #remove-it }

刪除你解壓縮的內容：`aamfp_enhanced.exe`（Windows）或`AMFP Enhanced.app`與`AMFP Enhanced - Steam Play.command`（macOS），以及`amfp_enhanced`資料夾。在設定過Steam Play的Mac上，請先開啟Steam Play檔案並選擇**Undo**。若設定過Steam啟動選項，也一併清除。遊戲就會恢復原狀。

## 從建置安裝（開發者） { #from-a-build-developers }

從原始碼建置後（[建置](../dev/build.md)），用[pixi](https://pixi.sh)安裝；在Windows上它也會建立桌面與開始選單捷徑：

```
pixi run install-enhanced --game "<遊戲資料夾>"
pixi run install-enhanced --game "<遊戲資料夾>" --uninstall
```

在macOS上請先執行`pixi run bundle-macos`。`pixi run package-release`會做出與正式版本相同的壓縮檔。

## 其他平台 { #other-platforms }

**Linux（x86-64）。**遊戲可以建置與執行：能進入第一張地圖，畫面與聲音正常。遊玩測試進行中，尚無正式版本檔案。開發者可以用[開發執行器](../dev/dev-runner.md)啟動。
