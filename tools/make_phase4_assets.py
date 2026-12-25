#!/usr/bin/env python3
"""Phase-4 UI art: rebuild backgrounds from the user-approved preview images.

Unlike phase 3 (whole-frame blur, which made the game look washed out),
this keeps the preview art SHARP (ASTRA standee, earth arc, constellation
lines, golden ring, treasure chest, lantern scene) and only erases the
regions that contain fake preview data / baked UI text
(星見者_Astra / Lv.48 / 12,580 / 320 / version 1.4.2 / fake paths ...).
Erased regions are replaced by a blurred+darkened copy of themselves with
feathered edges; the game then draws real save data and real buttons at
the same measured 1920x1080 positions, covering the erased patches.

Output: assets/images/bg4_*.jpg (1920x1080) + a few art crops.
Run: python3 tools/make_phase4_assets.py
"""
import pathlib
from PIL import Image, ImageFilter, ImageEnhance, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parent.parent
PREV = ROOT / "previews" / "phase2"
OUT = ROOT / "assets" / "images"
OUT.mkdir(parents=True, exist_ok=True)
W, H = 1920, 1080


def load(name):
    return Image.open(PREV / name).convert("RGB").resize((W, H), Image.LANCZOS)


def save(img, name, q=90):
    img.save(OUT / name, quality=q)
    print("wrote", name, img.size)


def _feather_mask(size, feather, ellipse=False):
    m = Image.new("L", size, 0)
    d = ImageDraw.Draw(m)
    f = feather // 2
    box = [f, f, size[0] - f, size[1] - f]
    if ellipse:
        d.ellipse(box, fill=255)
    else:
        d.rectangle(box, fill=255)
    return m.filter(ImageFilter.GaussianBlur(feather / 1.15))


def erase(img, box, blur=18, darken=0.5, feather=34, ellipse=False, navy=72):
    """Replace box with heavily blurred/darkened self + navy veil.

    Strong enough that large baked text (ASTRA / 測試123 / PERFECT) leaves
    no readable ghost; feathered so the patch melts into the sharp art.
    """
    x0, y0, x1, y1 = [int(v) for v in box]
    x0, y0 = max(0, x0 - feather), max(0, y0 - feather)
    x1, y1 = min(W, x1 + feather), min(H, y1 + feather)
    if x1 <= x0 or y1 <= y0:
        return img
    patch = img.crop((x0, y0, x1, y1))
    patch = patch.resize((max(8, patch.width // 6), max(8, patch.height // 6)),
                         Image.BILINEAR).resize(patch.size, Image.BILINEAR)
    patch = patch.filter(ImageFilter.GaussianBlur(blur))
    patch = ImageEnhance.Brightness(patch).enhance(darken)
    patch = ImageEnhance.Color(patch).enhance(0.8)
    veil = Image.new("RGB", patch.size, (8, 10, 34))
    patch = Image.blend(patch, veil, navy / 255.0)
    img.paste(patch, (x0, y0), _feather_mask(patch.size, feather, ellipse))
    return img


def erase_circle(img, cx, cy, r, **kw):
    return erase(img, (cx - r, cy - r, cx + r, cy + r), ellipse=True, **kw)


# ---------------------------------------------------------------- 01 lobby
img = load("01-lobby-v3.webp")
erase(img, (0, 0, 440, 150), blur=16, darken=0.38, navy=125)  # fake ASTRA logo
erase(img, (1100, 0, W, 112), blur=14, darken=0.42)          # fake player bar
erase(img, (400, 385, 950, 700), blur=20, darken=0.4, ellipse=True)  # center title
# baked ring buttons + labels (measured from preview, 1920x1080 space)
for cx, cy, r in [(698, 173, 118), (435, 294, 78), (339, 446, 78),
                  (300, 594, 78), (339, 744, 78), (435, 876, 78),
                  (594, 945, 78), (797, 928, 78), (953, 831, 78),
                  (966, 356, 78)]:
    erase_circle(img, cx, cy, r, blur=14, darken=0.5, feather=20, navy=38)
    erase(img, (cx - 85, cy + r - 6, cx + 85, cy + r + 52),
          blur=10, darken=0.45, feather=16)
erase(img, (0, 975, 340, H), blur=12, darken=0.45)           # fake clock
erase(img, (470, 1010, 880, H), blur=10, darken=0.45)        # ENTER hint
erase(img, (1310, 995, W, H), blur=12, darken=0.42)          # fake version links
# ASTRA caption (ASTRA / 星見者·觀星者) is character art text, kept sharp.
save(img, "bg4_lobby.jpg")

# ------------------------------------------------------------- 02 settings
img = load("02-settings.webp")
erase(img, (0, 0, 470, 185), blur=14, darken=0.48)           # 設定 title
erase(img, (1610, 0, W, 120), blur=12, darken=0.45)          # ASTRA v1.2.4
erase(img, (20, 180, 455, 1010), blur=16, darken=0.42)       # left tabs
erase(img, (455, 140, 1565, 955), blur=20, darken=0.38)      # central panel
erase(img, (640, 950, 1300, H), blur=12, darken=0.45)        # apply/back
save(img, "bg4_settings.jpg")

# ----------------------------------------------------------------- 03 mods
img = load("03-mod-library.webp")
erase(img, (0, 0, 760, 215), blur=14, darken=0.46)           # title
erase(img, (1150, 0, W, 125), blur=12, darken=0.45)          # search/icons
erase(img, (0, 150, W, 250), blur=14, darken=0.42)           # tabs/sort
erase(img, (55, 245, 1870, 995), blur=22, darken=0.36)       # fake mod cards
erase(img, (0, 990, W, H), blur=12, darken=0.42)             # fake path bar
save(img, "bg4_mods.jpg")

# ----------------------------------------------------------- 04 mod songs
img = load("04-mod-song-select.webp")
erase(img, (0, 0, 260, 95), blur=10, darken=0.5)             # 返回
erase(img, (0, 775, 800, H), blur=16, darken=0.4)            # baked song title
erase(img, (1015, 0, W, H), blur=20, darken=0.38, feather=40)  # info + list
# fallback left picture (ASTRA reaching for the star, title erased)
left = load("04-mod-song-select.webp").crop((0, 0, 1015, H))
erase(left, (0, 775, 800, H), blur=16, darken=0.4)
save(left, "art_modsong_left.jpg")
save(img, "bg4_modsongs.jpg")

# ---------------------------------------------------------------- 05 story
img = load("05-story.webp")
erase(img, (0, 0, 700, 200), blur=14, darken=0.46)           # 故事模式 title
erase(img, (1480, 0, W, 115), blur=12, darken=0.45)          # fake currency
erase(img, (215, 135, 1705, 790), blur=22, darken=0.36)      # chapter cards
erase(img, (215, 790, 1705, 985), blur=18, darken=0.38)      # dialogue box
erase(img, (0, 985, 560, H), blur=10, darken=0.45)           # back hint
erase(img, (1240, 975, W, H), blur=12, darken=0.42)          # buttons
save(img, "bg4_story.jpg")
# chapter card art crops (text bands darkened; program redraws real titles)
story = load("05-story.webp")
for i, x in enumerate([245, 640, 1035, 1430]):
    card = story.crop((x, 150, x + 330, 770))
    erase(card, (0, 0, 330, 300), blur=9, darken=0.94, feather=30, navy=0)
    erase(card, (0, 430, 330, 620), blur=9, darken=0.9, feather=30, navy=0)
    save(card, f"art_chapter{i+1}.jpg")
# ASTRA face crop from the dialogue thumbnail
save(story.crop((285, 815, 625, 965)), "art_astra_face.jpg")

# ------------------------------------------------------- 06 missions/season
img = load("06-missions-season.webp")
erase(img, (0, 0, 600, 215), blur=14, darken=0.46)           # 任務·季節 title
erase(img, (1050, 0, W, 110), blur=12, darken=0.44)          # fake currency bar
erase(img, (30, 205, 805, 1045), blur=20, darken=0.36)       # daily panel
erase(img, (835, 425, 1420, 830), blur=16, darken=0.4, feather=36)  # season text
erase(img, (845, 815, 1660, 1020), blur=16, darken=0.38)     # rewards row
erase(img, (1550, 945, W, H), blur=12, darken=0.42)          # season button
save(img, "bg4_missions.jpg")

# ----------------------------------------------------------------- 07 shop
img = load("07-shop-gacha.webp")
erase(img, (0, 0, 470, 170), blur=16, darken=0.36, navy=115)  # 商店 title
erase(img, (1180, 0, W, 120), blur=12, darken=0.44)          # fake currency
erase(img, (5, 165, 320, 985), blur=16, darken=0.4)          # left tabs
erase(img, (320, 165, 1245, 985), blur=20, darken=0.36)      # item cards
erase(img, (1245, 105, W, 240), blur=12, darken=0.44)        # 寶箱抽取 title
erase(img, (1260, 225, W, 660), blur=18, darken=0.42, feather=34)  # chest (redrawn)
erase(img, (1230, 640, W, H), blur=16, darken=0.4)           # cost/button/runes
erase(img, (560, 990, 1240, H), blur=10, darken=0.45)        # page indicator
save(img, "bg4_shop.jpg")
# bigger, cleaner chest crop for the gacha animation
shop = load("07-shop-gacha.webp")
chest = shop.crop((1330, 215, 1830, 640)).convert("RGBA")
alpha = Image.new("L", chest.size, 0)
ad = ImageDraw.Draw(alpha)
ad.rectangle([64, 54, chest.width - 64, chest.height - 54], fill=255)
alpha = alpha.filter(ImageFilter.GaussianBlur(42))
chest.putalpha(alpha)
chest.save(OUT / "art_chest4.png")
print("wrote art_chest4.png", chest.size)

# ------------------------------------------------------------ 08 dev editor
img = load("08-dev-editor.webp")
erase(img, (0, 0, W, 100), blur=14, darken=0.42)             # top bar
erase(img, (0, 95, 245, H), blur=16, darken=0.4)             # left tools
erase(img, (1675, 95, W, H), blur=16, darken=0.4)            # inspector
erase(img, (245, 855, 1675, H), blur=16, darken=0.4)         # timeline
erase_circle(img, 940, 465, 365, blur=18, darken=0.42, feather=44)  # octagon
save(img, "bg4_dev.jpg")

# ------------------------------------------------- 09 loading / click start
img = load("09-loading-click-start.webp")
erase(img, (0, 0, 430, 140), blur=12, darken=0.46)           # LUMINA Ver.1.4.2
erase(img, (1630, 0, W, 200), blur=12, darken=0.45)          # top-right icons
erase(img, (270, 235, 920, 705), blur=22, darken=0.34, feather=64, navy=82)  # ASTRA title
erase(img, (520, 695, 1080, 845), blur=14, darken=0.42)      # click to start
erase(img, (0, 845, 380, H), blur=12, darken=0.44)           # fake BPM/Lv
erase(img, (300, 945, 1620, H), blur=14, darken=0.36, navy=105)  # loading bar text
erase(img, (1560, 955, W, H), blur=10, darken=0.45)          # copyright
save(img, "bg4_title.jpg")

# ------------------------------------------------------ 10 gameplay / result
img = load("10-lua-gameplay-result.webp")
erase(img, (0, 0, 580, 225), blur=14, darken=0.44)           # song HUD
erase(img, (1500, 0, W, 250), blur=14, darken=0.36, navy=110)  # fake score
erase(img, (1470, 240, W, H), blur=18, darken=0.36, navy=100)  # result panel
erase_circle(img, 960, 465, 345, blur=18, darken=0.42, feather=46)  # ring
erase(img, (520, 875, 1420, H), blur=14, darken=0.42)        # lyric line
erase(img, (700, 745, 1230, 900), blur=16, darken=0.4)       # PERFECT/combo
erase(img, (0, 845, 450, H), blur=14, darken=0.42)           # ASTRA caption
save(img, "bg4_play.jpg")

print("phase4 assets done")
