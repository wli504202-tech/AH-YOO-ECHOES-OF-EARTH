#include "game.h"
#include "ui.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
namespace fs = std::filesystem;
static const float VW = 1920, VH = 1080;

static Texture2D LoadTex(const std::string& p, bool& ok) {
    ok = fs::exists(p);
    if (!ok) return Texture2D{};
    Texture2D t = LoadTexture(p.c_str());
    ok = t.id != 0;
    if (ok) SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    return t;
}
void Game::Init(const std::string& assetDir) {
    assets = assetDir;
    LoadGame(save);
    audio.Init();
    audio.volMaster = save.volMaster; audio.volBgm = save.volBgm; audio.volSong = save.volSong;
    audio.volUi = save.volUi; audio.volJudge = save.volJudge; audio.volVoice = save.volVoice;
    audio.volSfx = save.volSfx;
    LoadUiFonts(assets);
    bgTitle   = LoadTex(assets + "/images/bg_title.jpg", texOk[0]);
    bgLobby   = LoadTex(assets + "/images/bg_lobby.jpg", texOk[1]);
    bgChapter = LoadTex(assets + "/images/bg_chapter.jpg", texOk[2]);
    bgSong    = LoadTex(assets + "/images/bg_song.jpg", texOk[3]);
    bgPlay    = LoadTex(assets + "/images/bg_play.jpg", texOk[4]);
    avatar    = LoadTex(assets + "/images/avatar_circle.png", texOk[5]);
    for (int i = 0; i < 4; i++)
        portals[i] = LoadTex(assets + "/images/portal" + std::to_string(i + 1) + ".jpg", portalOk[i]);
    {
        static const char* bg4Names[10] = {"lobby", "settings", "mods", "modsongs",
            "story", "missions", "shop", "dev", "title", "play"};
        for (int i = 0; i < 10; i++)
            bg4[i] = LoadTex(assets + "/images/bg4_" + bg4Names[i] + ".jpg", bg4Ok[i]);
        for (int i = 0; i < 4; i++)
            artChapter[i] = LoadTex(assets + "/images/art_chapter" +
                                    std::to_string(i + 1) + ".jpg", artChapterOk[i]);
        artAstraFace = LoadTex(assets + "/images/art_astra_face.jpg", artAstraFaceOk);
        artModLeft = LoadTex(assets + "/images/art_modsong_left.jpg", artModLeftOk);
        artChest4 = LoadTex(assets + "/images/art_chest4.png", artChest4Ok);
    }
    bgLobby3 = LoadTex(assets + "/images/bg_lobby3.jpg", tex3Ok[0]);
    bgSettings3 = LoadTex(assets + "/images/bg_settings3.jpg", tex3Ok[1]);
    bgMods3 = LoadTex(assets + "/images/bg_mods3.jpg", tex3Ok[2]);
    bgShop3 = LoadTex(assets + "/images/bg_shop3.jpg", tex3Ok[3]);
    astraTex = LoadTex(assets + "/images/astra.png", tex3Ok[4]);
    chestTex = LoadTex(assets + "/images/chest.jpg", tex3Ok[5]);
    for (const char* id : {"cursor_stellar","cursor_azure","cursor_scarlet",
                           "effect_violet","effect_gold","effect_teal"}) {
        bool ok = false;
        Texture2D t = LoadTex(assets + "/images/art_" + id + ".jpg", ok);
        if (ok) shopArt[std::string("art_") + id] = t;
    }
    if (!save.avatarPath.empty() && fs::exists(save.avatarPath)) {
        bool ok = false;
        Texture2D t = LoadTex(save.avatarPath, ok);
        if (ok) { avatar = t; texOk[5] = true; }
    }
    {
        std::string why;
        if (!ValidateEconomy(save, why)) {
            save.economyTampered = true;
            toast = why; toastUntil = 6.0;
        }
    }
    bootStart = 0;
}
const SongInfo* Game::FindSong(const std::string& id) {
    for (int i = 0; i < kSongCount; i++) if (id == kSongs[i].id) return &kSongs[i];
    return nullptr;
}
std::string Game::SongPath(const SongInfo* s) { return assets + "/" + s->file; }
Texture2D Game::CoverFor(const SongInfo* s) {
    auto it = covers.find(s->id);
    if (it != covers.end()) return it->second;
    Texture2D t{};
    for (const char* ext : {".png", ".jpg", ".webp"}) {
        std::string p = assets + "/covers/" + s->id + ext;
        if (fs::exists(p)) { t = LoadTexture(p.c_str()); if (t.id) SetTextureFilter(t, TEXTURE_FILTER_BILINEAR); break; }
    }
    covers[s->id] = t;   // id==0 cached too: fallback rendering, never crash
    return t;
}
void Game::ShowToast(const std::string& t) { toast = t; toastUntil = time + 2.6; }
void Game::SpawnParticles(Vector2 p, int n, Color c, float speed) {
    int cap = save.quality == 0 ? 120 : save.quality == 1 ? 300 : 600;
    for (int i = 0; i < n && (int)particles.size() < cap; i++) {
        float a = (rand() % 628) / 100.0f, sp = speed * (0.3f + (rand() % 100) / 100.0f);
        particles.push_back({p, {cosf(a) * sp, sinf(a) * sp - 30}, 0, 0.8f + (rand() % 100) / 80.0f,
                             2.0f + (rand() % 30) / 10.0f, c});
    }
}
void Game::DrawParticles(float dt) {
    for (size_t i = 0; i < particles.size();) {
        Particle& p = particles[i];
        p.life += dt; p.pos.x += p.vel.x * dt; p.pos.y += p.vel.y * dt; p.vel.y -= 18 * dt;
        if (p.life >= p.maxLife) { particles.erase(particles.begin() + i); continue; }
        float a = 1.0f - p.life / p.maxLife;
        DrawCircleV(p.pos, p.size, FadeC(p.col, a * 0.85f));
        i++;
    }
}
void Game::DrawBg(Texture2D tex, bool ok, float darken) {
    if (ok) {
        float scale = fmaxf(VW / tex.width, VH / tex.height);
        float w = tex.width * scale, h = tex.height * scale;
        // slow cinematic drift
        float dx = sinf((float)time * 0.05f) * 12, dy = cosf((float)time * 0.04f) * 8;
        DrawTexturePro(tex, {0, 0, (float)tex.width, (float)tex.height},
                       {(VW - w) / 2 + dx, (VH - h) / 2 + dy, w, h}, {0, 0}, 0, WHITE);
    } else {
        DrawRectangleGradientV(0, 0, (int)VW, (int)VH, {16, 10, 44, 255}, {6, 8, 26, 255});
        for (int i = 0; i < 140; i++) {
            float x = fmodf(i * 137.5f, VW), y = fmodf(i * 89.3f, VH);
            DrawCircleV({x, y}, 1.4f, FadeC(WHITE, 0.35f + 0.3f * sinf((float)time + i)));
        }
    }
    if (darken > 0) DrawRectangle(0, 0, (int)VW, (int)VH, FadeC(BLACK, darken));
}
void Game::DrawBg4(int idx, Texture2D fallback, bool fallbackOk, float darken) {
    // Phase-4 backgrounds are exact 1920x1080: draw 1:1, no drift, so the
    // sharp preview art aligns with the measured UI coordinates.
    if (idx >= 0 && idx < 10 && bg4Ok[idx]) {
        DrawTexturePro(bg4[idx], {0, 0, (float)bg4[idx].width, (float)bg4[idx].height},
                       {0, 0, VW, VH}, {0, 0}, 0, WHITE);
        if (darken > 0) DrawRectangle(0, 0, (int)VW, (int)VH, FadeC(BLACK, darken));
    } else {
        DrawBg(fallback, fallbackOk, darken);
    }
}
void Game::Go(Screen s) {
    screen = s;
    if (s == Screen::Title) { const SongInfo* a = FindSong("A01"); if (a) audio.PlayBgm(SongPath(a)); }
    if (s == Screen::Lobby) { const SongInfo* a = FindSong("A02"); if (a) audio.PlayBgm(SongPath(a)); }
    if (s == Screen::Chapter || s == Screen::SongSelect) { const SongInfo* a = FindSong("A05"); if (a) audio.PlayBgm(SongPath(a)); }
    if (s == Screen::Shop) { const SongInfo* a = FindSong("A04"); if (a) audio.PlayBgm(SongPath(a)); }
    if (s == Screen::Settings) { const SongInfo* a = FindSong("A03"); if (a) audio.PlayBgm(SongPath(a)); }
    if (s == Screen::Mods || s == Screen::ModSongs || s == Screen::FilePick ||
        s == Screen::Missions || s == Screen::Season || s == Screen::StoryList) {
        const SongInfo* a = FindSong("A02"); if (a) audio.PlayBgm(SongPath(a));
    }
}
void Game::BuildSongList() {
    songList.clear();
    for (int i = 0; i < kSongCount; i++) {
        std::string g = kSongs[i].group;
        if (songMode == 0 && g == "chapter1") songList.push_back(&kSongs[i]);
        if (songMode == 2 && g == "extra") songList.push_back(&kSongs[i]);
        if (songMode == 1 && (g == "chapter1" || g == "extra")) songList.push_back(&kSongs[i]);
    }
    if (songSel >= (int)songList.size()) songSel = 0;
}
void Game::CheckAchievements() {
    auto unlock = [&](const char* id) {
        if (!save.achievements[id]) { save.achievements[id] = true; ShowToast(std::string("成就解鎖")); }
    };
    if (save.playCount >= 1) unlock("first_play");
    if (save.chapter1Cleared) unlock("chapter1_clear");
    int ownedCount = 0; for (auto& kv : save.owned) if (kv.second) ownedCount++;
    if (ownedCount >= 3) unlock("collector3");
    if (save.totalPlaySec >= 3600) unlock("play_1h");
}
void Game::Frame(float dt) {
    time += dt;
    audio.Update(dt);
    PollGoogleLogin();
    // Virtual 1920x1080 canvas, letterboxed into ANY window/screen size.
    // This is the fix for the cropped/zoomed screen: the game always
    // renders the full canvas and scales it to fit, never crops.
    if (!canvasOk) {
        canvas = LoadRenderTexture(1920, 1080);
        SetTextureFilter(canvas.texture, TEXTURE_FILTER_BILINEAR);
        canvasOk = canvas.id != 0;
    }
    float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
    float scale = fminf(sw / VW, sh / VH);
    if (scale <= 0) scale = 1;
    Vector2 offset{(sw - VW * scale) / 2, (sh - VH * scale) / 2};
    Vector2 m = GetMousePosition();
    Vector2 rawMouse{(m.x - offset.x) / scale, (m.y - offset.y) / scale};
    if (mouseRawPrev.x < 0 || shotMode || save.mouseSens == 1.0f) {
        mouse = rawMouse;
    } else {
        mouse.x += (rawMouse.x - mouseRawPrev.x) * save.mouseSens;
        mouse.y += (rawMouse.y - mouseRawPrev.y) * save.mouseSens;
    }
    if (mouse.x < 0) mouse.x = 0; if (mouse.x > VW) mouse.x = VW;
    if (mouse.y < 0) mouse.y = 0; if (mouse.y > VH) mouse.y = VH;
    mouseRawPrev = rawMouse;
    click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    clickDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    if (click) SpawnParticles(mouse, 10, COL_GOLD, 90);

    if (canvasOk) BeginTextureMode(canvas);
    else { BeginDrawing(); }
    ClearBackground(BLACK);
    switch (screen) {
        case Screen::Boot: ScrBoot(dt); break;
        case Screen::Title: ScrTitle(dt); break;
        case Screen::Lobby: ScrLobby(dt); break;
        case Screen::Chapter: ScrChapter(dt); break;
        case Screen::SongSelect: ScrSongSelect(dt); break;
        case Screen::Story: ScrStory(dt); break;
        case Screen::Play: ScrPlay(dt); break;
        case Screen::Result: ScrResult(dt); break;
        case Screen::Settings: ScrSettings(dt); break;
        case Screen::Shop: ScrShop(dt); break;
        case Screen::Event: ScrEvent(dt); break;
        case Screen::Collection: ScrCollection(dt); break;
        case Screen::Achievements: ScrAchievements(dt); break;
        case Screen::Report: ScrReport(dt); break;
        case Screen::StoryList: ScrStoryList(dt); break;
        case Screen::Missions: ScrMissions(dt); break;
        case Screen::Season: ScrSeason(dt); break;
        case Screen::Mods: ScrMods(dt); break;
        case Screen::ModSongs: ScrModSongs(dt); break;
        case Screen::ModLoading: ScrModLoading(dt); break;
        case Screen::FilePick: ScrFilePick(dt); break;
        case Screen::DevMenu: ScrDevMenu(dt); break;
        case Screen::DevEditor: ScrDevEditor(dt); break;
        case Screen::Account: ScrAccount(dt); break;
    }
    if (screen == Screen::Play && lua.loaded) lua.DrawOverlay();
    DrawModal();
    DrawParticles(dt);
    if (time < toastUntil && !toast.empty()) {
        float w = TextW(toast.c_str(), 30) + 70;
        DrawBlade({VW/2 - w/2, VH - 120, w, 56}, FadeC(COL_INK, 0.88f), FadeC(COL_GOLD, 0.8f));
        DrawTextC(toast.c_str(), VW/2, VH - 108, 30, COL_PALE);
    }
    DrawDevConfirm();
    DrawProfilePopup();
    DrawDisplayConfirm();
    // custom cursor (equipped skin changes color)
    Color cursorCol = save.equippedCursor == "cursor_azure" ? COL_CYAN
                    : save.equippedCursor == "cursor_scarlet" ? Color{255,150,190,255}
                    : COL_GOLD;
    DrawThinRing(mouse.x, mouse.y, clickDown ? 13 : 17, FadeC(cursorCol, 0.95f), 2.0f);
    DrawIcon(Icon::Star, mouse.x, mouse.y, 7, COL_PALE);
    if (canvasOk) {
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(canvas.texture, {0, 0, VW, -VH},
                       {offset.x, offset.y, VW * scale, VH * scale},
                       {0, 0}, 0, WHITE);
        EndDrawing();
    } else EndDrawing();
    mousePrev = mouse;
}

// ---------------- Boot / Title ----------------
void Game::ScrBoot(float dt) {
    (void)dt;
    DrawRectangle(0, 0, (int)VW, (int)VH, BLACK);
    for (int i = 0; i < 90; i++) {
        float x = fmodf(i * 211.7f, VW), y = fmodf(i * 131.3f, VH);
        DrawCircleV({x, y}, 1.3f, FadeC(WHITE, 0.25f + 0.25f * sinf((float)time * 1.5f + i)));
    }
    double t = time - bootStart;
    float in = fminf(1.0f, (float)t / 1.2f);
    float cx = VW / 2, cy = 470;
    // avatar with halo rings (real avatar image)
    DrawThinRing(cx, cy, 215, FadeC(COL_VIOLET, 0.55f * in), 2.0f);
    DrawThinRing(cx, cy, 196, FadeC(COL_CYAN, 0.8f * in), 2.5f);
    float rot = (float)time * 0.6f;
    for (int i = 0; i < 3; i++) {
        float a = rot + i * 2.094f;
        DrawCircleV({cx + cosf(a) * 215, cy + sinf(a) * 215}, 4, FadeC(COL_GOLD, in));
    }
    if (texOk[5]) {
        float s = 372 * (0.85f + 0.15f * in);
        DrawTexturePro(avatar, {0,0,(float)avatar.width,(float)avatar.height},
                       {cx - s/2, cy - s/2, s, s}, {0,0}, 0, FadeC(WHITE, in));
    } else {
        DrawIcon(Icon::Star, cx, cy, 90, FadeC(COL_GOLD, in));
    }
    // left brand slides from left, right brand from right
    float slide = fminf(1.0f, fmaxf(0.0f, ((float)t - 0.8f) / 0.9f));
    float ease = 1 - powf(1 - slide, 3);
    float lx = 330 - (1 - ease) * 420, rx = VW - 330 + (1 - ease) * 420;
    DrawIcon(Icon::Earth, lx, cy - 95, 44, FadeC(COL_PALE, ease));
    DrawTextC("Meta Muse AI", lx, cy - 25, 52, FadeC(COL_PALE, ease), true);
    DrawTextC("讓靈感開始成形", lx, cy + 42, 28, FadeC(COL_CYAN, ease));
    DrawTextC("阿柚 gamer", rx, cy - 55, 64, FadeC(COL_PALE, ease), true);
    DrawLineEx({rx - 150, cy + 28}, {rx + 150, cy + 28}, 2, FadeC(COL_GOLD, ease));
    DrawTextC("A H   Y O O   G A M E R", rx, cy + 45, 24, FadeC(COL_GOLD, ease));
    // loading steps (assets already loaded in Init; steps reflect real load order)
    const char* steps[] = {"正在初始化遊戲……", "載入角色資料……", "載入音樂資料……",
                           "建立星環系統……", "載入完成！"};
    int step = (int)fminf(4, t / 1.1);
    float prog = fminf(1.0f, (float)t / 5.0f);
    DrawLineEx({VW/2 - 420, 905}, {VW/2 + 420, 905}, 2, FadeC(WHITE, 0.25f));
    DrawLineEx({VW/2 - 420, 905}, {VW/2 - 420 + 840 * prog, 905}, 3, COL_GOLD);
    DrawIcon(Icon::Star, VW/2, 905, 14, COL_GOLD);
    DrawTextC(steps[step], VW/2, 935, 28, FadeC(COL_PALE, 0.9f));
    if (t > 5.6 || (t > 1.2 && (click || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))))
        Go(Screen::Title);
}
void Game::ScrTitle(float dt) {
    (void)dt;
    // Preview 09 measured layout: golden oval ring, ASTRA right reaching
    // for the star over the earth arc, big serif title left-center,
    // 點擊開始遊戲 with gold rules, loading bar along the bottom.
    DrawBg4(8, bgTitle, texOk[0], 0.0f);
    // top-left brand + real version
    DrawIcon(Icon::Earth, 62, 58, 27, COL_GOLD);
    DrawTextSpacedL("AH YOO~", 104, 30, 34, COL_PALE, 3, true);
    DrawTextL("ECHOES OF EARTH", 106, 72, 21, FadeC(COL_CYAN, 0.9f));
    DrawLineEx({330, 34}, {330, 92}, 1.4f, FadeC(WHITE, 0.35f));
    DrawTextL("v0.3.1", 352, 46, 26, FadeC(WHITE, 0.85f));
    // top-right round icon buttons (settings / account)
    struct TopBtn { Icon icon; Screen target; };
    const TopBtn tops[2] = {{Icon::Gear, Screen::Settings}, {Icon::Star, Screen::Account}};
    for (int i = 0; i < 2; i++) {
        float bx = 1768 + i * 84, by = 62;
        bool h = MouseInCircle(mouse, bx, by, 34);
        DrawCircleV({bx, by}, 34, FadeC(COL_INK, 0.75f));
        DrawThinRing(bx, by, 34, h ? COL_CYAN : FadeC(COL_GOLD, 0.8f), 2.0f);
        if (i == 1 && texOk[5])
            DrawTexturePro(avatar, {0,0,(float)avatar.width,(float)avatar.height},
                           {bx - 30, by - 30, 60, 60}, {0,0}, 0, WHITE);
        else
            DrawIcon(tops[i].icon, bx, by, 19, COL_PALE);
        if (h && click) {
            if (tops[i].target == Screen::Settings) settingsReturn = Screen::Title;
            Go(tops[i].target);
            return;
        }
    }
    // title block left-center (preview ASTRA position)
    float tx = 610;
    DrawTextSpacedC("RHYTHM OF THE STARS", tx, 268, 27, FadeC(COL_GOLD, 0.95f), 8);
    DrawGoldRule(tx, 322, 330);
    DrawTextC("AH YOO~", tx, 340, 176, COL_PALE, true);
    DrawTextSpacedC("阿 柚 ： 地 球 的 回 聲", tx, 532, 40, FadeC(WHITE, 0.95f), 6);
    DrawGoldRule(tx, 606, 250);
    DrawTextSpacedC("ECHOES OF EARTH", tx, 628, 27, FadeC(COL_CYAN, 0.95f), 7);
    float blink = 0.6f + 0.4f * sinf((float)time * 2.4f);
    DrawLineEx({tx - 360, 742}, {tx - 210, 742}, 1.6f, FadeC(COL_GOLD, blink));
    DrawLineEx({tx + 210, 742}, {tx + 360, 742}, 1.6f, FadeC(COL_GOLD, blink));
    DrawTextC("點擊開始遊戲", tx, 712, 52, FadeC(Color{255, 232, 180, 255}, blink), true);
    DrawTextSpacedC("CLICK TO START", tx, 780, 22, FadeC(WHITE, 0.8f * blink), 6);
    // bottom loading bar (assets are loaded; bar reflects real readiness)
    DrawLineEx({300, 1002}, {1620, 1002}, 2, FadeC(WHITE, 0.3f));
    DrawLineEx({300, 1002}, {1620, 1002}, 3.4f, COL_GOLD);
    DrawIcon(Icon::Star, 300, 1002, 13, COL_GOLD);
    DrawIcon(Icon::Star, 1620, 1002, 13, COL_GOLD);
    DrawTextC("載入完成", VW/2, 1018, 27, COL_PALE);
    DrawTextSpacedC("LOADING COMPLETE", VW/2, 1050, 17, FadeC(COL_GOLD, 0.85f), 5);
    // bottom-left sound note, bottom-right credit
    DrawIcon(Icon::Note, 78, 942, 26, COL_GOLD);
    DrawTextL("SOUND / LIGHT / TIME", 122, 918, 22, FadeC(WHITE, 0.85f));
    DrawTextL("八方星環 · 真音訊時鐘判定", 122, 950, 23, FadeC(COL_CYAN, 0.85f));
    DrawTextL("© AHYOO GAMER", 1652, 1018, 23, FadeC(WHITE, 0.8f));
    DrawTextL("ALL RIGHTS RESERVED", 1652, 1048, 18, FadeC(WHITE, 0.6f));
    if (click || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
        SpawnParticles({VW/2, VH/2}, 90, COL_GOLD, 420);
        Go(Screen::Lobby);
    }
}


// ---------------- Lobby (circular star-ring menu, all buttons) ----------------
struct MenuItem { const char* label; const char* sub; Icon icon; Screen target; int songMode; };
static const MenuItem kMenu[13] = {
    {"開始遊戲", "START GAME · 開始你的旅程", Icon::Play, Screen::Chapter, 0},
    {"設定", "SETTINGS · 完整設定", Icon::Gear, Screen::Settings, 0},
    {"回報", "REPORT · 回報問題", Icon::Bell, Screen::Report, 0},
    {"自由遊玩", "FREE PLAY · 自由演奏", Icon::Music, Screen::SongSelect, 1},
    {"模組", "MODS · 自製歌曲與 Lua", Icon::Diamond, Screen::Mods, 0},
    {"成就", "ACHIEVEMENTS · 成就紀錄", Icon::Trophy, Screen::Achievements, 0},
    {"收藏", "COLLECTION · 收藏與角色", Icon::Note, Screen::Collection, 0},
    {"活動", "EVENT · 限時活動", Icon::Star, Screen::Event, 0},
    {"商店", "SHOP · 小小奇蹟商店", Icon::Bag, Screen::Shop, 0},
    {"季節", "SEASON · 季節活動", Icon::Earth, Screen::Season, 0},
    {"任務", "MISSIONS · 每日任務", Icon::Calendar, Screen::Missions, 0},
    {"劇情", "STORY · 對話回顧", Icon::Heart, Screen::StoryList, 0},
    {"故事模式", "STORY MODE · 章節與劇情", Icon::Book, Screen::Chapter, 0},
};
void Game::ScrLobby(float dt) {
    (void)dt;
    // Preview 01 measured layout (1920x1080): golden ring center (665,560)
    // R=395, selected button enlarged at top, ASTRA standee right, player
    // pill top-right. 13 real buttons ride the ring (preview shows 10).
    DrawBg4(0, bgLobby3, tex3Ok[0], 0.0f);
    if (IsKeyPressed(KEY_F3) && !devConfirm) { devConfirm = true; audio.PlayUi(1); }
    const float cx = 665, cy = 560, R = 395;
    // golden star ring (double hairline + tick marks, preview)
    DrawThinRing(cx, cy, R, FadeC(COL_GOLD, 0.8f), 2.4f);
    DrawThinRing(cx, cy, R - 64, FadeC(COL_GOLD, 0.38f), 1.4f);
    DrawThinRing(cx, cy, R + 52, FadeC(COL_CYAN, 0.2f), 1.2f);
    for (int i = 0; i < 72; i++) {
        float a = i * 6.28318f / 72 + (float)time * 0.012f;
        float r1 = R + 52, r2 = R + (i % 6 == 0 ? 76 : 64);
        DrawLineEx({cx + cosf(a) * r1, cy + sinf(a) * r1},
                   {cx + cosf(a) * r2, cy + sinf(a) * r2}, 1.4f, FadeC(COL_GOLD, 0.5f));
    }
    if (!devConfirm && !profilePopup) {
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN)) {
            lobbyHover = (lobbyHover + 1) % 13; audio.PlayUi(0);
        }
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP)) {
            lobbyHover = (lobbyHover + 12) % 13; audio.PlayUi(0);
        }
    }
    int hover = -1;
    for (int i = 0; i < 13; i++) {
        float a = -1.5708f + i * 6.28318f / 13;
        float x = cx + cosf(a) * R, y = cy + sinf(a) * R;
        float r = (i == lobbyHover) ? 104 : 62;
        if (MouseInCircle(mouse, x, y, r)) hover = i;
    }
    if (hover >= 0 && hover != lobbyHover && !devConfirm) { lobbyHover = hover; audio.PlayUi(0); }
    auto activate = [&](int i) {
        float a = -1.5708f + i * 6.28318f / 13;
        SpawnParticles({cx + cosf(a) * R, cy + sinf(a) * R}, 26, COL_CYAN, 200);
        audio.PlayUi(1);
        chapterStoryMode = std::string(kMenu[i].label) == "故事模式";
        if (kMenu[i].target == Screen::SongSelect) { songMode = kMenu[i].songMode; BuildSongList(); }
        if (kMenu[i].target == Screen::Settings) settingsReturn = Screen::Lobby;
        if (kMenu[i].target == Screen::Mods) RefreshMods();
        Go(kMenu[i].target);
    };
    for (int i = 0; i < 13; i++) {
        float a = -1.5708f + i * 6.28318f / 13;
        float x = cx + cosf(a) * R, y = cy + sinf(a) * R;
        bool sel = i == lobbyHover;
        float r = sel ? 104 : 62;
        if (sel) {
            DrawCircleV({x, y}, r + 30, FadeC(COL_GOLD, 0.22f));
            DrawThinRing(x, y, r + 16, FadeC(COL_GOLD, 0.6f), 2.0f);
        }
        DrawCircleV({x, y}, r, FadeC(Color{14, 18, 48, 255}, sel ? 0.9f : 0.78f));
        DrawCircleV({x - r * 0.32f, y - r * 0.38f}, r * 0.42f, FadeC(WHITE, 0.12f));
        DrawThinRing(x, y, r, FadeC(sel ? COL_GOLD : Color{205, 214, 242, 255},
                                    sel ? 1.0f : 0.8f), sel ? 3.8f : 2.2f);
        DrawThinRing(x, y, r - 10, FadeC(COL_GOLD, 0.4f), 1.2f);
        DrawIcon(kMenu[i].icon, x, y - (sel ? 30 : 10), sel ? 40 : 30,
                 sel ? COL_PALE : FadeC(COL_GOLD, 0.98f));
        if (sel) {
            DrawTextC(kMenu[i].label, x, y + 22, 38, COL_PALE, true);
            std::string en = kMenu[i].sub;
            size_t dot = en.find(" · ");
            if (dot != std::string::npos) en = en.substr(0, dot);
            DrawTextSpacedC(en.c_str(), x, y + 66, 16, FadeC(COL_GOLD, 0.9f), 3);
        } else {
            // label under the circle, shadowed like the preview
            DrawTextC(kMenu[i].label, x + 2, y + r + 10, 28, FadeC(BLACK, 0.75f));
            DrawTextC(kMenu[i].label, x, y + r + 8, 28, FadeC(WHITE, 0.95f));
        }
        if (sel && click && hover == i && !devConfirm && !profilePopup) activate(i);
    }
    if (IsKeyPressed(KEY_ENTER) && !devConfirm && !profilePopup) activate(lobbyHover);
    // ring center: big feature name (preview 開始遊戲 / START GAME / subtitle)
    DrawGoldRule(cx, cy - 108, 240);
    DrawTextC(kMenu[lobbyHover].label, cx, cy - 78, 92, COL_PALE, true);
    {
        // split "START GAME · 開始你的旅程" into english + chinese lines
        std::string sub = kMenu[lobbyHover].sub;
        size_t dot = sub.find(" · ");
        std::string en = dot == std::string::npos ? sub : sub.substr(0, dot);
        std::string zh = dot == std::string::npos ? "" : sub.substr(dot + 4);
        DrawTextSpacedC(en.c_str(), cx, cy + 38, 27, FadeC(COL_GOLD, 0.95f), 7);
        if (!zh.empty()) DrawTextC(zh.c_str(), cx, cy + 84, 31, FadeC(WHITE, 0.92f));
    }
    // top-left logo (real game name)
    DrawIcon(Icon::Star, 62, 58, 27, COL_GOLD);
    DrawTextSpacedL("ECHOES OF EARTH", 104, 30, 35, COL_PALE, 3, true);
    DrawTextL("阿柚：地球的回聲 · 星夜大廳", 106, 76, 25, FadeC(COL_CYAN, 0.92f));
    // top-right player pill: avatar+name+level (click = Google account page),
    // coins, diamonds, gear. Real save data only.
    Rectangle bar{1122, 20, 776, 92};
    DrawPill(bar, FadeC(Color{10, 12, 38, 255}, 0.82f), FadeC(COL_GOLD, 0.65f), 1.8f);
    Rectangle profileHit{bar.x + 8, bar.y + 6, 330, 80};
    bool profileHover = MouseInRect(mouse, profileHit);
    if (profileHover) DrawPill(profileHit, FadeC(COL_GOLD, 0.16f), FadeC(COL_GOLD, 0.9f), 2.0f);
    if (texOk[5]) DrawTexturePro(avatar, {0,0,(float)avatar.width,(float)avatar.height},
                                  {bar.x + 16, bar.y + 10, 72, 72}, {0,0}, 0, WHITE);
    else DrawIcon(Icon::Star, bar.x + 52, bar.y + 46, 30, COL_GOLD);
    DrawThinRing(bar.x + 52, bar.y + 46, 40, profileHover ? COL_CYAN : COL_GOLD, 2.6f);
    DrawTextL(save.playerName.c_str(), bar.x + 104, bar.y + 10, 33, COL_PALE);
    char buf[160];
    bool signedIn = !save.googleSub.empty();
    snprintf(buf, sizeof buf, "Lv. %d", save.playerLevel);
    DrawTextL(buf, bar.x + 104, bar.y + 50, 25, COL_CYAN);
    float expFrac = (save.playCount % 5) / 5.0f;
    DrawLineEx({bar.x + 176, bar.y + 66}, {bar.x + 176 + 118, bar.y + 66}, 5,
               FadeC(WHITE, 0.22f));
    DrawLineEx({bar.x + 176, bar.y + 66}, {bar.x + 176 + 118 * expFrac, bar.y + 66}, 5,
               COL_GOLD);
    DrawTextL(signedIn ? "Google 已綁定" : "點擊登入 Google",
              bar.x + 104, bar.y + 74, 18,
              profileHover ? COL_CYAN : FadeC(WHITE, 0.62f));
    if (profileHover && click && !devConfirm) { audio.PlayUi(1); Go(Screen::Account); }
    DrawLineEx({bar.x + 352, bar.y + 18}, {bar.x + 352, bar.y + 74}, 1.4f,
               FadeC(WHITE, 0.3f));
    DrawIcon(Icon::Coin, bar.x + 392, bar.y + 46, 20, COL_GOLD);
    DrawTextL(FormatNum(save.currency).c_str(), bar.x + 424, bar.y + 29, 33, COL_PALE);
    DrawThinRing(bar.x + 540, bar.y + 46, 17, FadeC(COL_GOLD, 0.85f), 2.0f);
    DrawTextC("+", bar.x + 540, bar.y + 31, 30, COL_GOLD);
    if (MouseInCircle(mouse, bar.x + 540, bar.y + 46, 20) && click) Go(Screen::Shop);
    DrawIcon(Icon::Diamond, bar.x + 592, bar.y + 46, 19, COL_CYAN);
    DrawTextL(FormatNum(save.diamonds).c_str(), bar.x + 622, bar.y + 29, 33, COL_PALE);
    bool gearHover = MouseInCircle(mouse, bar.x + 728, bar.y + 46, 34);
    DrawCircleV({bar.x + 728, bar.y + 46}, 34, FadeC(COL_INK, 0.88f));
    DrawThinRing(bar.x + 728, bar.y + 46, 34, gearHover ? COL_CYAN : COL_GOLD, 2.2f);
    DrawIcon(Icon::Gear, bar.x + 728, bar.y + 46, 20, COL_PALE);
    if (gearHover && click) { settingsReturn = Screen::Lobby; Go(Screen::Settings); }
    // bottom bar: real clock left, ENTER hint center, links right
    {
        std::time_t t = std::time(nullptr); std::tm tmv{};
#ifdef _WIN32
        localtime_s(&tmv, &t);
#else
        localtime_r(&t, &tmv);
#endif
        snprintf(buf, sizeof buf, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
        DrawIcon(Icon::Star, 58, VH - 66, 15, FadeC(COL_GOLD, 0.9f));
        DrawTextL(buf, 86, VH - 84, 30, COL_PALE);
        DrawTextL("星圖觀測中 · F3 開發者模式", 86, VH - 48, 23, FadeC(WHITE, 0.75f));
    }
    DrawTextC("按下  ENTER  開始", cx, cy + 150, 25, FadeC(WHITE, 0.72f));
    const char* links[] = {"公告", "版本 v0.3.1", "問題回報"};
    Icon linkIcons[] = {Icon::Bell, Icon::Book, Icon::Star};
    float lx = 1390;
    for (int i = 0; i < 3; i++) {
        float w = TextW(links[i], 27) + 44;
        bool h = MouseInRect(mouse, {lx, VH - 66, w, 40});
        DrawIcon(linkIcons[i], lx + 16, VH - 46, 15, h ? COL_CYAN : COL_GOLD);
        DrawTextL(links[i], lx + 40, VH - 62, 27, h ? COL_CYAN : FadeC(WHITE, 0.92f));
        if (h && click && !devConfirm) {
            if (i == 0) Go(Screen::Event);
            else if (i == 1) ShowToast("AH YOO~ : ECHOES OF EARTH v0.3.1");
            else Go(Screen::Report);
        }
        lx += w + 30;
    }
}

// ---------------- Chapter select (4 entries) ----------------
void Game::ScrChapter(float dt) {
    (void)dt;
    // Preview 05 measured layout: title top-left, four tall chapter cards
    // (x 245/655/1065/1475, w370, y150 h620), ASTRA dialogue panel below,
    // 劇情回顧 / 開始章節 pill buttons bottom-right.
    DrawBg4(4, bgChapter, texOk[2], 0.0f);
    DrawIcon(Icon::Star, 58, 58, 24, COL_GOLD);
    DrawTextL(chapterStoryMode ? "故事模式" : "章節選擇", 96, 22, 62, COL_PALE, true);
    DrawTextSpacedL("STORY", 100, 94, 24, COL_GOLD, 8);
    DrawTextL("第一章 · 在星光未眠之夜", 100, 130, 26, FadeC(COL_CYAN, 0.92f));
    // top-right: help / settings / real currency
    char buf[128];
    float rx = 1452;
    DrawThinRing(rx, 56, 30, FadeC(COL_GOLD, 0.8f), 2.0f);
    DrawTextC("?", rx, 38, 34, COL_PALE);
    bool gearH = MouseInCircle(mouse, rx + 84, 56, 30);
    DrawThinRing(rx + 84, 56, 30, gearH ? COL_CYAN : FadeC(COL_GOLD, 0.8f), 2.0f);
    DrawIcon(Icon::Gear, rx + 84, 56, 18, COL_PALE);
    if (gearH && click) { settingsReturn = Screen::Chapter; Go(Screen::Settings); return; }
    DrawIcon(Icon::Coin, rx + 170, 56, 18, COL_GOLD);
    DrawTextL(FormatNum(save.currency).c_str(), rx + 200, 40, 31, COL_PALE);
    DrawIcon(Icon::Diamond, rx + 300, 56, 17, COL_CYAN);
    DrawTextL(FormatNum(save.diamonds).c_str(), rx + 330, 40, 31, COL_PALE);

    struct Ch { const char* no; const char* name; const char* sub; const char* desc;
                bool open; int mode; };
    static const Ch chs[4] = {
        {"CHAPTER 01", "HEAL\nYOUR HEART", "治癒你的心",
         "在遙遠的星海邊，學會與自己和解。", true, 0},
        {"CHAPTER 02", "FIND\nYOUR JOY", "尋找你的快樂",
         "尚未解鎖", false, -1},
        {"CHAPTER 03", "RECALL\nTHE WORLD", "回憶世界",
         "尚未解鎖", false, -1},
        {"EXTRA", "遊玩\n更多", "MORE STORIES",
         "額外歌曲 E01–E09", true, 2},
    };
    const float pw = 330, ph = 620, y0 = 150;
    int selected = -1;
    for (int i = 0; i < 4; i++) {
        float x = 245 + i * 395;
        float shake = (i == lockShakeIdx && time < lockShakeUntil)
                      ? sinf((float)time * 55) * 7 : 0;
        Rectangle r{x + shake, y0, pw, ph};
        bool hover = MouseInRect(mouse, r);
        if (hover) selected = i;
        // card art (preview crop; portal fallback), grey wash when locked
        Color tint = chs[i].open ? WHITE : Color{198, 200, 214, 255};
        if (artChapterOk[i]) {
            DrawTexturePro(artChapter[i],
                           {0, 0, (float)artChapter[i].width, (float)artChapter[i].height},
                           r, {0,0}, 0, tint);
        } else if (portalOk[i]) {
            DrawTexturePro(portals[i], {0, 0, (float)portals[i].width, (float)portals[i].height},
                           r, {0,0}, 0, tint);
        } else {
            DrawRectangleRec(r, chs[i].open ? Color{52,30,86,255} : Color{40,42,52,255});
        }
        DrawRectangleGradientV((int)r.x, (int)r.y, (int)pw, 300,
                               FadeC(BLACK, 0.2f), FadeC(BLACK, 0));
        DrawRectangleGradientV((int)r.x, (int)(r.y + ph - 300), (int)pw, 300,
                               FadeC(BLACK, 0), FadeC(BLACK, 0.34f));
        if (!chs[i].open) DrawRectangleRec(r, FadeC(Color{66,68,82,255}, 0.07f));
        DrawRectangleLinesEx(r, hover && chs[i].open ? 3.6f : 2.2f,
                             FadeC(chs[i].open ? COL_GOLD : Color{175,178,195,255},
                                   hover ? 1.0f : 0.85f));
        DrawRectangleLinesEx({r.x + 7, r.y + 7, pw - 14, ph - 14}, 1.0f,
                             FadeC(COL_GOLD, chs[i].open ? 0.4f : 0.18f));
        DrawIcon(Icon::Star, r.x + pw/2, r.y + 34, 12, COL_GOLD);
        DrawTextSpacedC(chs[i].no, r.x + pw/2, r.y + 56, 23,
                        FadeC(WHITE, 0.9f), 5);
        DrawTextC(chs[i].name, r.x + pw/2, r.y + 96, i == 3 ? 66 : 52,
                  COL_PALE, true);
        DrawTextC(chs[i].sub, r.x + pw/2, r.y + (i == 3 ? 248 : 232), 30,
                  FadeC(WHITE, 0.92f));
        if (chs[i].open) {
            DrawTextC(chs[i].desc, r.x + pw/2, r.y + ph - 118, 25,
                      FadeC(COL_CYAN, 0.95f));
            if (i == 0) {
                int read = 0;
                for (auto& kv : save.storyRead) if (kv.second) read++;
                for (int sIdx = 0; sIdx < 3; sIdx++)
                    DrawIcon(Icon::Star, r.x + pw/2 - 44 + sIdx * 44, r.y + ph - 62,
                             17, sIdx < (read + 1) / 2 ? COL_GOLD : FadeC(WHITE, 0.35f));
                snprintf(buf, sizeof buf, "%02d / 06 段劇情", read);
                DrawTextC(buf, r.x + pw/2, r.y + ph - 40, 22, FadeC(WHITE, 0.85f));
            } else {
                DrawIcon(Icon::Music, r.x + pw/2, r.y + ph - 62, 24, COL_GOLD);
            }
        } else {
            DrawIcon(Icon::Lock, r.x + pw/2, r.y + 400, 42,
                     Color{205, 208, 224, 255});
            DrawTextC("尚未解鎖", r.x + pw/2, r.y + ph - 118, 32, COL_PALE);
            DrawTextC("完成前置章節後開啟", r.x + pw/2, r.y + ph - 72, 24,
                      FadeC(WHITE, 0.75f));
        }
        if (hover && click) {
            if (chs[i].open) {
                songMode = chs[i].mode; songSel = 0; BuildSongList();
                audio.PlayUi(1);
                Go(Screen::SongSelect);
                return;
            }
            lockShakeIdx = i; lockShakeUntil = time + 0.45;
            ShowToast("尚未開放 — 敬請期待");
            audio.PlayUi(3);
        }
    }
    (void)selected;
    // ASTRA dialogue panel (preview bottom)
    Rectangle box{245, 800, 1430, 182};
    DrawGlassPanel(box, 0.9f);
    if (artAstraFaceOk) {
        DrawTexturePro(artAstraFace,
                       {0, 0, (float)artAstraFace.width, (float)artAstraFace.height},
                       {box.x + 22, box.y + 18, 340, 146}, {0,0}, 0, WHITE);
        DrawRectangleLinesEx({box.x + 22, box.y + 18, 340, 146}, 1.8f,
                             FadeC(COL_GOLD, 0.8f));
    }
    DrawTextL("ASTRA", box.x + 400, box.y + 22, 36, COL_PALE, true);
    DrawTextL("阿絲特莉亞 · 星際情緒觀測員", box.x + 545, box.y + 32, 25,
              FadeC(COL_CYAN, 0.92f));
    DrawTextL("「如果心裡的聲音太吵了，就先靠在我這裡休息一下吧。",
              box.x + 400, box.y + 76, 31, COL_PALE);
    DrawTextL("我們一起，慢慢找回屬於自己的光。」",
              box.x + 400, box.y + 118, 31, COL_PALE);
    DrawTextL("—— 第一章「治癒你的心」序幕 · 在星光未眠之夜",
              box.x + 400, box.y + 152, 23, FadeC(WHITE, 0.7f));
    // bottom-left back, bottom-right pill buttons
    bool backH = MouseInRect(mouse, {36, VH - 70, 220, 48});
    DrawIcon(Icon::Back, 62, VH - 46, 18, backH ? COL_CYAN : COL_GOLD);
    DrawTextL("返回", 96, VH - 64, 30, backH ? COL_CYAN : COL_PALE);
    DrawTextL("Esc", 176, VH - 62, 24, FadeC(WHITE, 0.65f));
    if (backH && click) { Go(Screen::Lobby); return; }
    Rectangle review{1246, 1000, 300, 66}, start{1572, 1000, 330, 66};
    bool revH = DrawGoldButtonFace(review, mouse, false);
    DrawIcon(Icon::Book, review.x + 62, review.y + 33, 20, COL_GOLD);
    DrawTextC("劇情回顧", review.x + 168, review.y + 8, 32, COL_PALE);
    DrawTextSpacedC("REVIEW", review.x + 168, review.y + 44, 15,
                    FadeC(COL_GOLD, 0.85f), 4);
    if (revH && click) { Go(Screen::StoryList); return; }
    bool startH = DrawGoldButtonFace(start, mouse, true);
    DrawIcon(Icon::Play, start.x + 58, start.y + 33, 20, COL_INK);
    DrawTextC("開始章節", start.x + 180, start.y + 8, 34, COL_INK);
    DrawTextSpacedC("START CHAPTER", start.x + 180, start.y + 46, 15,
                    FadeC(COL_INK, 0.8f), 3);
    if (startH && click) {
        songMode = 0; songSel = 0; BuildSongList(); audio.PlayUi(1);
        Go(Screen::SongSelect); return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}


// ---------------- Song select ----------------
static const char* kDiffName[3] = {"EASY", "NORMAL", "HARD"};
static const char* kDiffFile[3] = {"easy", "normal", "hard"};

void Game::ScrSongSelect(float dt) {
    (void)dt;
    if (songList.empty()) BuildSongList();
    DrawBg4(3, bgSong, texOk[3], songMode == 2 ? 0.35f : 0.18f);
    const SongInfo* sel = songList.empty() ? nullptr : songList[songSel];
    bool extra = songMode == 2;
    DrawTextL(extra ? "EXTRA" : (songMode == 1 ? "FREE PLAY" : "CHAPTER 1"), 64, 46, 44, COL_PALE, true);
    DrawTextL(extra ? "遊玩更多 · 額外歌曲" : (songMode == 1 ? "自由演奏" : "HEAL YOUR HEART"),
              64, 102, 28, FadeC(COL_CYAN, 0.95f));

    float listX = extra ? 1010 : 150;
    float listW = extra ? 790 : 760;
    float listY = extra ? 190 : 210, rowH = extra ? 60 : 92;
    int maxRows = extra ? 9 : 6;
    for (int i = 0; i < (int)songList.size() && i < maxRows; i++) {
        const SongInfo* s = songList[i];
        Rectangle r{listX, listY + i * (rowH + (extra ? 10 : 14)), listW, rowH};
        bool isSel = i == songSel;
        bool hover = MouseInRect(mouse, r);
        DrawRectangleRec(r, FadeC(isSel ? Color{70,52,120,255} : Color{12,14,42,255},
                                  isSel ? 0.94f : 0.86f));
        DrawRectangleLinesEx(r, isSel ? 3.0f : 1.6f,
                             isSel ? COL_GOLD : FadeC(WHITE, 0.32f));
        if (isSel) DrawRectangleRec({r.x, r.y, 6, r.height}, COL_GOLD);
        DrawIcon(Icon::Note, r.x + 58, r.y + rowH/2, 24, isSel ? COL_PALE : COL_GOLD);
        DrawTextL(s->title, r.x + 104, r.y + (extra ? 6 : rowH/2 - 20), extra ? 28 : 33, COL_PALE);
        char buf[96];
        snprintf(buf, sizeof buf, "%s · BPM %.0f · %d:%02d", s->id, s->bpm,
                 (int)s->durationSec / 60, (int)s->durationSec % 60);
        DrawTextL(buf, r.x + 104, r.y + (extra ? 36 : rowH/2 + 18), 20, FadeC(COL_CYAN, 0.9f));
        std::string key = std::string(s->id) + "_" + kDiffFile[difficulty];
        auto it = save.bestScore.find(key);
        if (it != save.bestScore.end()) {
            snprintf(buf, sizeof buf, "BEST %ld", it->second);
            DrawTextL(buf, r.x + listW - TextW(buf, 22) - 44, r.y + 12, 22, FadeC(COL_GOLD, 0.95f));
        }
        if (hover && click) songSel = i;
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && isSel) { /* double-click handled by START */ }
    }
    if (IsKeyPressed(KEY_DOWN)) songSel = (songSel + 1) % (int)songList.size();
    if (IsKeyPressed(KEY_UP)) songSel = (songSel + (int)songList.size() - 1) % (int)songList.size();

    if (extra && sel) {
        // Left: dedicated cover art. Song title is part of the cover image
        // (baked into its lower-left by the art pipeline). Missing cover ->
        // graceful fallback: dark panel + line symbol + title at lower-left.
        Rectangle cover{90, 210, 820, 700};
        Texture2D cov = CoverFor(sel);
        if (cov.id) {
            DrawTexturePro(cov, {0,0,(float)cov.width,(float)cov.height}, cover, {0,0}, 0, WHITE);
        } else {
            DrawRectangleGradientV((int)cover.x, (int)cover.y, (int)cover.width, (int)cover.height,
                                   {34, 24, 72, 255}, {10, 12, 34, 255});
            DrawThinRing(cover.x + cover.width/2, cover.y + 300, 150, FadeC(COL_GOLD, 0.5f), 2.0f);
            DrawThinRing(cover.x + cover.width/2, cover.y + 300, 112, FadeC(COL_CYAN, 0.4f), 1.4f);
            DrawIcon(Icon::Music, cover.x + cover.width/2, cover.y + 300, 74, FadeC(COL_GOLD, 0.9f));
            for (int i = 0; i < 40; i++) {
                float x = cover.x + fmodf(i * 173.3f, cover.width);
                float y = cover.y + fmodf(i * 97.7f, cover.height * 0.7f);
                DrawCircleV({x, y}, 1.6f, FadeC(WHITE, 0.4f));
            }
            DrawRectangleGradientV((int)cover.x, (int)(cover.y + cover.height - 190),
                                   (int)cover.width, 190, FadeC(BLACK, 0), FadeC(BLACK, 0.34f));
            DrawTextL(sel->id, cover.x + 42, cover.y + cover.height - 150, 26, COL_GOLD);
            DrawTextL(sel->title, cover.x + 40, cover.y + cover.height - 112, 46, COL_PALE, true);
            DrawTextL("封面圖製作中", cover.x + 42, cover.y + cover.height - 48, 24, FadeC(COL_CYAN, 0.85f));
        }
        DrawRectangleLinesEx(cover, 2.4f, FadeC(COL_GOLD, 0.85f));
    }

    // Difficulty / speed / start panel
    float px = extra ? 1010 : 1180, pw = extra ? 790 : 640;
    float py = extra ? 828 : 760;
    if (!extra && sel) {
        DrawTextC(sel->title, px + pw/2, 640, 34, COL_PALE, true);
        char buf[128];
        snprintf(buf, sizeof buf, "%.0f BPM · %d:%02d", sel->bpm,
                 (int)sel->durationSec / 60, (int)sel->durationSec % 60);
        DrawTextC(buf, px + pw/2, 690, 25, FadeC(COL_CYAN, 0.95f));
    }
    for (int i = 0; i < 3; i++) {
        Rectangle r{px + i * (pw/3 + 6), py, pw/3 - 8, 58};
        bool isSel = i == difficulty;
        if (isSel) {
            DrawRectangleRec(r, Color{232, 201, 138, 255});
            DrawRectangleLinesEx(r, 2.0f, Color{255, 236, 190, 255});
        } else {
            DrawRectangleRec(r, FadeC(Color{12,14,42,255}, 0.9f));
            DrawRectangleLinesEx(r, 1.6f, FadeC(COL_GOLD, 0.55f));
        }
        DrawTextC(kDiffName[i], r.x + r.width/2, r.y + 14, 29,
                  isSel ? COL_INK : COL_PALE);
        if (MouseInRect(mouse, r) && click) difficulty = i;
    }
    float sy = py + (extra ? 74 : 86);
    if (!extra) {
        DrawTextL("音符速度", px + 6, sy, 27, COL_PALE);
        float sx = px + 150, sw = pw - 260;
        DrawLineEx({sx, sy + 16}, {sx + sw, sy + 16}, 3, FadeC(WHITE, 0.4f));
        float frac = (save.noteSpeed - 3.0f) / 7.0f;
        DrawLineEx({sx, sy + 16}, {sx + sw * frac, sy + 16}, 3, COL_GOLD);
        DrawIcon(Icon::Star, sx + sw * frac, sy + 16, 13, COL_GOLD);
        char buf[32]; snprintf(buf, sizeof buf, "%.1f", save.noteSpeed);
        DrawTextL(buf, sx + sw + 26, sy, 29, COL_CYAN);
        if (clickDown && MouseInRect(mouse, {sx - 10, sy - 12, sw + 20, 52})) {
            float f = (mouse.x - sx) / sw;
            save.noteSpeed = 3.0f + fmaxf(0, fminf(1, f)) * 7.0f;
        }
    }
    float startY = extra ? 902 : sy + 58;
    float startX = extra ? px + pw - 330 : px;
    float startW = extra ? 330 : pw;
    Rectangle sr{startX, startY, startW, 74};
    bool sHover = MouseInRect(mouse, sr);
    DrawGoldButtonFace(sr, mouse, true);
    DrawIcon(Icon::Play, sr.x + 70, sr.y + 37, 22, COL_INK);
    DrawTextC("開始遊戲", sr.x + startW/2 + 16, sr.y + 18, 38, COL_INK, true);
    if (extra) {
        // compact speed control left of START
        DrawTextL("音符速度", px + 6, startY + 22, 26, COL_PALE);
        float sx = px + 140, sw = 240;
        DrawLineEx({sx, startY + 38}, {sx + sw, startY + 38}, 3, FadeC(WHITE, 0.4f));
        float frac = (save.noteSpeed - 3.0f) / 7.0f;
        DrawLineEx({sx, startY + 38}, {sx + sw * frac, startY + 38}, 3, COL_GOLD);
        DrawIcon(Icon::Star, sx + sw * frac, startY + 38, 12, COL_GOLD);
        char buf[32]; snprintf(buf, sizeof buf, "%.1f", save.noteSpeed);
        DrawTextL(buf, sx + sw + 18, startY + 22, 28, COL_CYAN);
        if (clickDown && MouseInRect(mouse, {sx - 10, startY + 8, sw + 20, 60})) {
            float f = (mouse.x - sx) / sw;
            save.noteSpeed = 3.0f + fmaxf(0, fminf(1, f)) * 7.0f;
        }
    }
    if ((sHover && click) || IsKeyPressed(KEY_ENTER)) {
        if (sel) StartPlay(sel, songMode == 0);
    }
    DrawTextL("ESC 返回", 44, VH - 58, 26, FadeC(WHITE, 0.85f));
    if (IsKeyPressed(KEY_ESCAPE)) { SaveGame(save); Go(songMode == 1 ? Screen::Lobby : Screen::Chapter); }
}

// ---------------- Story dialogue ----------------
void Game::ScrStory(float dt) {
    (void)dt;
    DrawBg4(4, bgSong, texOk[3], 0.3f);
    if (!curSong) { Go(Screen::Play); return; }
    const std::vector<std::string>& lines = StoryLinesFor(curSong->id);
    int total = (int)lines.size();
    if (total == 0 || storyLine >= total) {
        storyLine = 0;
        save.storyRead[curSong->id] = true;
        Go(Screen::Play);
        return;
    }
    Rectangle box{240, 760, 1440, 220};
    DrawGlassPanel(box, 0.92f);
    if (artAstraFaceOk) {
        DrawTexturePro(artAstraFace,
                       {0, 0, (float)artAstraFace.width, (float)artAstraFace.height},
                       {box.x + 24, box.y + 24, 340, 150}, {0,0}, 0, WHITE);
        DrawRectangleLinesEx({box.x + 24, box.y + 24, 340, 150}, 1.8f,
                             FadeC(COL_GOLD, 0.8f));
    }
    DrawTextL("ASTRA", box.x + 404, box.y + 28, 34, COL_PALE, true);
    DrawTextL(curSong->title, box.x + 540, box.y + 36, 27, COL_GOLD, true);
    DrawTextL(lines[storyLine].c_str(), box.x + 404, box.y + 92, 36, COL_PALE);
    char buf[32]; snprintf(buf, sizeof buf, "%d / %d", storyLine + 1, total);
    DrawTextL(buf, box.x + 404, box.y + box.height - 50, 24, FadeC(COL_CYAN, 0.85f));
    float blink = 0.5f + 0.5f * sinf((float)time * 3);
    DrawTextL("點擊繼續", box.x + box.width - 170, box.y + box.height - 52, 25, FadeC(COL_CYAN, blink));
    Rectangle skip{1680, 60, 170, 54};
    DrawBlade(skip, FadeC(COL_INK, 0.75f), FadeC(COL_GOLD, 0.6f), 16);
    DrawTextC("跳過", skip.x + 85, skip.y + 12, 27, COL_PALE);
    if (MouseInRect(mouse, skip) && click) { storyLine = total; return; }
    if (click || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) { storyLine++; audio.PlayUi(9); }
}

// ---------------- Result ----------------
void Game::FinishPlay() {
    finished = true;
    audio.StopSong();
    lua.Close();
    // daily counters (roll date first)
    {
        std::time_t t = std::time(nullptr);
        std::tm tmv{};
#ifdef _WIN32
        localtime_s(&tmv, &t);
#else
        localtime_r(&t, &tmv);
#endif
        char buf[16];
        snprintf(buf, sizeof buf, "%04d-%02d-%02d", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
        if (save.lastPlayDate != buf) {
            save.lastPlayDate = buf;
            save.playsToday = save.perfectToday = 0;
            save.maxComboToday = save.modPlaysToday = 0;
        }
    }
    save.playCount++;
    save.playsToday++;
    save.perfectToday += score.counts[(int)Judge::Perfect];
    save.totalPerfect += score.counts[(int)Judge::Perfect];
    if (score.maxCombo > save.maxComboToday) save.maxComboToday = score.maxCombo;
    if (playIsMod) { save.modPlayCount++; save.modPlaysToday++; }
    save.totalPlaySec += (long)playDuration;
    save.playerLevel = 1 + save.playCount / 5;
    reward = 40 + (long)(score.Accuracy() * 1.2);
    if (score.FullCombo()) reward += 60;
    if (score.AllPerfect()) reward += 120;
    int coinRune = EquippedRuneLevel(save, "rune_coin");
    int scoreRune = EquippedRuneLevel(save, "rune_score");
    reward = (long)(reward * (1.0 + coinRune * 0.05 + scoreRune * 0.02));
    {
        std::string why; AddCoins(save, reward, why);
        int diaRune = EquippedRuneLevel(save, "rune_diamond");
        if (diaRune > 0 && (rand() % 100) < diaRune * 2) {
            AddDiamonds(save, 1, why);
            ShowToast("鑽石符文生效：鑽石 +1");
        }
    }
    newBest = false;
    if (!playBestKey.empty()) {
        if (score.score > save.bestScore[playBestKey]) {
            save.bestScore[playBestKey] = score.score; newBest = true;
        }
        if (score.maxCombo > save.bestCombo[playBestKey])
            save.bestCombo[playBestKey] = score.maxCombo;
    }
    if (curSong && std::string(curSong->id) == "B06" && score.Accuracy() >= 70)
        save.chapter1Cleared = true;
    if (score.AllPerfect()) save.achievements["all_perfect"] = true;
    if (score.FullCombo()) save.achievements["full_combo"] = true;
    if (score.counts[(int)Judge::Perfect] > 0) save.achievements["first_perfect"] = true;
    CheckAchievements();
    AfterEconomyChange();
    resultSaved = true;
    audio.PlayUi(8);
    Go(Screen::Result);
}
void Game::StartModPlayAgain() {
    if (!modsScanned) RefreshMods();
    if (mods.empty() || modSel >= (int)mods.size()) { Go(Screen::Mods); return; }
    StartModLoading();
}
void Game::ScrResult(float dt) {
    (void)dt;
    // Preview 10 measured layout: ASTRA left, golden ring center with
    // PERFECT / combo, RESULT glass panel right (x1560 w330) with grade,
    // score rows and 重新挑戰 / 繼續 buttons.
    DrawBg4(9, bgTitle, texOk[0], 0.06f);
    // song title top-left
    DrawIcon(Icon::Note, 78, 66, 24, COL_GOLD);
    DrawTextL(playTitle.c_str(), 122, 34, 42, COL_PALE, true);
    DrawTextL(playIsMod ? "MOD · 自製歌曲" : kDiffName[difficulty],
              122, 88, 27, FadeC(COL_CYAN, 0.95f));
    // center ring (decorative echo of gameplay) + judge summary
    const float cx = 800, cy = 470, R = 305;
    DrawThinRing(cx, cy, R, FadeC(COL_GOLD, 0.85f), 3.0f);
    DrawThinRing(cx, cy, R - 34, FadeC(COL_GOLD, 0.4f), 1.5f);
    DrawThinRing(cx, cy, R + 34, FadeC(COL_CYAN, 0.3f), 1.3f);
    DrawThinRing(cx, cy, 120, FadeC(COL_GOLD, 0.45f), 1.4f);
    DrawIcon(Icon::Star, cx, cy, 44, COL_GOLD);
    for (int i = 0; i < 8; i++) {
        float a = -1.5708f + i * 0.785398f;
        Vector2 gate{cx + cosf(a) * R, cy + sinf(a) * R};
        DrawLineEx({cx + cosf(a) * 70, cy + sinf(a) * 70}, gate, 1.2f,
                   FadeC(WHITE, 0.18f));
        DrawIcon(Icon::Star, gate.x, gate.y, 26, FadeC(COL_PALE, 0.95f));
        DrawThinRing(gate.x, gate.y, 40, FadeC(COL_GOLD, 0.55f), 1.6f);
    }
    std::string grade = score.Grade();
    const char* judgeWord = score.AllPerfect() ? "ALL PERFECT"
                          : score.FullCombo() ? "FULL COMBO" : "RESULT";
    DrawTextSpacedC(judgeWord, cx, 842, 54, COL_PALE, 6, true);
    char buf[192];
    snprintf(buf, sizeof buf, "%d", score.maxCombo);
    DrawTextC(buf, cx, 906, 62, COL_PALE, true);
    DrawTextSpacedC("MAX COMBO", cx, 978, 20, FadeC(COL_GOLD, 0.9f), 6);
    // right RESULT panel
    Rectangle panel{1462, 128, 430, 872};
    DrawGlassPanel(panel, 1.0f);
    DrawTextSpacedC("RESULT", panel.x + panel.width/2, panel.y + 26, 26,
                    FadeC(WHITE, 0.9f), 8);
    DrawTextC("成績結算", panel.x + panel.width/2, panel.y + 60, 24,
              FadeC(COL_CYAN, 0.9f));
    DrawIcon(Icon::Star, panel.x + panel.width/2, panel.y + 118, 18, COL_GOLD);
    DrawTextC(grade.c_str(), panel.x + panel.width/2, panel.y + 132, 108,
              COL_GOLD, true);
    if (score.AllPerfect() || score.FullCombo())
        DrawTextSpacedC(score.AllPerfect() ? "ALL PERFECT" : "FULL COMBO",
                        panel.x + panel.width/2, panel.y + 252, 22, COL_CYAN, 5);
    if (newBest)
        DrawTextC("NEW BEST!", panel.x + panel.width/2, panel.y + 282, 26, COL_GOLD);
    float ry = panel.y + 322;
    auto row = [&](const char* label, const std::string& value, Color vc) {
        DrawTextL(label, panel.x + 34, ry, 25, FadeC(WHITE, 0.88f));
        DrawTextL(value.c_str(), panel.x + panel.width - 34 - TextW(value.c_str(), 34, true),
                  ry - 6, 34, vc, true);
        ry += 50;
        DrawLineEx({panel.x + 34, ry - 12}, {panel.x + panel.width - 34, ry - 14},
                   1.0f, FadeC(WHITE, 0.16f));
    };
    row("SCORE", FormatNum(score.score), COL_PALE);
    row("MAX COMBO", std::to_string(score.maxCombo), COL_PALE);
    const char* names[5] = {"PERFECT", "GREAT", "GOOD", "BAD", "MISS"};
    Color cols[5] = {Color{255,150,200,255}, COL_CYAN, Color{255,220,120,255},
                     Color{240,190,120,255}, Color{200,205,225,255}};
    for (int i = 0; i < 5; i++) {
        DrawIcon(Icon::Diamond, panel.x + 48, ry + 12, 13, cols[i]);
        DrawTextL(names[i], panel.x + 76, ry, 25, FadeC(WHITE, 0.92f));
        std::string v = std::to_string(score.counts[i + 1]);
        DrawTextL(v.c_str(), panel.x + panel.width - 34 - TextW(v.c_str(), 32, true),
                  ry - 4, 32, cols[i], true);
        ry += 44;
    }
    ry += 4;
    DrawTextL("ACCURACY", panel.x + 34, ry, 25, FadeC(WHITE, 0.88f));
    snprintf(buf, sizeof buf, "%.2f%%", score.Accuracy());
    DrawTextL(buf, panel.x + panel.width - 34 - TextW(buf, 34, true), ry - 6, 34,
              COL_PALE, true);
    ry += 48;
    DrawLineEx({panel.x + 34, ry}, {panel.x + panel.width - 34, ry}, 5,
               FadeC(WHITE, 0.22f));
    DrawLineEx({panel.x + 34, ry},
               {panel.x + 34 + (panel.width - 68) * (float)(score.Accuracy() / 100.0)},
               5, COL_GOLD);
    ry += 24;
    snprintf(buf, sizeof buf, "獲得金幣 +%ld", reward);
    DrawIcon(Icon::Coin, panel.x + 52, ry + 16, 17, COL_GOLD);
    DrawTextL(buf, panel.x + 84, ry, 29, COL_GOLD);
    // buttons: 重新挑戰 (dark) / 繼續 (gold), preview bottom of panel
    Rectangle retry{panel.x + 24, panel.y + panel.height - 92, 168, 64};
    Rectangle cont{panel.x + 204, panel.y + panel.height - 92, 168, 64};
    bool retryH = DrawGoldButtonFace(retry, mouse, false);
    DrawTextC("重新挑戰", retry.x + 84, retry.y + 16, 29, COL_PALE);
    bool contH = DrawGoldButtonFace(cont, mouse, true);
    DrawTextC("繼續", cont.x + 72, cont.y + 16, 30, COL_INK);
    DrawIcon(Icon::Back, cont.x + 122, cont.y + 32, 15, COL_INK);
    if (retryH && click) {
        audio.PlayUi(9);
        if (playIsMod) StartModPlayAgain();
        else if (curSong) StartPlay(curSong, false);
    }
    if (contH && click) {
        audio.PlayUi(9);
        Go(playIsMod ? Screen::ModSongs : Screen::SongSelect);
    }
    // secondary exits bottom-left (next song / chapter / lobby)
    struct Btn { const char* label; int action; };
    static const Btn btns[3] = {{"下一首",1},{"返回章節",3},{"返回大廳",5}};
    static const Btn modBtns[3] = {{"模組列表",4},{"返回大廳",5},{"商店",6}};
    for (int i = 0; i < 3; i++) {
        Rectangle r{70.0f + i * 252, 986, 232, 62};
        bool hover = DrawGoldButtonFace(r, mouse, false);
        DrawTextC((playIsMod ? modBtns[i] : btns[i]).label, r.x + 116, r.y + 15, 29,
                  COL_PALE);
        if (hover && click) {
            int act = (playIsMod ? modBtns[i] : btns[i]).action;
            audio.PlayUi(9);
            if (act == 1) {
                if (songSel + 1 < (int)songList.size()) { songSel++; StartPlay(songList[songSel], false); }
                else Go(Screen::SongSelect);
            }
            else if (act == 4) Go(Screen::Mods);
            else if (act == 5) Go(Screen::Lobby);
            else if (act == 6) Go(Screen::Shop);
            else Go(Screen::Chapter);
        }
    }
}


// ---------------- Start play ----------------
void Game::StartPlay(const SongInfo* s, bool withStory) {
    curSong = s;
    std::string path = assets + "/beatmaps/" + s->id + "_" + kDiffFile[difficulty] + ".txt";
    bool ok = false;
    notes = LoadBeatmapFile(path, &ok);
    if (!ok) { ShowToast("譜面檔案不存在，無法開始"); return; }
    score = ScoreState{};
    paused = false; finished = false; songStarted = false;
    countdown = 2.2; playClock = -2.2;
    lastJudge = Judge::None;
    audio.StopBgm();
    lua.Close();
    playTitle = s->title;
    playAudioPath = SongPath(s);
    playBpm = s->bpm;
    playDuration = s->durationSec;
    playIsMod = false;
    playLuaPath.clear();
    playBestKey = std::string(s->id) + "_" + kDiffFile[difficulty];
    playReturn = Screen::SongSelect;
    storyLine = 0;
    if (withStory && !StoryLinesFor(s->id).empty()) Go(Screen::Story);
    else Go(Screen::Play);
}

// ---------------- Shop / Event / Collection / Achievements / Report ----------------
struct ShopItem { const char* id; const char* name; const char* desc; long price; Icon icon; };
static const ShopItem kShop[6] = {
    {"cursor_star", "星形游標 · 流光", "游標留下星光軌跡", 300, Icon::Star},
    {"note_moon", "音符造型 · 月牙", "TAP 音符改為月牙", 450, Icon::Music},
    {"ring_gold", "星環主題 · 鎏金", "八方星環金色光效", 600, Icon::Earth},
    {"nameplate_astra", "玩家名牌 · ASTRA", "大廳名牌裝飾", 350, Icon::Heart},
    {"bg_nebula", "背景主題 · 星雲", "大廳背景粒子加強", 500, Icon::Diamond},
    {"fx_burst", "擊中特效 · 星爆", "PERFECT 星光爆發", 400, Icon::Calendar},
};
static void PanelHeader(Game& g, const char* title, Icon icon) {
    g.DrawBg4(0, g.bgLobby, g.texOk[1], 0.55f);
    DrawIcon(icon, VW/2 - TextW(title, 54, true)/2 - 56, 118, 34, COL_GOLD);
    DrawTextC(title, VW/2 + 20, 92, 54, COL_PALE, true);
    DrawLineEx({VW/2 - 420, 175}, {VW/2 + 420, 175}, 1.8f, FadeC(COL_GOLD, 0.8f));
    DrawTextL("ESC 返回", 44, VH - 58, 26, FadeC(WHITE, 0.85f));
}
void Game::ScrShop(float dt) {
    ScrShopNew(dt);
    return;
    PanelHeader(*this, "小小奇蹟商店", Icon::Bag);
    char buf[96]; snprintf(buf, sizeof buf, "星塵 %ld", save.currency);
    DrawIcon(Icon::Coin, VW - 330, 118, 20, COL_GOLD);
    DrawTextL(buf, VW - 296, 102, 32, COL_PALE);
    for (int i = 0; i < 6; i++) {
        float x = 210 + (i % 3) * 520, y = 240 + (i / 3) * 330;
        Rectangle r{x, y, 460, 290};
        bool owned = save.owned[kShop[i].id];
        bool hover = MouseInRect(mouse, r);
        DrawRectangleRec(r, FadeC(COL_INK, 0.85f));
        DrawRectangleLinesEx(r, hover ? 3.0f : 1.8f, FadeC(hover ? COL_CYAN : COL_GOLD, 0.85f));
        DrawThinRing(x + 230, y + 95, 58, FadeC(COL_GOLD, 0.7f), 2.0f);
        DrawIcon(kShop[i].icon, x + 230, y + 95, 38, COL_GOLD);
        DrawTextC(kShop[i].name, x + 230, y + 172, 32, COL_PALE);
        DrawTextC(kShop[i].desc, x + 230, y + 214, 25, FadeC(COL_CYAN, 0.9f));
        if (owned) {
            DrawIcon(Icon::Check, x + 230 - 58, y + 262, 16, Color{150,230,170,255});
            DrawTextC("已擁有", x + 230 + 16, y + 248, 27, Color{150,230,170,255});
        } else {
            snprintf(buf, sizeof buf, "%ld 星塵", kShop[i].price);
            DrawTextC(buf, x + 230, y + 248, 27, save.currency >= kShop[i].price ? COL_GOLD : Color{240,130,140,255});
        }
        if (hover && click && !owned) {
            if (save.currency >= kShop[i].price) {
                save.currency -= kShop[i].price;
                save.owned[kShop[i].id] = true;
                CheckAchievements(); SaveGame(save);
                SpawnParticles({x + 230, y + 95}, 40, COL_GOLD, 260);
                ShowToast(std::string("已解鎖：") + kShop[i].name);
            } else ShowToast("星塵不足 — 遊玩歌曲可獲得星塵");
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}
void Game::ScrEvent(float dt) {
    (void)dt;
    PanelHeader(*this, "活動", Icon::Calendar);
    Rectangle r{460, 250, 1000, 520};
    DrawRectangleRec(r, FadeC(COL_INK, 0.86f));
    DrawRectangleLinesEx(r, 2.2f, FadeC(COL_GOLD, 0.85f));
    DrawIcon(Icon::Star, VW/2, 360, 52, COL_GOLD);
    DrawTextC("星環啟程 · 第一章開放紀念", VW/2, 440, 44, COL_PALE, true);
    DrawTextC("單機內建活動（無線上伺服器）", VW/2, 505, 27, FadeC(COL_CYAN, 0.9f));
    DrawTextC("完成任意一首歌曲，即可領取 200 星塵", VW/2, 565, 32, COL_PALE);
    bool claimed = save.achievements["event_welcome"];
    Rectangle btn{VW/2 - 200, 645, 400, 72};
    bool hover = MouseInRect(mouse, btn);
    DrawBlade(btn, FadeC(claimed ? COL_INK : Color{90,160,210,255}, claimed ? 0.8f : (hover ? 0.62f : 0.45f)),
              claimed ? FadeC(WHITE, 0.4f) : COL_GOLD, 20);
    DrawTextC(claimed ? "已領取" : (save.playCount >= 1 ? "領取 200 星塵" : "先完成一首歌曲"),
              VW/2, 663, 32, COL_PALE);
    if (hover && click && !claimed) {
        if (save.playCount >= 1) {
            save.currency += 200; save.achievements["event_welcome"] = true;
            SaveGame(save); ShowToast("已領取 200 星塵");
            SpawnParticles({VW/2, 680}, 50, COL_GOLD, 300);
        } else ShowToast("尚未完成任何歌曲");
    }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}
void Game::ScrCollection(float dt) {
    (void)dt;
    PanelHeader(*this, "收藏", Icon::Star);
    DrawTextC("ASTRA · 星之觀測者", VW/2, 230, 40, COL_PALE, true);
    DrawTextC("來自其他宇宙的星際情緒觀測員，陪伴孤單的人慢慢找到自己的聲音。",
              VW/2, 292, 28, FadeC(COL_CYAN, 0.95f));
    int ownedCount = 0;
    float y = 380;
    for (int i = 0; i < 6; i++) {
        bool owned = save.owned[kShop[i].id];
        if (owned) ownedCount++;
        float x = 360 + (i % 2) * 640;
        if (i % 2 == 0 && i > 0) y += 120;
        DrawThinRing(x, y, 34, FadeC(owned ? COL_GOLD : WHITE, owned ? 0.9f : 0.3f), 2.0f);
        DrawIcon(kShop[i].icon, x, y, 22, owned ? COL_GOLD : FadeC(WHITE, 0.35f));
        DrawTextL(owned ? kShop[i].name : "？？？", x + 56, y - 18, 30,
                  owned ? COL_PALE : FadeC(WHITE, 0.45f));
    }
    char buf[160];
    snprintf(buf, sizeof buf, "收藏 %d / 6 · 已遊玩 %d 首 · 總時數 %ld 分鐘",
             ownedCount, save.playCount, save.totalPlaySec / 60);
    DrawTextC(buf, VW/2, 820, 30, COL_PALE);
    DrawTextC(save.chapter1Cleared ? "第一章已完成" : "第一章進行中", VW/2, 875, 28, COL_GOLD);
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}
struct AchDef { const char* id; const char* name; const char* desc; };
static const AchDef kAch[7] = {
    {"first_play", "初次演奏", "完成第一首歌曲"},
    {"first_perfect", "閃耀瞬間", "打出第一個 PERFECT"},
    {"full_combo", "FULL COMBO", "一首歌曲無 BAD / MISS"},
    {"all_perfect", "ALL PERFECT", "一首歌曲全部 PERFECT"},
    {"chapter1_clear", "花開之時", "完成第一章結局曲"},
    {"collector3", "小小收藏家", "擁有 3 件商店物品"},
    {"play_1h", "星環旅人", "累積遊玩 1 小時"},
};
void Game::ScrAchievements(float dt) {
    (void)dt;
    PanelHeader(*this, "成就", Icon::Trophy);
    float y = 230;
    for (int i = 0; i < 7; i++) {
        bool got = save.achievements[kAch[i].id];
        Rectangle r{460, y, 1000, 92};
        DrawRectangleRec(r, FadeC(COL_INK, 0.82f));
        DrawRectangleLinesEx(r, 1.8f, FadeC(got ? COL_GOLD : WHITE, got ? 0.9f : 0.3f));
        DrawThinRing(r.x + 62, y + 46, 32, FadeC(got ? COL_GOLD : WHITE, got ? 0.95f : 0.35f), 2.0f);
        DrawIcon(got ? Icon::Trophy : Icon::Lock, r.x + 62, y + 46, 20,
                 got ? COL_GOLD : FadeC(WHITE, 0.4f));
        DrawTextL(kAch[i].name, r.x + 124, y + 14, 32, got ? COL_PALE : FadeC(WHITE, 0.55f));
        DrawTextL(kAch[i].desc, r.x + 124, y + 52, 25, FadeC(COL_CYAN, got ? 0.9f : 0.45f));
        if (got) DrawTextL("已解鎖", r.x + 880, y + 30, 27, COL_GOLD);
        y += 112;
    }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}
void Game::ScrReport(float dt) {
    (void)dt;
    PanelHeader(*this, "回報問題", Icon::Bell);
    Rectangle r{460, 260, 1000, 460};
    DrawRectangleRec(r, FadeC(COL_INK, 0.86f));
    DrawRectangleLinesEx(r, 2.2f, FadeC(COL_GOLD, 0.85f));
    DrawTextC("本機回報（第一版無線上客服）", VW/2, 320, 36, COL_PALE, true);
    DrawTextC("按下下方按鈕會把診斷資訊寫入存檔資料夾的 report.txt", VW/2, 392, 28, FadeC(COL_CYAN, 0.95f));
    DrawTextC(SaveDirPath().c_str(), VW/2, 445, 25, FadeC(WHITE, 0.75f));
    Rectangle btn{VW/2 - 240, 540, 480, 76};
    bool hover = MouseInRect(mouse, btn);
    DrawBlade(btn, FadeC(Color{90,160,210,255}, hover ? 0.62f : 0.45f), COL_GOLD, 20);
    DrawTextC("產生回報檔案並複製診斷資訊", VW/2, 562, 30, COL_PALE);
    if (hover && click) {
        std::error_code ec; fs::create_directories(SaveDirPath(), ec);
        char diag[512];
        snprintf(diag, sizeof diag,
                 "AH YOO~ : ECHOES OF EARTH v0.3.1\nOS: %s\nResolution index: %d FPS cap: %d Quality: %d\n"
                 "Play count: %d Currency: %ld\nAudio device: %s\n",
#ifdef _WIN32
                 "Windows",
#else
                 "Linux",
#endif
                 save.resolutionIndex, save.fpsCap, save.quality,
                 save.playCount, save.currency, audio.deviceOk ? "ok" : "unavailable");
        FILE* f = fopen((SaveDirPath() + "/report.txt").c_str(), "w");
        if (f) { fputs(diag, f); fclose(f); }
        SetClipboardText(diag);
        ShowToast("回報檔案已產生，診斷資訊已複製");
    }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}
