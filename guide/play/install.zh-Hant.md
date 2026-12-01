# 安裝

AMFP Enhanced會安裝在原版遊戲**旁邊**。它從不取代或修改遊戲的任何檔案；移除後，遊戲會完全恢復原狀。

## 需要準備 { #what-you-need }

- 已安裝的《失憶症：豬玀機器》，Steam或GOG版皆可。
- 64位元的Windows電腦。（Linux與macOS版本已能建置，但還不能遊玩，請見[其他平台](#other-platforms)。）
- AMFP Enhanced的建置檔。目前還沒有正式發行版：請自行建置（[建置](../dev/build.md)），或從專案GitHub Actions最近一次成功的執行中下載Windows版。
- [pixi](https://pixi.sh)，用來以正確的Python執行安裝程式。

## 在Windows上安裝 { #install-on-windows }

1. 在AMFP Enhanced資料夾開啟終端機。
2. 安裝到你的遊戲資料夾（請換成你自己的路徑）：

    ```
    pixi run install-enhanced --game "D:\SteamLibrary\steamapps\common\Machine for Pigs"
    ```

3. 若要從Steam啟動，請開啟遊戲的**內容 > 啟動選項**，貼上安裝程式印出的那一行，例如：

    ```
    "D:\SteamLibrary\steamapps\common\Machine for Pigs\aamfp_enhanced.exe" %command%
    ```

    安裝程式也會建立桌面與開始選單捷徑（加上`--no-shortcuts`可省略）。

這樣就完成了。照常啟動遊戲；AMFP Enhanced執行時，標題選單右下角會顯示一行小小的版本資訊。

## 檔案放在哪裡 { #what-goes-where }

AMFP Enhanced新增的一切都放在遊戲資料夾內它自己的`amfp_enhanced`資料夾，只有一個小小的啟動器放在最上層：

| 遊戲資料夾中的路徑 | 用途 |
|---|---|
| `aamfp_enhanced.exe` | Steam與捷徑啟動的啟動器。 |
| `amfp_enhanced\bin\` | 64位元的遊戲本體及其所需函式庫，與原版同名的32位元檔案分開存放。 |
| `amfp_enhanced\*.cfg` | 它自己的設定檔，由你安裝的遊戲檔案產生。 |
| `amfp_enhanced\lang\` | 遊戲文字檔的副本，以及新選項的英文文字。 |

安裝程式從**你自己的**遊戲產生設定檔：AMFP Enhanced不附帶任何遊戲內容。

## 存檔與設定 { #saves-and-settings }

存檔、設定與設定檔都和原版遊戲**共用**，兩者可以來回切換。第一次用AMFP Enhanced遊玩的設定檔會從「現代」預設組合開始；它的手把配置會改成「現代」一次，原本的按鍵設定則備份在旁邊的檔案（`user_keys.pre_enhanced.cfg`）。

!!! note "Steam功能"
    遊戲原始碼中沒有任何Steam程式碼，因此AMFP Enhanced無法使用Steam浮層與成就。Steam仍能啟動它、記錄遊玩時數，並同步遊戲檔案。

## 移除 { #remove-it }

執行同一個指令並加上`--uninstall`：

```
pixi run install-enhanced --game "D:\SteamLibrary\steamapps\common\Machine for Pigs" --uninstall
```

只會移除它新增、而且沒被改動過的檔案。之後再清掉Steam的啟動選項即可。

## 其他平台 { #other-platforms }

**Linux（x86-64）。**遊戲可以建置與執行：能進入第一張地圖，畫面與聲音正常。遊玩測試進行中，尚無安裝程式。開發者可以用[開發執行器](../dev/dev-runner.md)啟動。

**macOS（Apple Silicon）。**遊戲能原生建置於Apple Silicon，並通過所有單元測試；`pixi run bundle-macos`可以把它打包成獨立的App。目前還沒有實際遊玩過：Mac版遊戲的資料放在哪裡、要如何安裝在旁邊，都還在研究中。
