# C++ 參考資料

C++ 參考資料由 Doxygen 從本分支**新增**的標頭檔產生：也就是第一段註解以 `AMFP-2026:` 開頭的檔案。只帶有
標記改動的原有引擎檔案不列入，讓參考資料聚焦在新程式碼，而不是整個引擎。

<p>{{ api("cpp/files.html", "開啟 C++ 參考資料", code=False) }} &nbsp;·&nbsp;
{{ api("cpp/globals.html", "所有函式與常數", code=False) }} &nbsp;·&nbsp;
{{ api("cpp/annotated.html", "類別與結構", code=False) }}</p>

這些標頭檔大多是*純*的：輸入輸出都是單純的數值，不含引擎型別，並各自在 `tests/cpp` 中有測試檔。見
[架構](../dev/architecture.md#the-shape-of-a-change)。

## 舒適 { #comfort }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/_lux_comfort_8h.html", "LuxComfort.h") }} | 舒適數值、內建設定檔（原版、減弱、舒適）、數值限制與判斷。 |
| {{ api("cpp/_lux_comfort_cam_8h.html", "LuxComfortCam.h") }} | 鏡頭端：視野、縮放脈衝限制、傾斜、受擊晃動上限、強制轉向速度上限。 |
| {{ api("cpp/_lux_comfort_body_8h.html", "LuxComfortBody.h") }} | 身體與手部模型：提燈擺動、手臂延遲。 |
| {{ api("cpp/_lux_comfort_fx_8h.html", "LuxComfortFx.h") }} | 畫面效果：震動、拖影、放射狀模糊，以及邊緣變暗提示。 |
| {{ api("cpp/_lux_scripted_motion_8h.html", "LuxScriptedMotion.h") }} | 早期的「劇情鏡頭效果」設定（完整、減弱、關閉），舊設定檔轉換到舒適設定檔時仍會讀取。 |

## 預設組合與選項 { #presets-and-options }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/_lux_presets_8h.html", "LuxPresets.h") }} | 原版與現代預設組合、HUD 文字大小，以及判斷「自訂」。 |
| {{ api("cpp/_lux_video_mode_list_8h.html", "LuxVideoModeList.h") }} | 解析度清單去除重複。 |
| {{ api("cpp/_lux_version_text_8h.html", "LuxVersionText.h") }} | 標題選單上的版本資訊。 |

## 引導、提示與 HUD { #guidance-hints-and-hud }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/_lux_guidance_8h.html", "LuxGuidance.h") }} | 引導等級：目標提示行與卡關提醒。 |
| {{ api("cpp/_lux_keywords_8h.html", "LuxKeywords.h") }} | 線索字詞：在拉丁文字與 CJK 文字中比對。 |
| {{ api("cpp/_lux_keyword_text_8h.html", "LuxKeywordText.h") }} | 繪製一行文字並替線索字詞上色。 |
| {{ api("cpp/_lux_journal_toast_8h.html", "LuxJournalToast.h") }} | 短暫出現的新提示／新筆記提示列。 |
| {{ api("cpp/_lux_context_controls_8h.html", "LuxContextControls.h") }} | 依玩家狀態與焦點決定要顯示哪個按鍵提示。 |

## 手把與輸入 { #gamepad-and-input }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/_lux_pad_layout_8h.html", "LuxPadLayout.h") }} | 經典與現代手把配置。 |
| {{ api("cpp/_lux_pad_look_8h.html", "LuxPadLook.h") }} | 搖桿死區、視角曲線與加速。 |
| {{ api("cpp/_lux_pad_glyphs_8h.html", "LuxPadGlyphs.h") }} | 選單按鈕上的手把圖示，只在使用手把時顯示。 |
| {{ api("cpp/_lux_input_mode_8h.html", "LuxInputMode.h") }} | 玩家最後使用的是哪種裝置。 |
| {{ api("cpp/_lux_profile_pad_8h.html", "LuxProfilePad.h") }} | 以手把操作設定檔視窗。 |
| {{ api("cpp/_lux_mouse_look_8h.html", "LuxMouseLook.h") }} | 與解析度無關的滑鼠視角。 |
| {{ api("cpp/_lux_story_skip_8h.html", "LuxStorySkip.h") }} | 按兩次的劇情跳過。 |

## 存檔與讀取 { #saves-and-loading }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/_lux_auto_save_8h.html", "LuxAutoSave.h") }} | 自動存檔等級、安全時機、存檔種類、要保留幾個自動存檔。 |
| {{ api("cpp/_lux_load_progress_8h.html", "LuxLoadProgress.h") }} | 讀取百分比。 |
| {{ api("cpp/_lux_preload_8h.html", "LuxPreload.h") }} | 要預先讀取哪些地圖與資料夾。 |
| {{ api("cpp/_lux_preloader_8h.html", "LuxPreloader.h") }} | 背景讀取執行緒。 |

## 畫面與路徑 { #display-and-paths }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/_lux_gui_aspect_8h.html", "LuxGuiAspect.h") }} | 寬螢幕上的 GUI 畫布寬度。 |
| {{ api("cpp/_lux_init_config_path_8h.html", "LuxInitConfigPath.h") }} | 選用 `amfp_enhanced/main_init.cfg`。 |
| {{ api("cpp/_lux_game_root_8h.html", "LuxGameRoot.h") }} | Windows 執行檔的工作資料夾。 |
| {{ api("cpp/_lux_fs_path_8h.html", "LuxFsPath.h") }} | 各平台 C++ 串流使用的檔案路徑。 |

## 引擎（HPL2） { #engine-hpl2 }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/_word_wrap_8h.html", "WordWrap.h") }} | 可替換寬度與斷行規則的自動換行（支援 CJK）。 |
| {{ api("cpp/_lang_text_decode_8h.html", "LangTextDecode.h") }} | 解碼 `.lang` 文字：完整 UTF-8 或原版的兩位元組路徑。 |
| {{ api("cpp/_shadow_map_sizes_8h.html", "ShadowMapSizes.h") }} | 依設定與光源決定陰影貼圖大小，含更銳利的等級。 |
| {{ api("cpp/_mesh_loader_ufbx_8h.html", "MeshLoaderUfbx.h") }} | ufbx `.FBX` 載入器。 |
| {{ api("cpp/_fbx_decompose_8h.html", "FbxDecompose.h") }} | 依原版載入器的方式分解骨骼變換。 |
| {{ api("cpp/_fbx_anim_times_8h.html", "FbxAnimTimes.h") }} | 依原版載入器的方式處理動畫關鍵影格時間。 |

## 開發 { #development }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/_lux_dev_bridge_8h.html", "LuxDevBridge.h") }} | 開發橋接（未開啟時不運作）。見[開發執行器](../dev/dev-runner.md#the-dev-bridge)。 |
| {{ api("cpp/_lux_dev_bridge_parse_8h.html", "LuxDevBridgeParse.h") }} | 解析橋接指令。 |

## Rust 函式庫的 C 介面 { #c-interface-of-the-rust-library }

| 標頭檔 | 內容 |
|---|---|
| {{ api("cpp/hpl__cjk__text_8h.html", "hpl_cjk_text.h") }} | 由 cbindgen 產生；見 [Rust 參考資料](rust.md)。 |

在本機以 `pixi run -e docs docs-api` 建置；頁面會產生在 `build/docs-api/cpp`。
