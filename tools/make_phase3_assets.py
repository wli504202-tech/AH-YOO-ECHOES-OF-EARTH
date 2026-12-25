#!/usr/bin/env python3
"""Build phase-3 UI art from the user-approved preview images.

The previews are the layout reference the user approved 1:1. We crop clean
art regions (ASTRA, treasure chest, shop card art) and make blurred
starfield backdrops from them; all text/numbers/buttons are drawn by the
game program with real save data, so fake preview data (Lv.48, 12,580,
version 1.4.2 ...) never appears in game.
"""
import pathlib
from PIL import Image, ImageFilter, ImageEnhance, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parent.parent
PREV = ROOT / "previews" / "phase2"
OUT = ROOT / "assets" / "images"
OUT.mkdir(parents=True, exist_ok=True)
W, H = 1920, 1080

def load(name):
    return Image.open(PREV / name).convert("RGB")

def save(img, name, q=88):
    img.save(OUT / name, quality=q)
    print("wrote", name, img.size)

def backdrop(img, blur=26, darken=0.82):
    """Full-frame backdrop: heavy blur erases preview UI/text, keeps nebula."""
    b = img.resize((W, H)).filter(ImageFilter.GaussianBlur(blur))
    return ImageEnhance.Brightness(b).enhance(darken)

lobby = load("01-lobby-v3.webp")          # 2048x1152
settings = load("02-settings.webp")
mods = load("03-mod-library.webp")
shop = load("07-shop-gacha.webp")

# Lobby backdrop: blurred starfield left + sharp ASTRA right, feather blend.
bg = backdrop(lobby, blur=30, darken=0.9)
astra_src = lobby.crop((1230, 90, 2048, 1152)).resize((820, 1080))
mask = Image.new("L", astra_src.size, 0)
px = mask.load()
for x in range(astra_src.size[0]):
    a = min(255, int(255 * x / 260)) if x < 260 else 255
    for y in range(astra_src.size[1]):
        px[x, y] = a
bg.paste(astra_src, (W - 820, 0), mask)
# cover fake top-right player bar area with dark blurred strip (top only)
strip = lobby.crop((1180, 0, 2048, 130)).resize((W, 130)).filter(ImageFilter.GaussianBlur(18))
strip = ImageEnhance.Brightness(strip).enhance(0.55)
bg.paste(strip, (0, 0))
# re-paste ASTRA below the strip so she stays sharp
bg.paste(astra_src.crop((0, 130, 820, 1080)), (W - 820, 130),
         mask.crop((0, 130, 820, 1080)))
cover = bg.crop((1250, 800, W, H)).filter(ImageFilter.GaussianBlur(30))
cover = ImageEnhance.Brightness(cover).enhance(0.30)
cmask = Image.new("L", cover.size, 0)
cd = ImageDraw.Draw(cmask)
cd.rectangle([40, 30, cover.width, cover.height], fill=255)
cmask = cmask.filter(ImageFilter.GaussianBlur(30))
bg.paste(cover, (1250, 800), cmask)
save(bg, "bg_lobby3.jpg")

save(backdrop(settings, blur=24, darken=0.8), "bg_settings3.jpg")
save(backdrop(mods, blur=24, darken=0.78), "bg_mods3.jpg")
save(backdrop(shop, blur=24, darken=0.78), "bg_shop3.jpg")

# ASTRA standee (right side of lobby preview) with feathered left edge.
astra = lobby.crop((1260, 110, 2048, 1152)).convert("RGBA")
alpha = Image.new("L", astra.size, 255)
px = alpha.load()
for x in range(astra.size[0]):
    a = min(255, int(255 * x / 200)) if x < 200 else 255
    for y in range(astra.size[1]):
        px[x, y] = a
astra.putalpha(alpha)
astra.save(OUT / "astra.png")
print("wrote astra.png", astra.size)

# Treasure chest art from shop preview (right side).
chest = shop.crop((1380, 215, 1900, 590))
save(chest, "chest.jpg", q=92)

# Shop card art crops (3 cursor skins + 3 effects), matching preview cards.
cards = {
    "art_cursor_stellar.jpg": (350, 205, 615, 455),
    "art_cursor_azure.jpg":   (655, 205, 920, 455),
    "art_cursor_scarlet.jpg": (955, 205, 1220, 455),
    "art_effect_violet.jpg":  (350, 640, 615, 890),
    "art_effect_gold.jpg":    (655, 640, 920, 890),
    "art_effect_teal.jpg":    (955, 640, 1220, 890),
}
for name, box in cards.items():
    save(shop.crop(box), name, q=92)
print("done")
