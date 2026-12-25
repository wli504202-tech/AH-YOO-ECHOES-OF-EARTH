#!/usr/bin/env python3
"""Build the bundled example mod (mods/example-mod + mods/example-mod.zip).

Art is drawn programmatically (line-art star ring, no AI image generation);
audio is a short synthesized arpeggio so the mod plays out of the box.
Song title is baked into picture.png lower-left, per the mod spec.
"""
import json, math, pathlib, struct, subprocess, wave, zipfile
from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
MOD = ROOT / "mods" / "example-mod"
SONG_DIR = MOD / "mod" / "test123"  # ASCII paths: NSIS segfaults on CJK filenames
SONG_DIR.mkdir(parents=True, exist_ok=True)

FONT_CANDIDATES = [
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc",
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
]
def font(size):
    for p in FONT_CANDIDATES:
        if pathlib.Path(p).exists():
            try:
                return ImageFont.truetype(p, size, index=3)
            except Exception:
                pass
    return ImageFont.load_default()

def star_ring(draw, cx, cy, r, gold=(232, 201, 138), cyan=(150, 225, 255)):
    for rr, col, w in [(r, gold, 5), (r * 0.82, cyan, 3), (r * 1.18, (168, 140, 255), 2)]:
        draw.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], outline=col, width=w)
    for i in range(8):
        a = -math.pi / 2 + i * math.pi / 4
        x, y = cx + math.cos(a) * r, cy + math.sin(a) * r
        draw.ellipse([x - 16, y - 16, x + 16, y + 16], outline=gold, width=4)
    pts = []
    for i in range(8):
        a = -math.pi / 2 + i * math.pi / 4
        rr = r * 0.42 if i % 2 == 0 else r * 0.14
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
    draw.polygon(pts, outline=(238, 242, 255), width=6)

# icon.png 512x512
img = Image.new("RGB", (512, 512), (14, 16, 44))
d = ImageDraw.Draw(img)
for i in range(90):
    x, y = (i * 173) % 512, (i * 97) % 512
    d.ellipse([x, y, x + 3, y + 3], fill=(200, 215, 255))
star_ring(d, 256, 256, 150)
img.save(MOD / "icon.png")

# picture.png: ASTRA art from the user-approved preview 04, song title
# baked into lower-left (part of the image, per mod spec). Falls back to
# programmatic star-ring art if the preview is not present.
preview = ROOT / "previews" / "phase2" / "04-mod-song-select.webp"
if preview.exists():
    img = Image.open(preview).convert("RGB").resize((1920, 1080), Image.LANCZOS)
    img = img.crop((0, 0, 1015, 1080))  # left picture incl. baked 測試123
else:
    img = Image.new("RGB", (1280, 720), (16, 12, 48))
    d = ImageDraw.Draw(img)
    for i in range(220):
        x, y = (i * 211) % 1280, (i * 131) % 720
        d.ellipse([x, y, x + 3, y + 3], fill=(190, 210, 255))
    star_ring(d, 880, 300, 190)
    d.rectangle([0, 520, 1280, 720], fill=(8, 8, 28))
    d.line([0, 520, 1280, 520], fill=(232, 201, 138), width=3)
    d.text((48, 548), "測試123", font=font(76), fill=(238, 242, 255))
    d.text((50, 640), "EXAMPLE MOD · ah yoo~", font=font(34), fill=(150, 225, 255))
img.save(SONG_DIR / "picture.png")

# audio: 32s synthesized arpeggio at 120 BPM (original example content)
BPM, DUR, SR = 120, 32, 44100
scale = [523.25, 587.33, 659.25, 783.99, 880.0, 783.99, 659.25, 587.33]
beat = 60.0 / BPM
frames = []
for i in range(SR * DUR):
    t = i / SR
    step = int(t / (beat / 2))
    f = scale[step % len(scale)]
    env = math.exp(-((t % (beat / 2)) * 6))
    bass = 130.81 if int(t / beat) % 2 == 0 else 98.0
    v = 0.34 * env * math.sin(2 * math.pi * f * t) \
        + 0.20 * math.sin(2 * math.pi * bass * t) \
        + (0.12 * math.exp(-((t % beat) * 30)) * math.sin(2 * math.pi * 60 * t))
    frames.append(struct.pack("<h", int(max(-1, min(1, v)) * 30000)))
wav_path = SONG_DIR / "test123.wav"
with wave.open(str(wav_path), "wb") as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes(b"".join(frames))
# ship as ogg (much smaller installer); fall back to wav if ffmpeg missing
try:
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", str(wav_path),
                    "-c:a", "libvorbis", "-q:a", "5", str(SONG_DIR / "test123.ogg")],
                   check=True)
    wav_path.unlink()
except Exception:
    pass

# chart: notes on the arpeggio grid, directions walking the ring
notes = []
dirs = [0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 2, 1]
t, i = 2.0, 0
while t < DUR - 2:
    typ = "TAP"
    dur = 0
    if i % 16 == 14:
        typ, dur = "HOLD", 0.9
    elif i % 16 == 7:
        typ = "FLICK"
    elif i % 32 == 23:
        typ = "SKY"
    notes.append({"time": round(t, 3), "dir": dirs[i % len(dirs)],
                  "type": typ, "duration": dur})
    t += beat if i % 4 else beat / 2
    i += 1
(SONG_DIR / "song.json").write_text(json.dumps({
    "name": "測試123", "author": "ah yoo~", "bpm": BPM,
    "difficulty": "困難", "duration": DUR, "notes": notes,
}, ensure_ascii=False, indent=2), encoding="utf-8")

(SONG_DIR / "script.lua").write_text('''-- 範例模組 Lua：歌詞 + 畫面移動/縮放/裁切（FNF 式效果）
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
''', encoding="utf-8")

(MOD / "game.json").write_text(json.dumps({
    "name": "範例模組 Example Mod",
    "description": "官方範例：照這個結構就能做自己的模組，含 Lua 歌詞與畫面效果",
    "author": "ah yoo~",
}, ensure_ascii=False, indent=2), encoding="utf-8")

zip_path = ROOT / "mods" / "example-mod.zip"
with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as z:
    for p in sorted(MOD.rglob("*")):
        if p.is_file():
            z.write(p, p.relative_to(ROOT / "mods"))
print("example mod:", MOD, "notes:", len(notes))
print("zip:", zip_path, zip_path.stat().st_size, "bytes")
