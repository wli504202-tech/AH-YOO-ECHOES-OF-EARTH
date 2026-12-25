#!/usr/bin/env python3
"""One-click music import + analysis.

Usage:
  python3 tools/import_music.py <folder-with-mp3s> [--no-analyze]

Scans the folder recursively for audio files and matches each to a song in
data/songs.json by (in order):
  1. song ID in the filename (e.g. "B01 ....mp3", "A03.mp3")
  2. exact song title in the filename
  3. A/B/C/D/E subfolder + sorted order within that folder
     (E09 is known to live in folder D, handled explicitly)
Matched files are copied to assets/music/<ID>.mp3 (originals untouched,
music content never modified), then tools/make_beatmaps.py runs the real
onset/BPM analysis and regenerates charts + data/analysis_report.json.
Finally run tools/gen_songs_header.py and rebuild to bake measured
BPM/duration into the game.
"""
import json, pathlib, re, shutil, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
AUDIO_EXT = {".mp3", ".ogg", ".wav", ".flac", ".m4a"}


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    src = pathlib.Path(sys.argv[1]).expanduser()
    if not src.is_dir():
        print(f"找不到資料夾：{src}")
        return 2
    data = json.loads((ROOT / "data/songs.json").read_text(encoding="utf-8"))
    songs = {s["id"]: s for s in data["songs"]}
    files = sorted(p for p in src.rglob("*") if p.suffix.lower() in AUDIO_EXT)
    print(f"找到 {len(files)} 個音檔")
    matched, used = {}, set()
    # 1) ID in filename, 2) title in filename
    for p in files:
        name = p.name
        m = re.search(r"\b([A-E]0[1-9])\b", name.upper())
        sid = m.group(1) if m and m.group(1) in songs else None
        if sid is None:
            for s in data["songs"]:
                if s["title"].lower() in name.lower():
                    sid = s["id"]
                    break
        if sid and sid not in matched:
            matched[sid] = p
            used.add(p)
    # 3) A-E subfolder order for the rest
    groups = {"A": ["A01", "A02", "A03", "A04", "A05"],
              "B": [f"B0{i}" for i in range(1, 7)],
              "C": [f"C0{i}" for i in range(1, 7)],
              "D": [f"D0{i}" for i in range(1, 7)] + ["E09"],
              "E": [f"E0{i}" for i in range(1, 9)]}
    for letter, ids in groups.items():
        folder_files = [p for p in files
                        if p not in used and p.parent.name.upper() == letter]
        remaining = [i for i in ids if i not in matched]
        for sid, p in zip(remaining, folder_files):
            matched[sid] = p
            used.add(p)
    dest_dir = ROOT / "assets" / "music"
    dest_dir.mkdir(parents=True, exist_ok=True)
    for sid in sorted(matched):
        dest = dest_dir / f"{sid}{matched[sid].suffix.lower()}"
        shutil.copyfile(matched[sid], dest)
        print(f"{sid} <- {matched[sid]}")
    missing = [sid for sid in songs if sid not in matched]
    print(f"已匯入 {len(matched)}/32 首；未對應到：{missing or '無'}")
    if "--no-analyze" not in sys.argv and matched:
        subprocess.run([sys.executable, str(ROOT / "tools/make_beatmaps.py")],
                       check=False)
        subprocess.run([sys.executable, str(ROOT / "tools/gen_songs_header.py")],
                       check=False)
    return 0


if __name__ == "__main__":
    sys.exit(main())
