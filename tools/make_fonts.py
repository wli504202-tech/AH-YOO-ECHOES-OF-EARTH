#!/usr/bin/env python3
"""Subset Noto CJK TC fonts to glyphs used in src/ + MODDING.md + common UI chars.
Run after adding UI text, otherwise new characters render as tofu."""
import pathlib
from fontTools.ttLib import TTCollection
from fontTools import subset

ROOT = pathlib.Path(__file__).resolve().parent.parent
chars = set()
for p in list((ROOT / "src").glob("*.cpp")) + list((ROOT / "src").glob("*.h")):
    chars.update(p.read_text(encoding="utf-8"))
chars.update((ROOT / "MODDING.md").read_text(encoding="utf-8"))
for p in (ROOT / "mods").rglob("*.json"):
    chars.update(p.read_text(encoding="utf-8"))
chars.update(chr(i) for i in range(32, 127))
chars.update("，。、！？：；「」『』（）·—…～％＋－×／↑↓←→")
text = "".join(sorted(c for c in chars if ord(c) >= 32))
for src, dst in [("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", "ui-font.ttf"),
                 ("/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc", "serif-font.ttf")]:
    font = TTCollection(src).fonts[3]  # TC face
    opts = subset.Options()
    opts.with_zopfli = False
    ss = subset.Subsetter(options=opts)
    ss.populate(text=text)
    ss.subset(font)
    font.save(str(ROOT / "assets" / "fonts" / dst))
    print("wrote", dst, "glyphs from", len(text), "chars")
