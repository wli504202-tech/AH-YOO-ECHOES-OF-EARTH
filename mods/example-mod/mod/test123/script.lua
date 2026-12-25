-- 範例模組 Lua：歌詞 + 畫面移動/縮放/裁切（FNF 式效果）
-- 完整 API 請看 MODDING.md
function onCreate()
    makeText("lyric", "測試123 · 範例模組", 960, 150, 52)
    setTextColor("lyric", 238, 242, 255, 255)
end

function onBeatHit(beat)
    if beat % 8 == 0 then
        setText("lyric", "跟著星環一起跳！ beat " .. beat)
    elseif beat % 8 == 4 then
        setText("lyric", "Lua 可以改歌詞、移動畫面、震動螢幕")
    end
    -- 每 16 拍把畫面左右晃一次
    if beat % 16 == 8 then
        setViewOffset(36, 0)
    elseif beat % 16 == 12 then
        setViewOffset(-36, 0)
    elseif beat % 16 == 0 then
        setViewOffset(0, 0)
        setViewScale(1.0)
        setClip(0, 0, 0, 0)
    end
    if beat == 32 then setViewScale(1.12) end      -- 放大
    if beat == 40 then setClip(0.18, 0, 0, 0) end  -- 只顯示右邊
    if beat == 48 then setClip(0, 0.18, 0, 0) end  -- 只顯示左邊
end

function onNoteHit(judge, dir)
    if judge == "PERFECT" then
        -- 連擊高時閃一下金光
        if getCombo() > 0 and getCombo() % 20 == 0 then
            flashScreen(255, 220, 130, 0.35)
        end
    end
end

function onMiss(dir)
    shakeScreen(14)
    setText("lyric", "MISS！別放棄，星環還在等你")
end
