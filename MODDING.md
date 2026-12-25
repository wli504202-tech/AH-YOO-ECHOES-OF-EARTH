# 模組製作說明（超簡單版）

《AH YOO~ : ECHOES OF EARTH》模組學 FNF 的做法：**一個資料夾就是一個模組**，
壓成 ZIP 或直接把資料夾拖進遊戲視窗就能安裝。

## 1. 資料夾結構

```
我的模組名稱/
  icon.png                  ← 模組圖片（列表上顯示，建議 512×512）
  game.json                 ← 模組名稱、說明、製作人
  mod/
    音樂名稱/               ← 資料夾叫什麼，選單就顯示什麼（例如「123」）
      song.json             ← 歌譜（音符時間/方向/類型）
      picture.png           ← 選歌時左邊的大圖（建議 1280×720）
      音樂名稱.mp3          ← 音樂檔（支援 mp3 / ogg / wav / flac）
      script.lua            ← 可選：Lua 螢幕動畫（歌詞、畫面移動…）
    另一首歌/
      song.json
      picture.png
      另一首歌.ogg
```

容忍的變體（讀不到的欄位會用合理預設並在安裝時提醒）：

- 只有一首歌時，`song.json` / `picture.png` / 音樂檔可以直接放在模組根目錄。
- 歌曲容器也可以叫 `songs/`，或歌曲資料夾直接放在模組根目錄。
- 缺 `game.json` → 用資料夾名稱；缺 `icon.png` / `picture.png` → 程式備援顯示，不會當掉。

`picture.png` 的**歌名請做在圖片左下角、是圖片的一部分**（不要另外加文字），
這樣圖片載入失敗時也不會出現怪怪的外加文字。

## 2. game.json

```json
{
  "name": "我的模組",
  "description": "模組說明，會顯示在模組列表",
  "author": "ah yoo~"
}
```

## 3. song.json（歌譜）

```json
{
  "name": "測試123",
  "author": "ah yoo~",
  "bpm": 123,
  "difficulty": "困難",
  "duration": 83,
  "offset": 0,
  "notes": [
    { "time": 1.0, "dir": 0, "type": "TAP" },
    { "time": 1.5, "dir": 2, "type": "HOLD", "duration": 0.8 },
    [2.0, 4, "SKY"]
  ]
}
```

- `time`：音符到達判定環的時間（秒，以音樂開始為 0）。`offset` 可整體平移。
- `dir`：八方星環方向 0–7（0=上，順時針：右上、右、右下、下、左下、左、左上）。
- `type`：`TAP` / `HOLD`（長按，配 `duration` 秒）/ `TRACE` / `FLICK` /
  `BURST`（連打，配 `burst` 次數）/ `DODGE`（不要按）/ `SKY`（空白鍵）。
- 音符也可以寫成陣列 `[time, dir, "TYPE", duration, burst]`，編譜更短。
- 選歌畫面右邊會顯示：音樂名稱、製作人、BPM、是否有 Lua 螢幕顯示動畫、
  難度、時長（`duration` 秒，沒寫會自動量音樂/譜面長度）。

## 4. script.lua（可選，Lua 5.4）

跟 FNF 一樣，遊戲會呼叫這些函式（全部可選，不寫也沒關係）：

```lua
function onCreate() end              -- 歌曲開始前
function onUpdate(elapsed) end       -- 每幀（elapsed 秒）
function onBeatHit(beat) end         -- 每拍（依 song.json 的 bpm）
function onStepHit(step) end         -- 每 1/4 拍
function onNoteHit(judge, dir) end   -- 打中音符（judge = "PERFECT" 等）
function onMiss(dir) end             -- 漏掉音符
```

可用 API：

| 函式 | 說明 |
|---|---|
| `makeText(id, text, x, y, size)` | 建立文字（1920×1080 座標，置中顯示） |
| `setText(id, text)` | 改文字（歌詞就用這個） |
| `setTextColor(id, r, g, b, a)` | 文字顏色 |
| `removeText(id)` | 移除文字 |
| `setViewOffset(x, y)` | 移動整個遊戲畫面（像素） |
| `setViewScale(s)` | 縮放遊戲畫面（1 = 正常，0.2–3） |
| `setClip(left, right, top, bottom)` | 裁切畫面（0–0.9，只顯示左/右邊等效果） |
| `shakeScreen(amount)` | 螢幕震動 |
| `flashScreen(r, g, b, alpha)` | 閃光 |
| `moveWindow(dx, dy)` | 真的移動遊戲視窗（相對原始位置，結束自動還原） |
| `resizeWindow(factor)` | 真的縮放遊戲視窗（0.4–1.5，結束自動還原） |
| `getSongTime()` / `getCombo()` / `getScore()` | 讀取遊戲狀態 |
| `debugPrint(text)` | 在畫面上方顯示除錯文字 |

Lua 錯誤會顯示在畫面下方紅條，**不會讓遊戲當掉**。
安全限制：模組 Lua 不能讀寫檔案、不能執行外部程式（沒有 io/os）。

範例請看 `mods/example-mod/mod/test123/script.lua`（歌詞＋畫面晃動/放大/裁切）。

## 5. 安裝模組

三種方法，成功會顯示「安裝成功」，失敗會跳提示講原因：

1. 把模組 **ZIP 或資料夾直接拖進遊戲視窗**。
2. 大廳 →「模組」→「新增模組」→ 選資料夾或 ZIP。
3. 把模組資料夾手動放進模組資料夾（模組頁有顯示路徑，
   Windows 在 `%APPDATA%\AHYOO\EchoesOfEarth\mods`，解除安裝遊戲不會刪掉模組）。

點模組圖片後會金色光圈放大、滑出右側半圓形選歌選單；
`↑` `↓` 或滑鼠滾輪選擇，`Enter` 或點擊開始遊戲。
開始後畫面圓形縮起 → 載入畫面 → 點擊開始才播音樂＋譜面＋Lua。
