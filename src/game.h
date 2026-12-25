#pragma once
#include "raylib.h"
#include "audio.h"
#include "rhythm.h"
#include "save.h"
#include "songs_data.h"
#include "mods.h"
#include "lua_host.h"
#include "cloud.h"
#include "economy.h"
#include <map>
#include <string>
#include <vector>

enum class Screen { Boot, Title, Lobby, Chapter, SongSelect, Story, Play, Result,
                    Settings, Shop, Event, Collection, Achievements, Report,
                    StoryList, Missions, Season, Mods, ModSongs, ModLoading, FilePick,
                    DevMenu, DevEditor, Account };

struct Particle { Vector2 pos, vel; float life, maxLife, size; Color col; };

struct Game {
    std::string assets;
    SaveData save;
    AudioMgr audio;
    Screen screen = Screen::Boot;
    Screen settingsReturn = Screen::Lobby;
    double time = 0;
    Vector2 mouse{0,0};          // virtual 1920x1080 coords
    bool click = false, clickDown = false;
    std::string toast; double toastUntil = 0;
    std::vector<Particle> particles;

    Texture2D bgTitle{}, bgLobby{}, bgChapter{}, bgSong{}, bgPlay{}, avatar{};
    Texture2D bgLobby3{}, bgSettings3{}, bgMods3{}, bgShop3{}, astraTex{}, chestTex{};
    // phase 4 preview-matched backgrounds:
    // 0 lobby 1 settings 2 mods 3 modsongs 4 story 5 missions 6 shop
    // 7 dev 8 title/loading 9 play/result
    Texture2D bg4[10]{}; bool bg4Ok[10] = {0};
    Texture2D artChapter[4]{}; bool artChapterOk[4] = {0,0,0,0};
    Texture2D artAstraFace{}, artModLeft{}, artChest4{};
    bool artAstraFaceOk = false, artModLeftOk = false, artChest4Ok = false;
    void DrawBg4(int idx, Texture2D fallback, bool fallbackOk, float darken = 0.0f);
    std::map<std::string, Texture2D> shopArt;
    bool tex3Ok[6] = {0,0,0,0,0,0};
    RenderTexture2D canvas{}; bool canvasOk = false;
    // display-change confirmation (auto-revert after 10s)
    bool displayConfirm = false; double displayConfirmUntil = 0;
    int prevResIndex = 1; bool prevFullscreen = false;
    void ApplyDisplayChange(int newRes, bool newFullscreen);
    void RevertDisplay();
    Texture2D portals[4]{}; bool portalOk[4] = {0,0,0,0};
    bool texOk[6] = {0,0,0,0,0,0};

    // boot
    double bootStart = 0;
    // lobby
    int lobbyHover = 0;
    // chapter
    double lockShakeUntil = 0; int lockShakeIdx = -1;
    // song select: mode 0=chapter1, 1=free play, 2=extra (chapter 4 遊玩更多)
    int songMode = 0;
    // cover art cache: assets/covers/<songId>.png (title baked into image lower-left)
    std::map<std::string, Texture2D> covers;
    Texture2D CoverFor(const SongInfo* s);  // id 0 texture if missing -> fallback draw
    int songSel = 0;             // index into current list
    int difficulty = 1;          // 0 easy 1 normal 2 hard
    std::vector<const SongInfo*> songList;
    // story
    int storyLine = 0;
    // play
    const SongInfo* curSong = nullptr;
    std::vector<Note> notes;
    ScoreState score;
    double playClock = 0;        // audio-clock seconds (fallback clock if no device)
    double playStartWall = 0;
    bool songStarted = false, paused = false, finished = false;
    double countdown = 0;
    Judge lastJudge = Judge::None; double lastJudgeAt = -9;
    bool dirHeld[8] = {0,0,0,0,0,0,0,0};
    Vector2 mousePrev{0,0};
    // result
    bool resultSaved = false; long reward = 0; bool newBest = false;
    // phase 2: play session (built-in song or mod song)
    std::string playTitle, playAudioPath, playBestKey, playLuaPath;
    double playBpm = 0, playDuration = 0;
    bool playIsMod = false;
    Screen playReturn = Screen::SongSelect;
    LuaHost lua;
    bool chapterStoryMode = false;
    // mods
    std::vector<ModInfo> mods; bool modsScanned = false;
    int modSel = 0, modSongSel = 0;
    int modTab = 0; std::string modFilter; bool modFilterEdit = false;
    double modOpenAt = -9; int modOpenIdx = -1;   // golden-ring expand anim
    double irisAt = -9; bool irisToLoading = false;
    std::string modalMsg; double modalUntil = 0;  // install success/failure
    std::map<std::string, Texture2D> modTex;
    std::map<std::string, double> modDurCache;
    Texture2D ModTexFor(const std::string& path);
    void RefreshMods();
    void TryInstallMod(const std::string& path);
    void StartModLoading();
    // file picker
    std::string pickDir, pickSel;
    int pickScroll = 0;
    // settings / story list state
    int settingsScroll = 0, keyCapture = -1;
    int storySel = 0;
    Vector2 mouseRawPrev{-1,-1};
    // ---- phase 3: shop / gacha ----
    int shopCategory = 0;              // 0 cursor 1 effect 2 symbol 3 expansion
    double chestAnimAt = -9; std::string chestResult; bool chestDone = false;
    // ---- phase 3: developer mode (F3) ----
    bool devConfirm = false;
    double devLoadStart = 0; bool devReady = false;
    int devModSel = 0, devSongSel = 0;
    std::vector<Note> devNotes;
    struct DevAction { double time; int dir; NoteType type; double duration; };
    std::vector<DevAction> devActions;
    bool devPlaying = false, devTestMode = false;
    double devClock = 0, devWallStart = 0, devSaveAt = -9;
    bool devSaving = false, devSavedOk = false;
    size_t devTestIdx = 0; std::string devStatus;
    // gesture capture
    bool gestureDown = false; double gestureStart = 0; Vector2 gestureStartPos{0,0};
    bool gestureE = false; float gestureMaxMove = 0;
    void OpenDevEditor();
    // ---- phase 3: Google account / cloud ----
    LoopbackServer loopback;
    bool authWaiting = false; std::string authState, authVerifier, authStatus;
    std::string accessToken; double tokenExpiry = 0;  // session only
    bool profilePopup = false, editingName = false;
    std::string cloudStatus;
    void StartGoogleLogin();
    // Builds the outh-account login URL (pure; selftest-verified, no login).
    std::string BuildGoogleAuthUrl(const std::string& redirect,
                                   const std::string& state,
                                   const std::string& verifier);
    void PollGoogleLogin();
    bool CloudPull(std::string& err);
    bool CloudPush(std::string& err);
    std::string GameCloudJson();
    bool ApplyGameCloudJson(const std::string& json, std::string& err);
    void AfterEconomyChange();
    // screenshot QA mode
    bool shotMode = false; std::string shotScreen, shotPath; int shotFrames = 0;

    void Init(const std::string& assetDir);
    void Frame(float dt);
    void Go(Screen s);
    void ShowToast(const std::string& t);
    void SpawnParticles(Vector2 p, int n, Color c, float speed = 120);
    void DrawBg(Texture2D tex, bool ok, float darken = 0.0f);
    void DrawParticles(float dt);
    const SongInfo* FindSong(const std::string& id);
    std::string SongPath(const SongInfo* s);
    void BuildSongList();
    void StartPlay(const SongInfo* s, bool withStory);
    void FinishPlay();
    void CheckAchievements();

    // screens (game.cpp)
    void ScrBoot(float dt); void ScrTitle(float dt); void ScrLobby(float dt);
    void ScrChapter(float dt); void ScrSongSelect(float dt); void ScrStory(float dt);
    void ScrResult(float dt); void ScrSettings(float dt); void ScrShop(float dt);
    void ScrEvent(float dt); void ScrCollection(float dt); void ScrAchievements(float dt);
    void ScrReport(float dt);
    void ScrStoryList(float dt); void ScrMissions(float dt); void ScrSeason(float dt);
    void ScrMods(float dt); void ScrModSongs(float dt); void ScrModLoading(float dt);
    void ScrFilePick(float dt);
    void ScrShopNew(float dt);
    void ScrDevMenu(float dt); void ScrDevEditor(float dt); void ScrAccount(float dt);
    void DrawDisplayConfirm(); void DrawDevConfirm(); void DrawProfilePopup();
    void DrawModal();
    void StartModPlayAgain();
    // play screen (play.cpp)
    void ScrPlay(float dt);
    void JudgePress(int dir, bool isSky);
    void ApplyJudge(Note& n, Judge j);
};

const std::vector<std::string>& StoryLinesFor(const std::string& id);
