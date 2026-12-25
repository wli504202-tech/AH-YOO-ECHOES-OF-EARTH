# AH YOO~ : ECHOES OF EARTH（阿柚：地球的回聲）

PC 原生 EXE 劇情音樂遊戲。C++17 + raylib 5.5（原生 OpenGL），
不用 HTML/CSS/JS、Electron、Tauri、WebView、Godot 或網頁包裝。

## 內容（v0.3.1：音樂匯入 + UI 照圖重寫）
- v0.3.1 音樂：32 首來源檔（MP4+Opus）轉碼 OGG Vorbis 匯入，BGM A01–A05
  淡入淡出、歌曲真音訊時鐘；第 1 章 B01–B06（及全部非系統曲）onset 真分析
  產 EASY/NORMAL/HARD 譜面，實測長度/BPM 見 data/analysis_report.json；
  真頭像圓形裁切換上（啟動/大廳/帳號頁）
- v0.3.1 UI：逐畫面照 previews/phase2/01–10 重寫（背景用預覽圖裁切處理、
  假資料擦除後程式覆蓋真資料），10 張並排對照圖 qa/phase4/compare-01..10.jpg，
  5 種解析度 letterbox 抽查通過；Google 登入入口大廳右上、帳號頁四色 G 按鈕
## 內容（v0.3.0：第1+2+3階段）
- v0.3.0 解析度修復：虛擬畫布 1920×1080 letterbox 等比縮放貼合任何視窗/螢幕
  （1280×720/1920×1080/2560×1080 超寬/1024×768/800×600 全部完整不裁切），
  每次開啟自動適配螢幕、舊存檔壞掉的顯示設定自動重置；
  改解析度/全螢幕跳「保留此設定？」10 秒確認，沒確認自動回復
- v0.3.0 UI 照已確認預覽圖（previews/phase2/01–08）：大廳金色星環+13 圓形
  玻璃按鈕+ASTRA 右側立繪、設定左分類、模組 4 欄格狀（第一格新增模組）、
  模組選歌左全高大圖右半圓選單、商店左分類中商品卡右寶箱+符文石板；
  假資料（Lv.48/12580/版本 1.4.2 等）全改程式即時真資料
- v0.3.0 F3 開發者模式：大廳按 F3 → 確認 → 黑屏載入（加載中/啟動開發者
  模式中/設定中/成功）→ 選模組歌曲遊玩或畫譜編輯（點擊 TAP/滑動 FLICK/
  拖曳 TRACE/長按 HOLD/E+點擊 DODGE），右上「測試」重播剛做的動作、
  「確認歌譜」進度條存回 mod/<音樂>/song.json；ESC 退出編輯、再 ESC 退出
  開發者模式。DODGE 是不需要點擊的音符，玩家點擊扣 50 分 + MISS+1
- v0.3.0 Google 登入綁定：本機 127.0.0.1 loopback + 網站 #/outh-account
  轉接頁（PKCE S256）→ 一次性 code → /api/outh-account/exchange 交換 profile
  → 回遊戲顯示名稱/頭像（可改名稱）→ 雲端存檔同步（ahyoo-cloud Worker，
  優先 /game/data 專用端點，未部署更新時合併進 /data 的 echoesGame 欄位
  並保留網站資料）；防改數據：本地 checksum+合理範圍檢查、雲端為準覆蓋、
  99999999/inf/未知解鎖拒絕。Worker 更新檔 cloud/worker-game-update.js
  （貼到 ahyoo-cloud 取代舊程式碼後部署，網站 /data 與 outh 行為不變）
- v0.3.0 商店經濟：金幣+鑽石雙貨幣；金幣買滑鼠皮膚/判定特效/符號圖片/
  擴充包（買了真的套用游標顏色/特效顏色/判定門符號）；鑽石 30 抽寶箱
  （開箱動畫，獎勵含金幣堆使用 +5000、金幣、鑽石、符文升級）；
  符文 I/II/III/IIII/V/VI/VII 最高 7 級、最多裝備 3 個，真有效果：
  金幣符文演奏金幣 +5%/級、鑽石符文鑽石掉落 +2%/級、
  判定符文判定窗口 +3ms/級、星光符文金幣與經驗 +2%/級
- v0.2.0 內容如下
- 啟動品牌畫面 → 主標題 → 圓形星環大廳（13 個圓形按鈕：開始遊戲/故事模式/
  劇情/任務/季節/模組/商店/活動/收藏/成就/自由遊玩/設定/回報，全部真功能）
- 章節選擇 4 入口：第一章（彩色已開放）、第二/三章（灰階鎖定）、
  第四「遊玩更多」（彩色已開放，E01–E09 額外歌曲）
- 第一章選歌/難度（EASY/NORMAL/HARD）/音符速度；「遊玩更多」左封面右選單，
  封面圖歌名在圖內左下，缺圖時程式備援顯示（深色底＋線條符號＋歌名）
- 八方星環玩法：TAP/HOLD/TRACE/FLICK/BURST/DODGE/SKY，
  真音訊時鐘判定 PERFECT/GREAT/GOOD/BAD/MISS、COMBO、分數、暫停/重開
- 結算（評級 SSS–D、FULL COMBO / ALL PERFECT）、存檔（備份＋checksum 損毀保護，
  Windows 放 %APPDATA%\AHYOO\EchoesOfEarth，不放安裝目錄）
- 設定完整版（解析度 720p–4K、全螢幕、30/60/120 FPS、畫質、垂直同步、
  主/BGM/歌曲/介面/判定/語音音量、判定偏移、音符速度、滑鼠靈敏度、介面縮放、
  語言繁中/English、10 個鍵位可改、存檔備份/還原/開啟資料夾/重置，全部生效存檔）
- 故事模式（章節+每首劇情對話）、劇情回顧（B01–B06）、每日任務、季節活動
  （單機判定領獎）、商店、活動、收藏、成就、回報（本機檔案）
- 模組系統（學 FNF）：新增模組選資料夾/ZIP 或拖放安裝（自動解壓、成功/失敗提示）、
  金色光圈放大進右側半圓形選歌（左 picture 歌名在圖左下、右顯示製作人/BPM/
  Lua 有無/難度/時長，↑↓/滾輪/Enter）、圓形縮起→載入→點擊開始→音樂+譜面+Lua
- 真 Lua 5.4（third_party/lua-5.4.7 vendor）：onCreate/onUpdate/onBeatHit/
  onStepHit/onNoteHit/onMiss、歌詞文字、畫面移動/縮放/裁切、震動、閃光、
  真移動/縮放 OS 視窗；錯誤顯示不當掉；模組做法見 MODDING.md，範例 mods/example-mod
- 圖示全為細線邊框符號，無表情符號；UI 文字由程式即時繪製（繁中子集字型）

## 資產管線
- 音樂：`assets/music/<ID>.ogg`（A01–E09，共 32 首；E09 檔案實際在來源 D 資料夾）
  來源檔副檔名雖為 .mp3，實際為 MP4 容器 + Opus 編碼（48kHz，raylib 無法直接播），
  2026-12-25 使用者知情允許後下載，ffmpeg 轉碼 OGG Vorbis q6（只換編碼不改內容），
  原檔保留 `assets/music_original/`（不進安裝程式）。C01 原檔尾端有重複封包段
  （pts 174.91→67.99），轉碼時裁至容器長度 174.93s。32 首已真分析
  （onset/BPM/長度見 data/analysis_report.json），BGM A01–A05 接上淡入淡出
- 譜面：`assets/beatmaps/<ID>_<easy|normal|hard>.txt`（草案，須人工實測調整）
- 封面：`assets/covers/<ID>.png`（歌名烘焙在圖內左下；生成須經使用者確認額度）
- 背景：`assets/images/`（由已確認預覽圖處理，假資料已覆蓋，UI 由程式繪製）
- 頭像：`assets/images/avatar_circle.png`（正式版換使用者真頭像）
- 「ah yoo~」聲音：`assets/voice/`（使用者尚未提供，不合成假聲音）

## 建置
Linux QA 版：
```sh
cmake -S . -B build/linux && cmake --build build/linux -j4
./build/linux/EchoesOfEarth --selftest
xvfb-run ./build/linux/EchoesOfEarth --screenshot lobby lobby.png
```
Windows x64（mingw-w64 交叉編譯）：
```sh
cmake -S . -B build/windows -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake
cmake --build build/windows -j4
```
安裝程式（NSIS；選位置後自動加「AH YOO~ - ECHOES OF EARTH」資料夾，
含桌面捷徑與解除安裝）：
```sh
mkdir -p dist/stage && cp build/windows/EchoesOfEarth.exe dist/stage/
cp -r assets dist/stage/
cd installer && makensis installer.nsi
```

## 工具
- `tools/make_assets.py` — 預覽圖處理＋繁中字型子集化
- `tools/make_phase3_assets.py` — phase2 預覽圖裁切乾淨素材（ASTRA/寶箱/商品卡）
- `tools/import_music.py` — 一鍵匯入音樂（ID/歌名/A-E 資料夾對應）+ 分析 + 產譜
- `tools/make_beatmaps.py` — 真音訊分析：spectral-flux onset + 自相關測 BPM
  （標示 BPM 僅作八度消歧先驗），產 EASY/NORMAL/HARD 譜面 + data/analysis_report.json
- `tools/test_analysis_pipeline.py` — 合成音驗證分析管線（已知 BPM 對照）
- `tools/make_example_mod.py` — 重建範例模組 mods/example-mod（+ .zip）
- `tools/make_fonts.py` — 重建繁中字型子集（加 UI 文字後必跑）
- `tools/gen_songs_header.py` — 由 data/songs.json 產生 src/songs_data.h
