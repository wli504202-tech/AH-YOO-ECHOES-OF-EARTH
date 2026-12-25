#!/usr/bin/env python3
"""Validate the analysis pipeline on synthetic audio with known ground truth.

Generates a 120 BPM click+melody track and a 72 BPM track, runs the real
spectral-flux onset + autocorrelation tempo analysis, and asserts the
measured BPM/onsets are close to ground truth. This proves the pipeline
works end-to-end; it does NOT replace analyzing the real songs.
"""
import math, pathlib, struct, sys, wave
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from make_beatmaps import analyze, make_chart

TMP = pathlib.Path("/tmp/ahyoo_analysis_test")
TMP.mkdir(exist_ok=True)


def synth(path, bpm, dur=30, sr=44100):
    beat = 60.0 / bpm
    scale = [523.25, 587.33, 659.25, 783.99]
    frames = []
    for i in range(sr * dur):
        t = i / sr
        step = int(t / (beat / 2))
        f = scale[step % len(scale)]
        env = math.exp(-((t % (beat / 2)) * 7))
        click = 0.5 * math.exp(-((t % beat) * 45)) * math.sin(2 * math.pi * 90 * t)
        v = 0.35 * env * math.sin(2 * math.pi * f * t) + click
        frames.append(struct.pack("<h", int(max(-1, min(1, v)) * 30000)))
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr)
        w.writeframes(b"".join(frames))


def check(bpm_true):
    path = TMP / f"synth_{bpm_true}.wav"
    synth(path, bpm_true)
    r = analyze(path, stated_bpm=bpm_true)
    assert r, "decode failed"
    bpm = r["bpm_measured"]
    # accept exact tempo or its double/half (standard octave ambiguity)
    ok = any(abs(bpm - bpm_true * m) / (bpm_true * m) < 0.03
             for m in (1.0, 2.0, 0.5))
    print(f"true {bpm_true} BPM -> measured {bpm:.1f} "
          f"(conf {r['bpm_confidence']:.3f}), duration {r['duration']:.2f}s, "
          f"onsets {len(r['onsets'])}")
    assert ok, f"BPM estimate off: {bpm} vs {bpm_true}"
    assert abs(r["duration"] - 30) < 0.2
    assert len(r["onsets"]) >= 30, "too few onsets detected"
    song = {"id": "B01", "title": "synthetic", "duration_measured_sec": r["duration"],
            "duration_stated_sec": 30}
    counts = {}
    for diff in ("easy", "normal", "hard"):
        _, counts[diff] = make_chart(song, r["onsets"], diff, "synthetic test")
    print("  chart notes:", counts)
    assert counts["easy"] < counts["normal"] < counts["hard"], \
        "difficulty density must increase"


if __name__ == "__main__":
    check(120)
    check(72)
    print("ANALYSIS PIPELINE TEST PASS")
