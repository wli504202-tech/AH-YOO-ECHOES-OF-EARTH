Cover art pipeline
- One cover per song, fixed naming: <SongID>.png (e.g. E01.png ... E09.png,
  B01.png ...). The song title must be baked into the lower-left of the image.
- Game loads assets/covers/<SongID>.png (.jpg/.webp also accepted).
- Missing cover -> in-game fallback (dark panel + line symbol + title at
  lower-left), never blank/crash.
- Covers are generated only after the user approves the generation estimate.
