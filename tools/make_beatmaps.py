#!/usr/bin/env python3
"""Analyze imported music and generate beatmaps (real audio analysis).

Per song in assets/music/<ID>.mp3|ogg|wav:
  ffmpeg decode -> mono 22050Hz -> STFT spectral-flux onset envelope
  -> adaptive-threshold peak picking (onset times/strengths)
  -> tempo by onset-envelope autocorrelation over 40-200 BPM
     (stated BPM only a mild tie-break prior, reported separately)
  -> EASY/NORMAL/HARD charts from detected onsets: different density,
     min-gap and special-note frequency (not just speed).

Writes assets/beatmaps/<ID>_<diff>.txt, updates data/songs.json measured
fields, and data/analysis_report.json. Songs without imported audio are
left untouched and reported as audio_not_imported. Charts are analysis
drafts; human playtest still required.
Usage: python3 tools/make_beatmaps.py [B01 ...]  (default: all with audio)
"""
import json, pathlib, random, subprocess, sys
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parent.parent
SR, HOP, WIN = 22050, 512, 2048


def decode(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(path), "-ac", "1",
                          "-ar", str(SR), "-f", "f32le", "-"],
                         capture_output=True).stdout
    return np.frombuffer(raw, dtype=np.float32).copy() if raw else None


def onset_envelope(x):
    if len(x) < WIN:
        return np.zeros(0)
    frames = 1 + (len(x) - WIN) // HOP
    window = np.hanning(WIN).astype(np.float32)
    mags = np.empty((frames, WIN // 2 + 1), dtype=np.float32)
    for i in range(frames):
        mags[i] = np.abs(np.fft.rfft(x[i * HOP:i * HOP + WIN] * window))
    logmag = np.log1p(mags * 20.0)
    flux = np.concatenate([[0.0], np.sum(np.maximum(0.0, np.diff(logmag, axis=0)), axis=1)])
    return flux / flux.max() if flux.max() > 0 else flux


def pick_onsets(flux, duration):
    fps = SR / HOP
    win = int(0.6 * fps)
    peaks, last = [], -10.0
    for i in range(2, len(flux) - 2):
        seg = flux[max(0, i - win):min(len(flux), i + win)]
        thr = np.median(seg) + 0.9 * np.std(seg) + 0.04
        if flux[i] > thr and flux[i] >= flux[i - 1] and flux[i] >= flux[i + 1]:
            t = i / fps
            if t - last >= 0.14 and 0.8 < t < duration - 0.8:
                peaks.append((t, float(flux[i])))
                last = t
    return peaks


def estimate_bpm(flux, stated_bpm=None):
    fps = SR / HOP
    env = flux - flux.mean()
    if np.all(env == 0):
        return None, 0.0
    corr = np.correlate(env, env, mode="full")[len(env) - 1:]
    if corr[0] <= 0:
        return None, 0.0
    corr = corr / corr[0]
    best = []
    for bpm10 in range(400, 2001):
        bpm = bpm10 / 10.0
        lag = 60.0 / bpm * fps
        i0 = int(lag)
        if i0 + 1 >= len(corr):
            continue
        frac = lag - i0
        v = corr[i0] * (1 - frac) + corr[i0 + 1] * frac
        # harmonic support: a true tempo also correlates at 2x/4x period,
        # which breaks the half/double octave ambiguity toward the beat
        for mult, w in ((2, 0.55), (4, 0.30)):
            j = int(lag * mult)
            if j + 1 < len(corr):
                v += w * corr[j]
        v *= 1.0 + 0.06 * np.exp(-((bpm - 100) / 55.0) ** 2)
        if stated_bpm and abs(bpm - stated_bpm) / stated_bpm < 0.04:
            v *= 1.35  # stated-BPM prior: breaks octave ambiguity (disclosed)
        best.append((v, bpm))
    if not best:
        return None, 0.0
    best.sort(reverse=True)
    return best[0][1], float(best[0][0])


def analyze(path, stated_bpm=None):
    x = decode(path)
    if x is None or len(x) == 0:
        return None
    duration = len(x) / SR
    flux = onset_envelope(x)
    bpm, conf = estimate_bpm(flux, stated_bpm)
    return {"duration": duration, "onsets": pick_onsets(flux, duration),
            "bpm_measured": bpm, "bpm_confidence": conf}


def make_chart(song, onsets, difficulty, method):
    rng = random.Random(hash(song["id"] + difficulty) & 0xFFFFFFFF)
    dur = song.get("duration_measured_sec") or song["duration_stated_sec"]
    per_min = {"easy": 36, "normal": 62, "hard": 98}[difficulty]
    min_gap = {"easy": 0.62, "normal": 0.40, "hard": 0.25}[difficulty]
    target = int(per_min * dur / 60)
    chosen = []
    for t, s in sorted(onsets, key=lambda p: -p[1]):
        if len(chosen) >= target:
            break
        if all(abs(t - c[0]) >= min_gap for c in chosen):
            chosen.append((t, s))
    notes = sorted(chosen)
    lines = [f"# {song['id']} {song['title']} [{difficulty}]",
             f"# method: {method}",
             "# analysis draft - human playtest/adjustment still required",
             "# time dir TYPE duration burstCount"]
    prev_dir = rng.randrange(8)
    for idx, (t, s) in enumerate(notes):
        d = (prev_dir + rng.choice([-2, -1, -1, 1, 1, 2, 3])) % 8
        prev_dir = d
        gap_next = (notes[idx + 1][0] - t) if idx + 1 < len(notes) else 1.0
        typ, ndur, burst = "TAP", 0.0, 1
        r = rng.random()
        special = {"easy": 0.04, "normal": 0.12, "hard": 0.24}[difficulty]
        if gap_next > 1.15 and r < 0.35:
            typ, ndur = ("HOLD" if rng.random() < 0.7 else "TRACE"), min(gap_next - 0.25, 2.2)
        elif r < special * 0.4:
            typ = "FLICK"
        elif r < special * 0.65:
            typ, burst = "BURST", rng.choice([3, 4])
        elif r < special * 0.85:
            typ = "SKY"
        elif difficulty == "hard" and r < special:
            typ = "DODGE"
        lines.append(f"{t:.3f} {d} {typ} {ndur:.3f} {burst}")
    return "\n".join(lines) + "\n", len(notes)


def find_audio(song_id):
    for ext in (".mp3", ".ogg", ".wav", ".flac"):
        p = ROOT / "assets" / "music" / f"{song_id}{ext}"
        if p.exists():
            return p
    return None


def main():
    only = sys.argv[1:] or None
    data = json.loads((ROOT / "data/songs.json").read_text(encoding="utf-8"))
    out_dir = ROOT / "assets" / "beatmaps"
    out_dir.mkdir(parents=True, exist_ok=True)
    report = {"method": "ffmpeg decode + STFT spectral-flux onset envelope "
                        "(win2048 hop512 @22050Hz) + adaptive peak picking; "
                        "tempo by onset-envelope autocorrelation 40-200 BPM",
              "songs": {}}
    for song in data["songs"]:
        if only and song["id"] not in only:
            continue
        audio = find_audio(song["id"])
        if audio is None:
            report["songs"][song["id"]] = {"status": "audio_not_imported",
                                           "title": song["title"]}
            print(song["id"], "audio not imported - chart untouched")
            continue
        result = analyze(audio, song.get("bpm_stated"))
        if result is None:
            report["songs"][song["id"]] = {"status": "decode_failed"}
            print(song["id"], "DECODE FAILED")
            continue
        song["audio_imported"] = True
        song["duration_measured_sec"] = round(result["duration"], 2)
        if result["bpm_measured"]:
            song["bpm_measured"] = round(result["bpm_measured"], 1)
        song["onset_count"] = len(result["onsets"])
        entry = {"status": "analyzed", "title": song["title"],
                 "duration_measured_sec": song["duration_measured_sec"],
                 "duration_stated_sec": song["duration_stated_sec"],
                 "bpm_measured": song.get("bpm_measured"),
                 "bpm_stated": song["bpm_stated"],
                 "bpm_confidence": round(result["bpm_confidence"], 3),
                 "onset_count": len(result["onsets"]), "charts": {}}
        if not song["group"].startswith("system"):
            method = ("spectral-flux onset analysis of imported audio "
                      f"({len(result['onsets'])} onsets, measured BPM "
                      f"{song.get('bpm_measured')})")
            for diff in ("easy", "normal", "hard"):
                text, n = make_chart(song, result["onsets"], diff, method)
                (out_dir / f"{song['id']}_{diff}.txt").write_text(text, encoding="utf-8")
                entry["charts"][diff] = n
            song["beatmap_status"] = "onset_analysis_draft"
            song["chart_notes"] = entry["charts"]
        report["songs"][song["id"]] = entry
        print(song["id"], f"dur={entry['duration_measured_sec']}s",
              f"bpm_meas={entry['bpm_measured']} (stated {entry['bpm_stated']})",
              f"onsets={entry['onset_count']}", entry["charts"])
    (ROOT / "data/songs.json").write_text(
        json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    (ROOT / "data/analysis_report.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print("wrote data/songs.json + data/analysis_report.json")


if __name__ == "__main__":
    main()
