#include "audio.h"
#include <cmath>

void AudioMgr::Init() {
    InitAudioDevice();
    deviceOk = IsAudioDeviceReady();
    if (!deviceOk) return;
    // Synthesized UI/judge blips: every action has its own pitch/shape.
    static const float freq[10] = {880, 1320, 660, 220, 1760, 1470, 1175, 330, 1980, 990};
    static const float len[10] = {0.06f, 0.12f, 0.10f, 0.18f, 0.14f, 0.11f, 0.09f, 0.16f, 0.25f, 0.08f};
    for (int k = 0; k < 10; k++) {
        int rate = 22050, frames = (int)(rate * len[k]);
        Wave w{}; w.frameCount = frames; w.sampleRate = rate; w.sampleSize = 16; w.channels = 1;
        short* data = (short*)MemAlloc(frames * sizeof(short));
        for (int i = 0; i < frames; i++) {
            float t = (float)i / rate;
            float env = 1.0f - (float)i / frames;
            float f = freq[k] * (k == 1 || k == 8 ? 1.0f + t * 1.5f : 1.0f);
            data[i] = (short)(sinf(6.28318f * f * t) * env * env * 9000);
        }
        w.data = data;
        sfx[k] = LoadSoundFromWave(w);
        MemFree(data);
    }
    sfxOk = true;
}
void AudioMgr::PlayUi(int kind) {
    if (!deviceOk || !sfxOk || kind < 0 || kind > 9) return;
    float v = volMaster * volSfx * (kind >= 4 && kind <= 7 ? volJudge : volUi);
    SetSoundVolume(sfx[kind], v);
    PlaySound(sfx[kind]);
}
bool AudioMgr::PlayVoice(const std::string& path) {
    if (!deviceOk) return false;
    if (voiceOk) { StopSound(voice); UnloadSound(voice); voiceOk = false; }
    voice = LoadSound(path.c_str());
    voiceOk = voice.stream.buffer != nullptr;
    if (voiceOk) { SetSoundVolume(voice, volMaster * volVoice); PlaySound(voice); }
    return voiceOk;
}
void AudioMgr::ApplyVolumes() {
    if (!deviceOk) return;
    if (bgmOn) SetMusicVolume(bgm, volMaster * volBgm * fade);
    if (bgm2On) SetMusicVolume(bgm2, volMaster * volBgm * (1.0f - fade));
    if (songOn) SetMusicVolume(song, volMaster * volSong);
}
void AudioMgr::PlayBgm(const std::string& path) {
    if (!deviceOk || path == bgmPath) return;
    if (bgm2On) { StopMusicStream(bgm2); UnloadMusicStream(bgm2); bgm2On = false; }
    bgm2 = bgm; bgm2On = bgmOn;
    bgm = LoadMusicStream(path.c_str());
    bgmOn = bgm.stream.buffer != nullptr;
    bgmPath = path;
    if (bgmOn) { bgm.looping = true; PlayMusicStream(bgm); }
    fade = bgm2On ? 0.0f : 1.0f;
    ApplyVolumes();
}
void AudioMgr::StopBgm() {
    if (bgmOn) { StopMusicStream(bgm); UnloadMusicStream(bgm); bgmOn = false; }
    if (bgm2On) { StopMusicStream(bgm2); UnloadMusicStream(bgm2); bgm2On = false; }
    bgmPath.clear();
}
bool AudioMgr::PlaySong(const std::string& path) {
    StopSong();
    if (!deviceOk) return false;
    song = LoadMusicStream(path.c_str());
    songOn = song.stream.buffer != nullptr;
    if (songOn) { song.looping = false; PlayMusicStream(song); ApplyVolumes(); }
    return songOn;
}
void AudioMgr::PauseSong(bool p) {
    if (!songOn) return;
    if (p) PauseMusicStream(song); else ResumeMusicStream(song);
}
void AudioMgr::StopSong() {
    if (songOn) { StopMusicStream(song); UnloadMusicStream(song); songOn = false; }
}
double AudioMgr::SongTime() const { return songOn ? GetMusicTimePlayed(song) : 0; }
double AudioMgr::SongLength() const { return songOn ? GetMusicTimeLength(song) : 0; }
bool AudioMgr::SongFinished() const {
    return songOn && !IsMusicStreamPlaying(song) && GetMusicTimePlayed(song) > 1.0f;
}
void AudioMgr::Update(float dt) {
    if (!deviceOk) return;
    if (bgmOn) UpdateMusicStream(bgm);
    if (bgm2On) UpdateMusicStream(bgm2);
    if (songOn) UpdateMusicStream(song);
    if (fade < 1.0f) {
        fade = fminf(1.0f, fade + dt / 1.2f);
        ApplyVolumes();
        if (fade >= 1.0f && bgm2On) { StopMusicStream(bgm2); UnloadMusicStream(bgm2); bgm2On = false; }
    }
}
