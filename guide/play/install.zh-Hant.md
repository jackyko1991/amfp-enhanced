# 安裝

AMFP Enhanced 會安裝在原版遊戲**旁邊**。它從不取代或修改遊戲的任何檔案；移除後，遊戲會完全恢復
原狀。

## 需要準備 { #what-you-need }

- 已安裝的《失憶症：豬玀機器》，Steam 或 GOG 版皆可。
- 64 位元的 Windows 電腦。（Linux 與 macOS 版本已能建置，但還不能遊玩，請見
  [其他平台](#other-platforms)。）
- AMFP Enhanced 的建置檔。目前還沒有正式發行版：請自行建置（[建置](../dev/build.md)），或從專案
  GitHub Actions 最近一次成功的執行中下載 Windows 版。
- [pixi](https://pixi.sh)，用來以正確的 Python 執行安裝程式。

## 在 Windows 上安裝 { #install-on-windows }

1. 在 AMFP Enhanced 資料夾開啟終端機。
2. 安裝到你的遊戲資料夾（請換成你自己的路徑）：

    ```
    pixi run install-enhanced --game "D:\SteamLibrary\steamapps\common\Machine for Pigs"
    ```

3. 若要從 Steam 啟動，請開啟遊戲的**內容 > 啟動選項**，貼上安裝程式印出的那一行，例如：

    ```
    "D:\SteamLibrary\steamapps\common\Machine for Pigs\aamfp_enhanced.exe" %command%
    ```

    安裝程式也會建立桌面與開始選單捷徑（加上 `--no-shortcuts` 可省略）。

這樣就完成了。照常啟動遊戲；AMFP Enhanced 執行時，標題選單右下角會顯示一行小小的版本資訊。

## 檔案放在哪裡 { #what-goes-where }

AMFP Enhanced 新增的一切都放在遊戲資料夾內它自己的 `amfp_enhanced` 資料夾，只有一個小小的啟動器
放在最上層：

| 遊戲資料夾中的路徑 | 用途 |
|---|---|
| `aamfp_enhanced.exe` | Steam 與捷徑啟動的啟動器。 |
| `amfp_enhanced\bin\` | 64 位元的遊戲本體及其所需函式庫，與原版同名的 32 位元檔案分開存放。 |
| `amfp_enhanced\*.cfg` | 它自己的設定檔，由你安裝的遊戲檔案產生。 |
| `amfp_enhanced\lang\` | 遊戲文字檔的副本，以及新選項的英文文字。 |

安裝程式從**你自己的**遊戲產生設定檔：AMFP Enhanced 不附帶任何遊戲內容。

## 存檔與設定 { #saves-and-settings }

存檔、設定與設定檔都和原版遊戲**共用**，兩者可以來回切換。第一次用 AMFP Enhanced 遊玩的設定檔會從
「現代」預設組合開始；它的手把配置會改成「現代」一次，原本的按鍵設定則備份在旁邊的檔案
（`user_keys.pre_enhanced.cfg`）。

!!! note "Steam 功能"
    遊戲原始碼中沒有任何 Steam 程式碼，因此 AMFP Enhanced 無法使用 Steam 浮層與成就。Steam 仍能
    啟動它、記錄遊玩時數，並同步遊戲檔案。

## 移除 { #remove-it }

執行同一個指令並加上 `--uninstall`：

```
pixi run install-enhanced --game "D:\SteamLibrary\steamapps\common\Machine for Pigs" --uninstall
```

只會移除它新增、而且沒被改動過的檔案。之後再清掉 Steam 的啟動選項即可。

## 其他平台 { #other-platforms }

**Linux（x86-64）。** 遊戲可以建置與執行：能進入第一張地圖，畫面與聲音正常。遊玩測試進行中，
尚無安裝程式。開發者可以用[開發執行器](../dev/dev-runner.md)啟動。

**macOS（Apple Silicon）。** 遊戲能原生建置於 Apple Silicon，並通過所有單元測試；
`pixi run bundle-macos` 可以把它打包成獨立的 App。目前還沒有實際遊玩過：Mac 版遊戲的資料放在
哪裡、要如何安裝在旁邊，都還在研究中。
