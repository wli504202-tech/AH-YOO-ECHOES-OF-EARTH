#pragma once
#include "raylib.h"
#include <string>

// BGM manager with crossfade + one gameplay song stream (audio clock source).
struct AudioMgr {
    Music bgm{};  bool bgmOn = false;  std::string bgmPath;
    Music bgm2{}; bool bgm2On = false; float fade = 1.0f; // 1 = bgm full
    Music song{}; bool songOn = false;
    float volBgm = 0.8f, volSong = 1.0f, volMaster = 0.9f;
    float volUi = 0.9f, volJudge = 0.9f, volVoice = 0.9f, volSfx = 0.9f;
    Sound sfx[10]{}; bool sfxOk = false;
    Sound voice{}; bool voiceOk = false;
    bool deviceOk = false;

    void Init();
    void PlayBgm(const std::string& path);   // crossfades from current
    void StopBgm();
    bool PlaySong(const std::string& path);
    void PauseSong(bool pause);
    void StopSong();
    double SongTime() const;                 // seconds, audio clock
    double SongLength() const;
    bool SongFinished() const;
    void Update(float dt);
    void ApplyVolumes();
    // kind: 0 hover 1 confirm 2 back 3 error 4 perfect 5 great 6 good 7 miss 8 unlock 9 select
    void PlayUi(int kind);
    bool PlayVoice(const std::string& path);
};
