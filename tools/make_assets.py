#!/usr/bin/env python3
"""Build derived assets from the approved preview images + subset fonts.

Preview art is processed so baked-in fake data (player name, fake BPM,
duplicate labels) is covered/darkened; all UI text is drawn by the program.
Cover art (assets/covers/<ID>.png) is generated separately after the user
approves the generation estimate; missing covers use the in-game fallback.
"""
import pathlib
from PIL import Image, ImageFilter, ImageDraw, ImageEnhance

ROOT = pathlib.Path(__file__).resolve().parent.parent
PREV = ROOT / "previews"
OUT = ROOT / "assets" / "images"
OUT.mkdir(parents=True, exist_ok=True)
(ROOT / "assets" / "covers").mkdir(parents=True, exist_ok=True)
(ROOT / "assets" / "fonts").mkdir(parents=True, exist_ok=True)


def load(name):
    return Image.open(PREV / name).convert("RGB")


def blur_region(img, box, radius=26, darken=0.45, feather=90):
    # feathered edges so processed regions blend into the artwork
    region = img.crop(box).filter(ImageFilter.GaussianBlur(radius))
    region = ImageEnhance.Brightness(region).enhance(darken)
    mask = Image.new("L", region.size, 0)
    md = ImageDraw.Draw(mask)
    f = min(feather, region.size[0]//3, region.size[1]//3)
    md.rectangle([f, f, region.size[0]-f, region.size[1]-f], fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(feather/2))
    img.paste(region, box[:2], mask)
    return img


def save(img, name, q=88):
    img.save(OUT / name, quality=q)
    print("wrote", name, img.size)


# Title: keep art, darken lower band where baked logo/text sits (program redraws)
img = load("01-title.webp")
w, h = img.size
blur_region(img, (0, int(h * 0.58), w, h), 30, 0.42, feather=40)
save(img, "bg_title.jpg")

# Lobby v2 (circular menu chosen): blur baked menu (left), fake player info
# (top-right) and fake version text (bottom corners); keep ASTRA sharp.
img = load("02-lobby-v2-circle.webp")
w, h = img.size
blur_region(img, (0, 0, int(w * 0.58), h), 30, 0.5)
blur_region(img, (int(w * 0.58), 0, w, int(h * 0.17)), 42, 0.32, feather=36)
blur_region(img, (0, int(h * 0.86), int(w * 0.45), h), 36, 0.35, feather=36)
blur_region(img, (int(w * 0.70), int(h * 0.76), w, h), 34, 0.38, feather=36)
save(img, "bg_lobby.jpg")

# Chapter: program draws 4 portals over a darkened version of the artwork
img = load("03-chapter-select.webp")
w, h = img.size
# portal interiors from the approved chapter artwork (approx. fractions)
portals = [(0.175, 0.16, 0.345, 0.83), (0.415, 0.16, 0.585, 0.83),
           (0.655, 0.16, 0.825, 0.83)]
for i, (x0, y0, x1, y1) in enumerate(portals, 1):
    crop = img.crop((int(w*x0), int(h*y0), int(w*x1), int(h*y1)))
    blur_region(crop, (0, int(crop.size[1]*0.52), crop.size[0], crop.size[1]), 24, 0.38, feather=30)
    save(crop, f"portal{i}.jpg")
extra = load("01-title.webp")
ew, eh = extra.size
crop = extra.crop((int(ew*0.55), int(eh*0.08), int(ew*0.92), int(eh*0.92)))
save(crop, "portal4.jpg")
img = img.filter(ImageFilter.GaussianBlur(10))
img = ImageEnhance.Brightness(img).enhance(0.5)
save(img, "bg_chapter.jpg")

# Song select: blur baked song list (left) + fake difficulty panel (bottom-right)
img = load("06-song-select.webp")
w, h = img.size
blur_region(img, (0, 0, int(w * 0.52), h), 26, 0.52)
blur_region(img, (int(w * 0.64), int(h * 0.66), w, h), 36, 0.42, feather=36)
blur_region(img, (int(w * 0.68), int(h * 0.42), w, int(h * 0.66)), 34, 0.4, feather=36)
save(img, "bg_song.jpg")

# Gameplay: heavily darkened/blurred backdrop; ring/notes/HUD drawn by program
img = load("04-gameplay-starring.webp")
img = img.filter(ImageFilter.GaussianBlur(13))
img = ImageEnhance.Brightness(img).enhance(0.58)
save(img, "bg_play.jpg")

# Avatar placeholder ring emblem until the real avatar file is imported
# (assets/images/avatar_circle.png will be replaced by the real avatar).
size = 512
img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
d = ImageDraw.Draw(img)
d.ellipse([8, 8, size - 8, size - 8], fill=(16, 18, 44, 255))
for r, col in [(238, (150, 225, 255, 255)), (218, (232, 201, 138, 255))]:
    d.ellipse([size/2 - r, size/2 - r, size/2 + r, size/2 + r], outline=col, width=5)
# four-point star
cx = cy = size / 2
pts = []
import math
for i in range(8):
    a = -math.pi / 2 + i * math.pi / 4
    rr = 130 if i % 2 == 0 else 42
    pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
d.polygon(pts, outline=(238, 242, 255, 255), width=6)
img.save(OUT / "avatar_circle.png")
print("wrote avatar_circle.png (placeholder emblem, replace with real avatar)")

# ---- subset fonts (Noto Sans/Serif CJK TC) to glyphs used by the game ----
from fontTools.ttLib import TTCollection
from fontTools import subset

chars = set()
for p in (ROOT / "src").glob("*.cpp"):
    chars.update(p.read_text(encoding="utf-8"))
for p in (ROOT / "src").glob("*.h"):
    chars.update(p.read_text(encoding="utf-8"))
chars.update(chr(i) for i in range(32, 127))
chars.update("，。、！？：；「」『』（）·—…～％＋－×／")
text = "".join(sorted(c for c in chars if ord(c) >= 32))

for src, face, dst in [
    ("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", 3, "ui-font.ttf"),
    ("/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc", 3, "serif-font.ttf"),
]:
    ttc = TTCollection(src)
    font = ttc.fonts[face]
    opts = subset.Options()
    opts.flavor = None
    opts.with_zopfli = False
    ss = subset.Subsetter(options=opts)
    ss.populate(text=text)
    ss.subset(font)
    font.save(str(ROOT / "assets" / "fonts" / dst))
    print("wrote font", dst)
print("assets done")
