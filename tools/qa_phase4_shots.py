#!/usr/bin/env python3
"""Phase-4 QA: screenshot every preview-matched screen under Xvfb and
build side-by-side compare images (preview left, game right).

Usage: python3 tools/qa_phase4_shots.py [screen ...]
Screens: lobby settings mods modsongs story missions shop deveditor
         loading play result account + res (lobby at 5 resolutions)
Output: qa/phase4/compare-01.jpg ... compare-10.jpg, res-*.jpg,
        shot-<screen>.png
"""
import os
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
QA = ROOT / "qa" / "phase4"
QA.mkdir(parents=True, exist_ok=True)
EXE = ROOT / "build" / "linux" / "EchoesOfEarth"

# compare number -> (preview file, screenshot arg)
COMPARE = {
    1: ("01-lobby-v3.webp", "lobby"),
    2: ("02-settings.webp", "settings"),
    3: ("03-mod-library.webp", "mods"),
    4: ("04-mod-song-select.webp", "modsongs"),
    5: ("05-story.webp", "chapter"),
    6: ("06-missions-season.webp", "missions"),
    7: ("07-shop-gacha.webp", "shop"),
    8: ("08-dev-editor.webp", "deveditor"),
    9: ("09-loading-click-start.webp", "title"),
    10: ("10-lua-gameplay-result.webp", "result"),
}
EXTRA = ["play", "account", "modloading", "storylist", "season", "song", "extra"]


def shot(screen, out, size="1920x1080"):
    env = dict(os.environ)
    env.setdefault("AHYOO_SAVE_DIR", str(QA / "save"))
    env["AHYOO_ASSETS"] = str(ROOT / "assets")
    # raylib TakeScreenshot keeps only the basename -> run inside QA dir
    cmd = ["xvfb-run", "-a", "-s", "-screen 0 2560x1440x24",
           str(EXE), "--screenshot", screen, pathlib.Path(out).name, size]
    r = subprocess.run(cmd, cwd=QA, env=env, capture_output=True,
                       text=True, timeout=120)
    if not pathlib.Path(out).exists():
        print("FAILED", screen, r.stdout[-500:], r.stderr[-500:])
        return False
    print("shot", screen, size, "->", out)
    return True


def main():
    from PIL import Image, ImageDraw
    want = sys.argv[1:]
    for num, (prev, screen) in COMPARE.items():
        if want and screen not in want and str(num) not in want:
            continue
        png = QA / f"shot-{screen}.png"
        if not shot(screen, png):
            continue
        left = Image.open(ROOT / "previews" / "phase2" / prev).convert("RGB")
        left = left.resize((960, 540), Image.LANCZOS)
        right = Image.open(png).convert("RGB").resize((960, 540), Image.LANCZOS)
        sheet = Image.new("RGB", (1920, 576), (12, 12, 20))
        sheet.paste(left, (0, 36))
        sheet.paste(right, (960, 36))
        d = ImageDraw.Draw(sheet)
        d.text((16, 10), f"PREVIEW {prev}", fill=(255, 220, 150))
        d.text((976, 10), f"GAME {screen} (real save data)", fill=(160, 230, 255))
        out = QA / f"compare-{num:02d}.jpg"
        sheet.save(out, quality=88)
        print("compare ->", out)
    for screen in EXTRA:
        if want and screen not in want:
            continue
        shot(screen, QA / f"shot-{screen}.png")
    if not want or "res" in want:
        for w, h in [(1280, 720), (1920, 1080), (2560, 1080),
                     (1024, 768), (800, 600)]:
            png = QA / f"res-{w}x{h}.png"
            if shot("lobby", png, f"{w}x{h}"):
                Image.open(png).convert("RGB").save(
                    QA / f"res-{w}x{h}.jpg", quality=88)


if __name__ == "__main__":
    main()
