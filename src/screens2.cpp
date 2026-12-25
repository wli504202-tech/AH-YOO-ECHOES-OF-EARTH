#include "game.h"
#include "ui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
namespace fs = std::filesystem;
static const float VW = 1920, VH = 1080;

static void Header2(Game& g, const char* title, Icon icon, const char* sub = nullptr) {
    g.DrawBg(g.bgLobby, g.texOk[1], 0.52f);
    DrawIcon(icon, VW/2 - TextW(title, 54, true)/2 - 56, 104, 34, COL_GOLD);
    DrawTextC(title, VW/2 + 20, 78, 54, COL_PALE, true);
    if (sub) DrawTextC(sub, VW/2, 142, 26, FadeC(COL_CYAN, 0.92f));
    DrawLineEx({VW/2 - 460, 182}, {VW/2 + 460, 182}, 1.8f, FadeC(COL_GOLD, 0.8f));
    DrawTextL("ESC 返回", 44, VH - 58, 26, FadeC(WHITE, 0.85f));
}
static bool BladeBtn(Game& g, Rectangle r, const char* label, bool primary = false,
                     float fontSize = 32) {
    bool hover = MouseInRect(g.mouse, r);
    DrawBlade(r, FadeC(primary || hover ? Color{90,160,210,255} : COL_INK,
                       primary ? (hover ? 0.66f : 0.5f) : (hover ? 0.55f : 0.82f)),
              hover ? COL_CYAN : COL_GOLD, 20);
    DrawTextC(label, r.x + r.width/2, r.y + r.height/2 - fontSize/2 - 2, fontSize, COL_PALE);
    if (hover && g.click) { g.audio.PlayUi(primary ? 1 : 9); return true; }
    return false;
}
static std::string TodayStr() {
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[16];
    snprintf(buf, sizeof buf, "%04d-%02d-%02d", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
    return buf;
}
static void RollDaily(Game& g) {
    std::string today = TodayStr();
    if (g.save.lastPlayDate != today) {
        g.save.lastPlayDate = today;
        g.save.playsToday = g.save.perfectToday = 0;
        g.save.maxComboToday = g.save.modPlaysToday = 0;
    }
}

// ---------------- story text (chapter 1) ----------------
const std::vector<std::string>& StoryLinesFor(const std::string& id) {
    static const std::map<std::string, std::vector<std::string>> kStory = {
        {"B01", {"放學後的教室，只剩下夕陽和空蕩蕩的座位。",
                 "她習慣一個人吃午餐，一個人回家，一個人把話吞回去。",
                 "直到那一天，一個陌生女孩站在走廊盡頭，對她笑了笑。",
                 "「我叫 ASTRA。來自另一個宇宙，專門陪伴覺得孤單的人。」",
                 "「不用急著變好。先陪我聽完這首歌，好嗎？」"}},
        {"B02", {"她的書包裡裝著課本、便當，還有一整個說不出口的宇宙。",
                 "ASTRA 把星星一顆一顆放進她的筆袋裡。",
                 "「你看，你不是沒有光，只是還沒找到開關。」"}},
        {"B03", {"房間很暗，但門留了一條縫。",
                 "門外是媽媽的腳步聲、電視聲，還有她不敢說的晚安。",
                 "ASTRA 坐在門邊陪她，直到她願意把門再推開一點。"}},
        {"B04", {"鏡子裡的她，眼睛紅紅的。",
                 "「不要對我說謊。」她對鏡子說。",
                 "ASTRA 說：「那就先對自己誠實一次——你其實很努力了。」"}},
        {"B05", {"一盞小小的燈，在窗邊亮了起來。",
                 "不是太陽，也不是星星，只是她自己點的。",
                 "「這就夠了。」ASTRA 笑著說，「光本來就是從小開始的。」"}},
        {"B06", {"春天來的時候，她第一次主動跟同學說了早安。",
                 "花開得很慢，但每一朵都是真的。",
                 "ASTRA 的聲音從星環另一端傳來：「你看，你做到了。」",
                 "第一章 · 完 —— 她的故事，還在繼續。"}},
    };
    static const std::vector<std::string> empty;
    auto it = kStory.find(id);
    return it == kStory.end() ? empty : it->second;
}

void Game::ScrStoryList(float dt) {
    (void)dt;
    Header2(*this, "劇情", Icon::Book, "第一章 HEAL YOUR HEART · 治療你的心情");
    const SongInfo* songs[6];
    int n = 0;
    for (int i = 0; i < kSongCount && n < 6; i++)
        if (std::string(kSongs[i].group) == "chapter1") songs[n++] = &kSongs[i];
    float y = 225;
    for (int i = 0; i < n; i++) {
        Rectangle r{120, y, 760, 104};
        bool sel = i == storySel, hover = MouseInRect(mouse, r);
        DrawBlade(r, FadeC(sel ? Color{90,160,210,255} : COL_INK, sel ? 0.45f : 0.8f),
                  sel || hover ? COL_CYAN : FadeC(COL_GOLD, 0.55f), 24);
        DrawIcon(save.storyRead[songs[i]->id] ? Icon::Check : Icon::Book,
                 r.x + 62, y + 52, 26, save.storyRead[songs[i]->id] ? Color{150,230,170,255} : COL_GOLD);
        char buf[160];
        snprintf(buf, sizeof buf, "%s  %s", songs[i]->id, songs[i]->title);
        DrawTextL(buf, r.x + 116, y + 18, 32, COL_PALE);
        DrawTextL(save.storyRead[songs[i]->id] ? "已閱讀" : "未閱讀", r.x + 116, y + 60, 24,
                  FadeC(COL_CYAN, 0.9f));
        if (hover && click) {
            storySel = i;
            save.storyRead[songs[i]->id] = true;
            SaveGame(save);
            audio.PlayUi(9);
        }
        y += 122;
    }
    // locked chapters summary
    Rectangle lock{120, y + 6, 760, 64};
    DrawBlade(lock, FadeC(COL_INK, 0.7f), FadeC(WHITE, 0.3f), 20);
    DrawIcon(Icon::Lock, lock.x + 62, lock.y + 32, 22, FadeC(WHITE, 0.55f));
    DrawTextL("第二章 FIND YOUR JOY · 第三章 RECALL THE WORLD（尚未開放）",
              lock.x + 116, lock.y + 16, 27, FadeC(WHITE, 0.6f));
    // right: selected story
    const SongInfo* sel = songs[storySel];
    Rectangle panel{960, 225, 840, 640};
    DrawRectangleRec(panel, FadeC(COL_INK, 0.86f));
    DrawRectangleLinesEx(panel, 2.2f, FadeC(COL_GOLD, 0.85f));
    DrawTextL(sel->title, panel.x + 48, panel.y + 40, 40, COL_PALE, true);
    float ly = panel.y + 130;
    for (auto& line : StoryLinesFor(sel->id)) {
        DrawTextL(line.c_str(), panel.x + 48, ly, 31, COL_PALE);
        ly += 58;
    }
    if (BladeBtn(*this, {panel.x + 48, panel.y + panel.height - 110, 340, 68}, "演奏這一首", true)) {
        songMode = 0; BuildSongList();
        for (int i = 0; i < (int)songList.size(); i++)
            if (songList[i] == sel) songSel = i;
        StartPlay(sel, true);
    }
    if (BladeBtn(*this, {panel.x + 420, panel.y + panel.height - 110, 340, 68}, "故事模式")) {
        chapterStoryMode = true; Go(Screen::Chapter);
    }
    if (IsKeyPressed(KEY_DOWN)) storySel = (storySel + 1) % n;
    if (IsKeyPressed(KEY_UP)) storySel = (storySel + n - 1) % n;
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}

// ---------------- missions / season ----------------
struct MissionDef { const char* id; const char* name; const char* desc;
                    int target; long reward; int kind; };
static int MissionProgress(Game& g, int kind) {
    switch (kind) {
        case 0: return g.save.playsToday;
        case 1: return g.save.perfectToday;
        case 2: return g.save.maxComboToday;
        case 3: return g.save.modPlaysToday;
        case 4: return g.save.playCount;
        case 5: return g.save.totalPerfect;
        case 6: return g.save.modPlayCount;
        case 7: { int c = 0; for (auto& kv : g.save.storyRead) if (kv.second) c++; return c; }
        case 8: { int c = 0; for (auto& kv : g.save.owned) if (kv.second) c++; return c; }
        case 9: return (int)(g.save.totalPlaySec / 60);
    }
    return 0;
}
static void DrawMissionRows(Game& g, const MissionDef* defs, int count,
                            const std::string& keyPrefix, float y0) {
    float y = y0;
    for (int i = 0; i < count; i++) {
        const MissionDef& d = defs[i];
        int prog = MissionProgress(g, d.kind);
        bool done = prog >= d.target;
        std::string key = keyPrefix + d.id;
        bool claimed = g.save.claimed[key];
        Rectangle r{360, y, 1200, 96};
        DrawRectangleRec(r, FadeC(COL_INK, 0.84f));
        DrawRectangleLinesEx(r, 1.8f, FadeC(done ? COL_GOLD : WHITE, done ? 0.9f : 0.3f));
        DrawThinRing(r.x + 58, y + 48, 30, FadeC(done ? COL_GOLD : WHITE, done ? 0.95f : 0.35f), 2.0f);
        DrawIcon(claimed ? Icon::Check : Icon::Star, r.x + 58, y + 48, 19,
                 claimed ? Color{150,230,170,255} : (done ? COL_GOLD : FadeC(WHITE, 0.45f)));
        DrawTextL(d.name, r.x + 112, y + 14, 32, COL_PALE);
        DrawTextL(d.desc, r.x + 112, y + 54, 24, FadeC(COL_CYAN, 0.9f));
        char buf[96];
        snprintf(buf, sizeof buf, "%d / %d", prog > d.target ? d.target : prog, d.target);
        DrawTextL(buf, r.x + 800, y + 32, 30, done ? COL_GOLD : COL_PALE);
        Rectangle btn{r.x + 950, y + 18, 220, 60};
        if (claimed) {
            DrawTextC("已領取", btn.x + 110, btn.y + 14, 29, FadeC(WHITE, 0.55f));
        } else {
            char label[64];
            snprintf(label, sizeof label, "領取 %ld 星塵", d.reward);
            if (BladeBtn(g, btn, label, done, 27)) {
                if (done) {
                    g.save.currency += d.reward;
                    g.save.claimed[key] = true;
                    SaveGame(g.save);
                    g.audio.PlayUi(8);
                    g.ShowToast(std::string("任務完成：") + d.name);
                    g.SpawnParticles({btn.x + 110, btn.y + 30}, 40, COL_GOLD, 260);
                } else {
                    g.audio.PlayUi(3);
                    g.ShowToast("任務尚未完成");
                }
            }
        }
        y += 112;
    }
}
void Game::ScrMissions(float dt) {
    (void)dt;
    RollDaily(*this);
    Header2(*this, "任務", Icon::Calendar, "每日任務依真實遊玩紀錄判定 · 單機判定，無線上伺服器");
    static const MissionDef daily[] = {
        {"play1", "今日演奏", "完成 1 首歌曲", 1, 60, 0},
        {"play3", "星環熱身", "完成 3 首歌曲", 3, 120, 0},
        {"perfect50", "閃耀之手", "今日打出 50 個 PERFECT", 50, 100, 1},
        {"combo100", "連擊大師", "今日單曲 MAX COMBO 達到 100", 100, 150, 2},
        {"mod1", "模組探險家", "遊玩 1 首模組歌曲", 1, 100, 3},
    };
    DrawMissionRows(*this, daily, 5, "daily_" + TodayStr() + "_", 225);
    char buf[128];
    snprintf(buf, sizeof buf, "星塵 %ld · 每日任務於午夜重置", save.currency);
    DrawTextC(buf, VW/2, 830, 29, COL_GOLD);
    if (BladeBtn(*this, {VW/2 - 220, 885, 440, 68}, "查看季節活動")) Go(Screen::Season);
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}
void Game::ScrSeason(float dt) {
    (void)dt;
    RollDaily(*this);
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    int month = tmv.tm_mon + 1, year = tmv.tm_year + 1900;
    const char* seasonName = (month >= 3 && month <= 5) ? "星塵之春" :
                             (month >= 6 && month <= 8) ? "星塵之夏" :
                             (month >= 9 && month <= 11) ? "星塵之秋" : "星塵之冬";
    const char* seasonKey = (month >= 3 && month <= 5) ? "spring" :
                            (month >= 6 && month <= 8) ? "summer" :
                            (month >= 9 && month <= 11) ? "autumn" : "winter";
    int seasonEndMonth = (month >= 3 && month <= 5) ? 6 : (month >= 6 && month <= 8) ? 9 :
                         (month >= 9 && month <= 11) ? 12 : 3;
    std::tm end = tmv;
    end.tm_mon = seasonEndMonth - 1; end.tm_mday = 1;
    end.tm_hour = end.tm_min = end.tm_sec = 0;
    if (seasonEndMonth <= month) end.tm_year++;
    double daysLeft = difftime(mktime(&end), t) / 86400.0;
    char sub[160];
    snprintf(sub, sizeof sub, "%d %s · 單機季節活動（無線上伺服器）· 約 %.0f 天後換季",
             year, seasonName, daysLeft);
    Header2(*this, "季節", Icon::Earth, sub);
    static const MissionDef season[] = {
        {"play20", "季節演奏家", "累積完成 20 首歌曲", 20, 500, 4},
        {"perfect1000", "千星閃耀", "累積打出 1000 個 PERFECT", 1000, 800, 5},
        {"mod5", "模組收藏家", "累積遊玩 5 首模組歌曲", 5, 400, 6},
        {"story6", "讀完第一章", "閱讀第一章全部 6 段劇情", 6, 300, 7},
        {"own3", "小小奇蹟", "擁有 3 件商店物品", 3, 300, 8},
    };
    DrawMissionRows(*this, season, 5,
                    "season_" + std::to_string(year) + "_" + seasonKey + "_", 225);
    char buf[128];
    snprintf(buf, sizeof buf, "星塵 %ld · 獎勵每季可領取一次", save.currency);
    DrawTextC(buf, VW/2, 830, 29, COL_GOLD);
    if (BladeBtn(*this, {VW/2 - 220, 885, 440, 68}, "查看每日任務")) Go(Screen::Missions);
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}

// ---------------- mods ----------------
Texture2D Game::ModTexFor(const std::string& path) {
    auto it = modTex.find(path);
    if (it != modTex.end()) return it->second;
    Texture2D t{};
    if (!path.empty() && fs::exists(path)) {
        t = LoadTexture(path.c_str());
        if (t.id) SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    }
    modTex[path] = t;
    return t;
}
void Game::RefreshMods() {
    std::string exe = GetApplicationDirectory();
    mods = ScanMods({ModsRootUser(), exe + "mods", assets + "/../mods", "mods"});
    modsScanned = true;
    if (modSel >= (int)mods.size()) modSel = 0;
}
void Game::TryInstallMod(const std::string& path) {
    std::string msg, installed;
    bool ok = InstallMod(path, ModsRootUser(), msg, installed);
    modalMsg = msg;
    modalUntil = time + 5.0;
    audio.PlayUi(ok ? 8 : 3);
    if (ok) {
        RefreshMods();
        for (int i = 0; i < (int)mods.size(); i++)
            if (mods[i].dir == installed) modSel = i;
        SpawnParticles({VW/2, VH/2}, 70, COL_GOLD, 380);
    }
}
void Game::DrawModal() {
    if (modalMsg.empty() || time >= modalUntil) return;
    float w = fminf(1500.0f, TextW(modalMsg.c_str(), 30) + 110);
    Rectangle r{VW/2 - w/2, 120, w, 84};
    DrawRectangleRec(r, FadeC(COL_INK, 0.94f));
    DrawRectangleLinesEx(r, 2.4f, COL_GOLD);
    DrawIcon(Icon::Check, r.x + 52, r.y + 42, 24, COL_GOLD);
    DrawTextL(modalMsg.c_str(), r.x + 92, r.y + 26, 30, COL_PALE);
}
static void HandleDropped(Game& g) {
    if (!IsFileDropped()) return;
    FilePathList files = LoadDroppedFiles();
    if (files.count > 0) g.TryInstallMod(files.paths[0]);
    UnloadDroppedFiles(files);
}
void Game::ScrMods(float dt) {
    (void)dt;
    if (!modsScanned) RefreshMods();
    HandleDropped(*this);
    DrawBg(bgMods3, tex3Ok[2], 0.05f);
    DrawTextL("模組", 64, 36, 68, COL_PALE, true);
    DrawTextL("M O D S", 70, 112, 24, COL_GOLD);
    {
        char mb[96];
        snprintf(mb, sizeof mb, "共 %d 個模組 · 點圖片進入選歌 · ZIP 可拖進視窗安裝",
                 (int)mods.size());
        DrawTextL(mb, 70, 148, 25, FadeC(COL_CYAN, 0.92f));
    }
    DrawTextL("ESC 返回", 44, VH - 58, 26, FadeC(WHITE, 0.85f));
    DrawTextL(("模組資料夾：" + ModsRootUser()).c_str(), 700, 205, 25, FadeC(COL_CYAN, 0.9f));
    DrawTextL("拖放 ZIP 檔案至此亦可快速安裝", 700, 242, 25, FadeC(WHITE, 0.8f));
    if (mods.empty()) {
        DrawThinRing(VW/2, 520, 120, FadeC(COL_GOLD, 0.5f), 2.0f);
        DrawIcon(Icon::Diamond, VW/2, 520, 64, FadeC(COL_GOLD, 0.85f));
        DrawTextC("尚未安裝任何模組", VW/2, 685, 40, COL_PALE, true);
        DrawTextC("按「新增模組」選擇資料夾或 ZIP，或直接把檔案拖進視窗", VW/2, 745, 28,
                  FadeC(COL_CYAN, 0.92f));
        DrawTextC("模組做法請看遊戲資料夾裡的 MODDING.md（超簡單）", VW/2, 790, 26,
                  FadeC(WHITE, 0.75f));
    }
    // golden-ring expand animation after clicking a mod
    if (modOpenIdx >= 0) {
        double k = (time - modOpenAt) / 0.9;
        if (k >= 1.0) {
            modSel = modOpenIdx; modSongSel = 0; modOpenIdx = -1;
            Go(Screen::ModSongs);
            return;
        }
    }
    // Preview 03 grid: first tile = 新增模組, then mod covers 4 per row.
    for (int cell = 0; cell < (int)mods.size() + 1 && cell < 8; cell++) {
        float x = 80 + (cell % 4) * 450, y = 300 + (cell / 4) * 372;
        Rectangle r{x, y, 420, 344};
        bool hover = MouseInRect(mouse, r);
        if (cell == 0) {
            DrawRectangleRec(r, FadeC(COL_INK, 0.88f));
            DrawRectangleLinesEx(r, hover ? 3.2f : 2.0f,
                                 hover ? COL_CYAN : FadeC(COL_GOLD, 0.85f));
            DrawThinRing(x + 210, y + 118, 56, COL_GOLD, 2.6f);
            DrawTextC("+", x + 210, y + 82, 72, COL_GOLD, true);
            DrawTextC("新增模組", x + 210, y + 205, 44, COL_PALE, true);
            DrawTextC("放入資料夾或 ZIP", x + 210, y + 262, 27, COL_CYAN);
            DrawTextC("自動安裝", x + 210, y + 298, 27, COL_CYAN);
            if (hover && click) {
                if (pickDir.empty()) {
                    const char* home = getenv(
#ifdef _WIN32
                        "USERPROFILE"
#else
                        "HOME"
#endif
                    );
                    pickDir = home ? home : ".";
                }
                pickSel.clear(); pickScroll = 0;
                Go(Screen::FilePick);
                return;
            }
            continue;
        }
        int i = cell - 1;
        const ModInfo& m = mods[i];
        bool opening = (i == modOpenIdx);
        float scale = opening ? 1.0f + (float)((time - modOpenAt) / 0.9) * 0.35f : 1.0f;
        Rectangle rr{r.x + r.width/2 - r.width*scale/2, r.y + r.height/2 - r.height*scale/2,
                     r.width*scale, r.height*scale};
        DrawRectangleRec(rr, FadeC(COL_INK, 0.9f));
        DrawRectangleLinesEx(rr, hover || opening ? 3.4f : 1.8f,
                             hover || opening ? COL_GOLD : FadeC(WHITE, 0.4f));
        if (hover || opening)
            DrawThinRing(rr.x + rr.width/2, rr.y + rr.height/2, rr.width * 0.62f,
                         FadeC(COL_GOLD, 0.45f), 3.0f);
        Texture2D icon = ModTexFor(m.iconPath);
        Rectangle ir{rr.x + 6, rr.y + 6, rr.width - 12, 205};
        if (icon.id) {
            float ta = ir.width / ir.height, sa = (float)icon.width / icon.height;
            Rectangle src{0, 0, (float)icon.width, (float)icon.height};
            if (sa > ta) { src.width = icon.height * ta; src.x = (icon.width - src.width) / 2; }
            else { src.height = icon.width / ta; src.y = (icon.height - src.height) / 2; }
            DrawTexturePro(icon, src, ir, {0,0}, 0, WHITE);
        } else {
            DrawRectangleGradientV((int)ir.x, (int)ir.y, (int)ir.width, (int)ir.height,
                                   {40, 28, 86, 255}, {12, 14, 40, 255});
            DrawIcon(Icon::Diamond, ir.x + ir.width/2, ir.y + 102, 52, COL_GOLD);
        }
        DrawRectangleLinesEx(ir, 1.8f, FadeC(COL_GOLD, 0.7f));
        std::string nm = m.name;
        float nameSize = 34;
        while (TextW(nm.c_str(), nameSize, true) > 380 && nm.size() > 4) {
            size_t cut = nm.size() - 1;
            while (cut > 0 && (nm[cut] & 0xC0) == 0x80) cut--;
            nm = nm.substr(0, cut);
        }
        DrawTextL(nm.c_str(), rr.x + 24, rr.y + 222, nameSize, COL_PALE, true);
        std::string desc = m.desc.empty() ? "（沒有說明）" : m.desc;
        while (TextW(desc.c_str(), 24) > 372 && desc.size() > 4) {
            size_t cut = desc.size() - 1;
            while (cut > 0 && (desc[cut] & 0xC0) == 0x80) cut--;
            desc = desc.substr(0, cut);
        }
        DrawTextL(desc.c_str(), rr.x + 24, rr.y + 268, 24, FadeC(WHITE, 0.88f));
        char buf[128];
        snprintf(buf, sizeof buf, "作者 %s · %d 首", m.author.c_str(), (int)m.songs.size());
        DrawTextL(buf, rr.x + 24, rr.y + 304, 24, COL_CYAN);
        if (hover && click && modOpenIdx < 0) {
            modOpenIdx = i; modOpenAt = time;
            audio.PlayUi(1);
            SpawnParticles({r.x + r.width/2, r.y + r.height/2}, 46, COL_GOLD, 320);
        }
        if (opening) {
            float k = (float)((time - modOpenAt) / 0.9);
            float cx = r.x + r.width/2, cy = r.y + r.height/2;
            float radius = 60 + k * k * 1500;   // golden halo expands past screen
            DrawRing({cx, cy}, radius - 26, radius, 0, 360, 96, FadeC(COL_GOLD, 0.95f * (1 - k * 0.4f)));
            DrawRing({cx, cy}, radius * 0.82f - 10, radius * 0.82f, 0, 360, 96,
                     FadeC(Color{255, 220, 130, 255}, 0.6f * (1 - k)));
            DrawCircleV({cx, cy}, radius * 0.5f, FadeC(COL_GOLD, 0.10f * (1 - k)));
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}

static double ModSongDuration(Game& g, const ModSong& s) {
    if (s.duration > 0) return s.duration;
    auto it = g.modDurCache.find(s.audioPath);
    if (it != g.modDurCache.end()) return it->second;
    double d = 0;
    if (g.audio.deviceOk && !s.audioPath.empty() && fs::exists(s.audioPath)) {
        Music m = LoadMusicStream(s.audioPath.c_str());
        if (m.stream.buffer) { d = GetMusicTimeLength(m); UnloadMusicStream(m); }
    }
    if (d <= 0) {  // fall back to last note time from chart
        ModSong meta = s; std::vector<Note> notes; std::string err;
        if (ParseSongJson(s.chartPath, meta, &notes, err)) d = meta.duration;
    }
    g.modDurCache[s.audioPath] = d;
    return d;
}
void Game::ScrModSongs(float dt) {
    (void)dt;
    if (!modsScanned) RefreshMods();
    if (mods.empty() || modSel >= (int)mods.size()) { Go(Screen::Mods); return; }
    const ModInfo& mod = mods[modSel];
    if (modSongSel >= (int)mod.songs.size()) modSongSel = 0;
    const ModSong& sel = mod.songs[modSongSel];
    DrawBg(bgSong, texOk[3], 0.5f);
    DrawTextL("返回", 64, 36, 30, FadeC(WHITE, 0.9f));
    // left: picture.png (song name baked into image lower-left)
    Rectangle pic{0, 0, 940, 1080};
    Texture2D tex = ModTexFor(sel.picturePath);
    if (tex.id) {
        // cover-crop to panel aspect (never stretch; title stays lower-left)
        float targetAspect = pic.width / pic.height;
        float srcAspect = (float)tex.width / tex.height;
        Rectangle src{0, 0, (float)tex.width, (float)tex.height};
        if (srcAspect > targetAspect) {
            src.width = tex.height * targetAspect;
            src.x = 0;  // keep left side so baked title remains visible
        } else {
            src.height = tex.width / targetAspect;
            src.y = tex.height - src.height;  // keep bottom (title) visible
        }
        DrawTexturePro(tex, src, pic, {0,0}, 0, WHITE);
    } else {
        DrawRectangleGradientV((int)pic.x, (int)pic.y, (int)pic.width, (int)pic.height,
                               {34, 24, 72, 255}, {10, 12, 34, 255});
        DrawThinRing(pic.x + pic.width/2, pic.y + 300, 150, FadeC(COL_GOLD, 0.5f), 2.0f);
        DrawIcon(Icon::Music, pic.x + pic.width/2, pic.y + 300, 74, FadeC(COL_GOLD, 0.9f));
        DrawRectangleGradientV((int)pic.x, (int)(pic.y + pic.height - 180),
                               (int)pic.width, 180, FadeC(BLACK, 0), FadeC(BLACK, 0.78f));
        DrawTextL(sel.name.c_str(), pic.x + 40, pic.y + pic.height - 120, 48, COL_PALE, true);
        DrawTextL("（缺少 picture.png，備援顯示）", pic.x + 42, pic.y + pic.height - 52, 24,
                  FadeC(COL_CYAN, 0.85f));
    }
    DrawRectangleLinesEx(pic, 2.4f, FadeC(COL_GOLD, 0.9f));
    if (!mod.warning.empty())
        DrawTextL(("提醒：" + mod.warning).c_str(), 980, 820, 23,
                  Color{240, 190, 120, 255});
    // right: semicircle song menu (arc bulging from the right edge)
    DrawRing({2050, 470}, 760, 767, 95, 265, 64, FadeC(COL_GOLD, 0.65f));
    DrawRing({2050, 470}, 700, 704, 95, 265, 64, FadeC(COL_CYAN, 0.3f));
    float wheel = GetMouseWheelMove();
    if (wheel < 0) modSongSel = (modSongSel + 1) % (int)mod.songs.size();
    if (wheel > 0) modSongSel = (modSongSel + (int)mod.songs.size() - 1) % (int)mod.songs.size();
    if (IsKeyPressed(KEY_DOWN)) { modSongSel = (modSongSel + 1) % (int)mod.songs.size(); audio.PlayUi(0); }
    if (IsKeyPressed(KEY_UP)) {
        modSongSel = (modSongSel + (int)mod.songs.size() - 1) % (int)mod.songs.size();
        audio.PlayUi(0);
    }
    for (int i = 0; i < (int)mod.songs.size(); i++) {
        int rel = i - modSongSel;
        if (rel < -2 || rel > 2) continue;
        float y = 470 + rel * 122;
        float x = 1370 + fabsf((float)rel) * 58;      // arc curvature
        float w = 500 - fabsf((float)rel) * 40;
        Rectangle r{x, y - 52, w, 104};
        bool isSel = rel == 0, hover = MouseInRect(mouse, r);
        DrawBlade(r, FadeC(isSel ? Color{120,180,220,255} : COL_INK, isSel ? 0.5f : 0.78f),
                  isSel ? COL_CYAN : FadeC(COL_GOLD, 0.55f), 30);
        DrawIcon(Icon::Note, r.x + 56, y, isSel ? 30 : 24, isSel ? COL_PALE : COL_GOLD);
        DrawTextL(mod.songs[i].name.c_str(), r.x + 104, y - (isSel ? 24 : 20),
                  isSel ? 42 : 34, COL_PALE, isSel);
        if (hover && click) {
            if (isSel) { StartModLoading(); return; }
            modSongSel = i; audio.PlayUi(9);
        }
    }
    // right info block (user's format)
    double dur = ModSongDuration(*this, sel);
    Rectangle info{980, 270, 360, 520};
    DrawRectangleRec(info, FadeC(COL_INK, 0.88f));
    DrawRectangleLinesEx(info, 2.0f, FadeC(COL_GOLD, 0.85f));
    DrawTextL(sel.name.c_str(), info.x + 32, info.y + 26, 42, COL_PALE, true);
    char buf[256];
    snprintf(buf, sizeof buf, "製作人：\n%s\n\nBPM\n%.0f\n\nLua 螢幕動畫：\n%s\n\n難度：\n%s\n\n時長：\n%d:%02d",
             sel.author.c_str(), sel.bpm, sel.hasLua ? "有" : "無",
             sel.difficulty.c_str(), (int)dur / 60, (int)dur % 60);
    DrawTextL(buf, info.x + 32, info.y + 88, 27, COL_CYAN);
    if (BladeBtn(*this, {1400, 900, 440, 84}, "開始遊戲", true, 38)) {
        StartModLoading(); return;
    }
    DrawTextL("↑↓ 選擇 · Enter 開始 · ESC 返回", 1400, VH - 58, 26,
              FadeC(WHITE, 0.85f));
    if (IsKeyPressed(KEY_ENTER)) { StartModLoading(); return; }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Mods);
    // iris-out overlay while transitioning to loading
    if (irisToLoading) {
        double k = (time - irisAt) / 0.75;
        float radius = (float)(1500 * (1.0 - k));
        if (radius < 0) radius = 0;
        DrawRing({VW/2, VH/2}, radius, 1700, 0, 360, 96, BLACK);
        DrawRing({VW/2, VH/2}, radius - 6, radius, 0, 360, 96, FadeC(COL_GOLD, 0.9f));
        if (k >= 1.0) { irisToLoading = false; Go(Screen::ModLoading); }
    }
}
void Game::StartModLoading() {
    const ModInfo& mod = mods[modSel];
    const ModSong& sel = mod.songs[modSongSel];
    ModSong meta = sel;
    std::vector<Note> parsed;
    std::string err;
    if (!ParseSongJson(sel.chartPath, meta, &parsed, err)) {
        modalMsg = "譜面讀取失敗：" + err;
        modalUntil = time + 5.0;
        audio.PlayUi(3);
        return;
    }
    if (sel.audioPath.empty() || !fs::exists(sel.audioPath)) {
        modalMsg = "找不到音樂檔，無法開始（需要 mp3/ogg/wav）";
        modalUntil = time + 5.0;
        audio.PlayUi(3);
        return;
    }
    notes = parsed;
    curSong = nullptr;
    playTitle = sel.name;
    playAudioPath = sel.audioPath;
    playLuaPath = sel.luaPath;
    playBpm = sel.bpm;
    playDuration = meta.duration;
    playIsMod = true;
    playBestKey = "mod:" + mod.name + ":" + sel.name;
    playReturn = Screen::ModSongs;
    score = ScoreState{};
    paused = false; finished = false; songStarted = false;
    lastJudge = Judge::None;
    audio.StopBgm();
    irisAt = time; irisToLoading = true;
    audio.PlayUi(1);
}
void Game::ScrModLoading(float dt) {
    (void)dt;
    DrawRectangle(0, 0, (int)VW, (int)VH, BLACK);
    for (int i = 0; i < 110; i++) {
        unsigned h = (unsigned)(i * 2654435761u);
        float x = (h % 1920), y = ((h >> 11) % 1080);
        DrawCircleV({x, y}, 1.5f, FadeC(WHITE, 0.3f + 0.3f * sinf((float)time * 2 + i)));
    }
    double t = time - (irisAt + 0.75);
    DrawThinRing(VW/2, 430, 150, FadeC(COL_GOLD, 0.8f), 2.4f);
    DrawThinRing(VW/2, 430, 118, FadeC(COL_CYAN, 0.5f), 1.6f);
    DrawIcon(Icon::Music, VW/2, 430, 62, COL_GOLD);
    DrawTextC(playTitle.c_str(), VW/2, 625, 54, COL_PALE, true);
    char buf[160];
    snprintf(buf, sizeof buf, "%d 個音符 · BPM %.0f%s", (int)notes.size(), playBpm,
             playLuaPath.empty() ? "" : " · Lua 動畫：有");
    DrawTextC(buf, VW/2, 700, 29, COL_CYAN);
    const char* steps[] = {"載入譜面……", "載入音樂……", "載入 Lua 動畫……", "載入完成！"};
    int step = (int)fminf(3, t / 0.45);
    float prog = fminf(1.0f, (float)t / 1.8f);
    DrawLineEx({VW/2 - 420, 790}, {VW/2 + 420, 790}, 2, FadeC(WHITE, 0.25f));
    DrawLineEx({VW/2 - 420, 790}, {VW/2 - 420 + 840 * prog, 790}, 3.4f, COL_GOLD);
    DrawTextC(steps[step], VW/2, 820, 30, FadeC(COL_PALE, 0.92f));
    if (t > 1.9) {
        float blink = 0.55f + 0.45f * sinf((float)time * 2.6f);
        DrawTextC("點擊開始遊戲", VW/2, 905, 44, FadeC(WHITE, blink), true);
        if (click || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            if (!playLuaPath.empty()) {
                if (!lua.Load(playLuaPath))
                    ShowToast("Lua 載入失敗，錯誤會顯示在畫面下方");
            } else lua.Close();
            countdown = 0.05;
            playClock = -0.05;
            Go(Screen::Play);
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::ModSongs);
}

// ---------------- file picker ----------------
void Game::ScrFilePick(float dt) {
    (void)dt;
    HandleDropped(*this);
    Header2(*this, "新增模組", Icon::Diamond,
            "選擇模組資料夾或 ZIP 檔案（也可以直接拖進視窗）");
    DrawTextL(("目前位置：" + pickDir).c_str(), 100, 215, 27, COL_CYAN);
    struct Entry { std::string name, path; bool isDir; };
    std::vector<Entry> entries;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(pickDir, ec)) {
        std::string name = e.path().filename().string();
        if (!name.empty() && name[0] == '.') continue;
        bool isDir = e.is_directory(ec);
        std::string ext = e.path().extension().string();
        for (auto& c : ext) c = (char)tolower((unsigned char)c);
        if (isDir || ext == ".zip") entries.push_back({name, e.path().string(), isDir});
    }
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        if (a.isDir != b.isDir) return a.isDir > b.isDir;
        return a.name < b.name;
    });
    float wheel = GetMouseWheelMove();
    if (wheel < 0) pickScroll++;
    if (wheel > 0) pickScroll--;
    int maxScroll = (int)entries.size() > 9 ? (int)entries.size() - 9 : 0;
    if (pickScroll > maxScroll) pickScroll = maxScroll;
    if (pickScroll < 0) pickScroll = 0;
    float y = 270;
    for (int i = pickScroll; i < (int)entries.size() && i < pickScroll + 9; i++) {
        const Entry& e = entries[i];
        Rectangle r{100, y, 1180, 62};
        bool sel = pickSel == e.path, hover = MouseInRect(mouse, r);
        DrawBlade(r, FadeC(sel ? Color{90,160,210,255} : COL_INK, sel ? 0.5f : 0.8f),
                  sel || hover ? COL_CYAN : FadeC(COL_GOLD, 0.5f), 18);
        DrawIcon(e.isDir ? Icon::Book : Icon::Diamond, r.x + 48, y + 31, 21,
                 e.isDir ? COL_GOLD : COL_CYAN);
        DrawTextL(e.name.c_str(), r.x + 92, y + 14, 30, COL_PALE);
        DrawTextL(e.isDir ? "資料夾" : "ZIP", r.x + 1060, y + 16, 25, FadeC(COL_CYAN, 0.9f));
        if (hover && click) {
            if (e.isDir && pickSel == e.path) {   // second click enters folder
                pickDir = e.path; pickSel.clear(); pickScroll = 0;
            } else {
                pickSel = e.path;
                audio.PlayUi(9);
            }
        }
        y += 74;
    }
    if (entries.empty())
        DrawTextC("這個資料夾裡沒有子資料夾或 ZIP", 690, 520, 32, FadeC(WHITE, 0.75f));
    float bx = 1360;
    if (BladeBtn(*this, {bx, 270, 460, 76}, "安裝選取的模組", true, 33)) {
        if (pickSel.empty()) {
            modalMsg = "請先點選一個模組資料夾或 ZIP";
            modalUntil = time + 4.0;
            audio.PlayUi(3);
        } else {
            TryInstallMod(pickSel);
            if (time < modalUntil && modalMsg.rfind("安裝成功", 0) == 0 ||
                modalMsg.rfind("模組更新成功", 0) == 0)
                Go(Screen::Mods);
        }
    }
    if (BladeBtn(*this, {bx, 370, 460, 68}, "安裝目前資料夾", false, 31)) {
        TryInstallMod(pickDir);
        if (modalMsg.rfind("安裝成功", 0) == 0 || modalMsg.rfind("模組更新成功", 0) == 0)
            Go(Screen::Mods);
    }
    if (BladeBtn(*this, {bx, 462, 460, 68}, "上一層資料夾", false, 31)) {
        fs::path parent = fs::path(pickDir).parent_path();
        if (!parent.empty()) { pickDir = parent.string(); pickSel.clear(); pickScroll = 0; }
    }
    if (BladeBtn(*this, {bx, 554, 460, 68}, "開啟模組資料夾", false, 31)) {
        std::error_code ec2;
        fs::create_directories(ModsRootUser(), ec2);
#ifdef _WIN32
        std::string cmd = "explorer \"" + ModsRootUser() + "\"";
#else
        std::string cmd = "xdg-open \"" + ModsRootUser() + "\" >/dev/null 2>&1 &";
#endif
        (void)system(cmd.c_str());
        ShowToast("已開啟模組資料夾，把模組放進去後重新進入模組頁");
    }
    DrawTextL("點一下選取，再點一次資料夾可進入", bx, 660, 25, FadeC(WHITE, 0.8f));
    DrawTextL("安裝後會複製到模組資料夾，", bx, 700, 25, FadeC(WHITE, 0.8f));
    DrawTextL("解除安裝遊戲不會刪掉你的模組。", bx, 738, 25, FadeC(WHITE, 0.8f));
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Mods);
}

// ---------------- settings (full) ----------------
static const char* KeyName(int k) {
    static char buf[32];
    if (k >= 65 && k <= 90) { snprintf(buf, sizeof buf, "%c", k); return buf; }
    if (k >= 48 && k <= 57) { snprintf(buf, sizeof buf, "%c", k); return buf; }
    switch (k) {
        case 32: return "SPACE";
        case 257: return "ENTER";
        case 258: return "TAB";
        case 340: return "SHIFT";
        case 341: return "CTRL";
        case 342: return "ALT";
        case 262: return "RIGHT";
        case 263: return "LEFT";
        case 264: return "DOWN";
        case 265: return "UP";
        default: snprintf(buf, sizeof buf, "KEY %d", k); return buf;
    }
}
void Game::ScrSettings(float dt) {
    (void)dt;
    // Preview 02: title top-left, category rail left, panel right, ASTRA edge.
    DrawBg(bgSettings3, tex3Ok[1], 0.05f);
    bool en = save.language == 1;
    DrawTextL(en ? "SETTINGS" : "設定", 64, 36, 72, COL_PALE, true);
    DrawTextL("S E T T I N G S", 70, 118, 24, COL_GOLD);
    struct Cat { const char* zh; const char* en; Icon icon; };
    static const Cat cats[6] = {{"畫面","GRAPHICS",Icon::Earth},{"音訊","AUDIO",Icon::Note},
        {"遊玩","GAMEPLAY",Icon::Music},{"操作","CONTROLS",Icon::Star},
        {"系統","SYSTEM",Icon::Gear},{"存檔","DATA",Icon::Book}};
    int activeCat = settingsScroll < 5 ? 0 : settingsScroll < 11 ? 1
                  : settingsScroll < 16 ? 2 : settingsScroll < 26 ? 3 : 5;
    for (int i = 0; i < 6; i++) {
        Rectangle r{56, 210.0f + i * 128, 360, 108};
        bool sel = i == activeCat;
        DrawRectangleRec(r, FadeC(sel ? Color{86,64,40,255} : COL_INK, sel ? 0.75f : 0.78f));
        DrawRectangleLinesEx(r, sel ? 2.6f : 1.4f, sel ? COL_GOLD : FadeC(WHITE, 0.3f));
        if (sel) DrawRectangleRec({r.x, r.y, 5, r.height}, COL_GOLD);
        DrawIcon(cats[i].icon, r.x + 62, r.y + 54, 28, sel ? COL_PALE : COL_GOLD);
        DrawTextL(cats[i].zh, r.x + 116, r.y + 22, 36, COL_PALE);
        DrawTextL(cats[i].en, r.x + 116, r.y + 68, 20, FadeC(COL_CYAN, 0.9f));
        if (MouseInRect(mouse, r) && click) {
            static const int jumps[6] = {0, 5, 11, 16, 14, 26};
            settingsScroll = jumps[i]; audio.PlayUi(9);
        }
    }
    Rectangle panel{460, 170, 1120, 800};
    DrawRectangleRec(panel, FadeC(COL_INK, 0.92f));
    DrawRectangleLinesEx(panel, 2.2f, FadeC(COL_GOLD, 0.85f));
    static const char* resNames[4] = {"1280 × 720", "1920 × 1080", "2560 × 1440", "3840 × 2160"};
    static const int resXY[4][2] = {{1280,720},{1920,1080},{2560,1440},{3840,2160}};
    const char* qNames[4] = {en?"LOW":"低", en?"MEDIUM":"中", en?"HIGH":"高", en?"ULTRA":"極高"};
    struct Row { const char* label; std::string value; int id; bool slider; float frac; };
    char buf[96];
    std::vector<Row> rows;
    auto pct = [&](float v) { snprintf(buf, sizeof buf, "%.0f%%", v * 100); return std::string(buf); };
    rows.push_back({en?"Resolution":"畫面解析度", resNames[save.resolutionIndex], 0, false, 0});
    rows.push_back({en?"Fullscreen":"全螢幕", save.fullscreen ? (en?"ON":"開") : (en?"OFF":"關"), 1, false, 0});
    snprintf(buf, sizeof buf, "%d FPS", save.fpsCap);
    rows.push_back({en?"FPS limit":"幀率上限", buf, 2, false, 0});
    rows.push_back({en?"Quality":"畫質", qNames[save.quality], 3, false, 0});
    rows.push_back({en?"VSync":"垂直同步", save.vsync ? (en?"ON":"開") : (en?"OFF":"關"), 4, false, 0});
    rows.push_back({en?"Master volume":"主音量", pct(save.volMaster), 5, true, save.volMaster});
    rows.push_back({en?"BGM volume":"背景音樂", pct(save.volBgm), 6, true, save.volBgm});
    rows.push_back({en?"Song volume":"遊戲歌曲", pct(save.volSong), 7, true, save.volSong});
    rows.push_back({en?"UI sound":"介面音效", pct(save.volUi), 8, true, save.volUi});
    rows.push_back({en?"Judge sound":"判定音效", pct(save.volJudge), 9, true, save.volJudge});
    rows.push_back({en?"Voice volume":"語音音量", pct(save.volVoice), 10, true, save.volVoice});
    snprintf(buf, sizeof buf, "%+d ms", save.judgeOffsetMs);
    rows.push_back({en?"Judge offset":"判定偏移", buf, 11, false, 0});
    snprintf(buf, sizeof buf, "%.1f", save.noteSpeed);
    rows.push_back({en?"Note speed":"音符速度", buf, 12, true, (save.noteSpeed - 3) / 7});
    snprintf(buf, sizeof buf, "%.2f", save.mouseSens);
    rows.push_back({en?"Mouse sensitivity":"滑鼠靈敏度", buf, 13, true, (save.mouseSens - 0.4f) / 1.6f});
    snprintf(buf, sizeof buf, "%.0f%%", save.uiScale * 100);
    rows.push_back({en?"UI scale":"介面縮放", buf, 14, true, (save.uiScale - 0.8f) / 0.5f});
    rows.push_back({en?"Language":"語言", en ? "English" : "繁體中文", 15, false, 0});
    const char* dirNames[10] = {"上", "右上", "右", "右下", "下", "左下", "左", "左上", "SKY", "暫停"};
    for (int i = 0; i < 10; i++) {
        std::string label = std::string(en ? "Key " : "鍵位 · ") + dirNames[i];
        // label storage: use static thread_local strings
        static std::string labels[10];
        labels[i] = label;
        rows.push_back({labels[i].c_str(),
                        keyCapture == i ? (en ? "press a key…" : "請按一個鍵…") : KeyName(save.keys[i]),
                        100 + i, false, 0});
    }
    rows.push_back({en?"Save: backup now":"存檔管理 · 立即備份", en?"BACKUP":"備份", 200, false, 0});
    rows.push_back({en?"Save: restore backup":"存檔管理 · 還原備份", en?"RESTORE":"還原", 201, false, 0});
    rows.push_back({en?"Save: open folder":"存檔管理 · 開啟資料夾", en?"OPEN":"開啟", 202, false, 0});
    rows.push_back({en?"Save: reset all":"存檔管理 · 重置存檔", en?"RESET":"重置", 203, false, 0});

    float wheel = GetMouseWheelMove();
    if (wheel < 0) settingsScroll++;
    if (wheel > 0) settingsScroll--;
    int visible = 12;
    int maxScroll = (int)rows.size() > visible ? (int)rows.size() - visible : 0;
    if (settingsScroll > maxScroll) settingsScroll = maxScroll;
    if (settingsScroll < 0) settingsScroll = 0;

    if (keyCapture >= 0) {
        int k = GetKeyPressed();
        if (k != 0 && k != KEY_ESCAPE) {
            save.keys[keyCapture] = k;
            keyCapture = -1;
            SaveGame(save);
            ShowToast(en ? "Key binding saved" : "鍵位已儲存");
            audio.PlayUi(1);
        } else if (IsKeyPressed(KEY_ESCAPE)) keyCapture = -1;
    }
    auto applyAudio = [&]() {
        audio.volMaster = save.volMaster; audio.volBgm = save.volBgm;
        audio.volSong = save.volSong; audio.volUi = save.volUi;
        audio.volJudge = save.volJudge; audio.volVoice = save.volVoice;
        audio.volSfx = save.volSfx;
        audio.ApplyVolumes();
    };
    static double resetArmUntil = 0;
    float y = 205;
    for (int idx = settingsScroll; idx < (int)rows.size() && idx < settingsScroll + visible; idx++) {
        Row& row = rows[idx];
        DrawTextL(row.label, panel.x + 56, y, 31, COL_PALE);
        float ctrlX = panel.x + 540;
        if (row.slider) {
            float sx = ctrlX, sw = 360;
            DrawLineEx({sx, y + 18}, {sx + sw, y + 18}, 3, FadeC(WHITE, 0.35f));
            DrawLineEx({sx, y + 18}, {sx + sw * row.frac, y + 18}, 3.4f, COL_GOLD);
            DrawIcon(Icon::Star, sx + sw * row.frac, y + 18, 13, COL_GOLD);
            DrawTextL(row.value.c_str(), sx + sw + 30, y, 30, COL_CYAN);
            if (clickDown && MouseInRect(mouse, {sx - 12, y - 10, sw + 24, 54})) {
                float f = fmaxf(0, fminf(1, (mouse.x - sx) / sw));
                switch (row.id) {
                    case 5: save.volMaster = f; break;
                    case 6: save.volBgm = f; break;
                    case 7: save.volSong = f; break;
                    case 8: save.volUi = f; break;
                    case 9: save.volJudge = f; break;
                    case 10: save.volVoice = f; break;
                    case 12: save.noteSpeed = 3 + f * 7; break;
                    case 13: save.mouseSens = 0.4f + f * 1.6f; break;
                    case 14: save.uiScale = 0.8f + f * 0.5f; break;  // stored; canvas fit is fixed letterbox
                }
                applyAudio();
            }
            if (click && MouseInRect(mouse, {sx - 12, y - 10, sw + 24, 54})) audio.PlayUi(0);
        } else {
            Rectangle minus{ctrlX, y - 6, 56, 48}, plus{ctrlX + 430, y - 6, 56, 48};
            bool isKey = row.id >= 100 && row.id < 200;
            bool isSave = row.id >= 200;
            if (!isKey && !isSave) {
                for (int b = 0; b < 2; b++) {
                    Rectangle r = b == 0 ? minus : plus;
                    bool hover = MouseInRect(mouse, r);
                    DrawCircleV({r.x + 28, r.y + 24}, 26, FadeC(COL_INK, 0.9f));
                    DrawThinRing(r.x + 28, r.y + 24, 26, hover ? COL_CYAN : COL_GOLD, 2.0f);
                    DrawTextC(b == 0 ? "−" : "+", r.x + 28, r.y + 5, 34, COL_PALE);
                    if (hover && click) {
                        int d = b == 0 ? -1 : 1;
                        audio.PlayUi(9);
                        switch (row.id) {
                            case 0:
                                ApplyDisplayChange(
                                    (save.resolutionIndex + d + 4) % 4, save.fullscreen);
                                break;
                            case 1:
                                ApplyDisplayChange(save.resolutionIndex, !save.fullscreen);
                                break;
                            case 2:
                                save.fpsCap = save.fpsCap == 30 ? (d > 0 ? 60 : 120)
                                            : save.fpsCap == 60 ? (d > 0 ? 120 : 30)
                                                                : (d > 0 ? 30 : 60);
                                SetTargetFPS(save.fpsCap); break;
                            case 3: save.quality = (save.quality + d + 4) % 4; break;
                            case 4:
                                save.vsync = !save.vsync;
                                if (save.vsync) SetWindowState(FLAG_VSYNC_HINT);
                                else ClearWindowState(FLAG_VSYNC_HINT);
                                break;
                            case 11: save.judgeOffsetMs += d * 5; break;
                            case 15: save.language = save.language == 0 ? 1 : 0; break;
                        }
                        applyAudio();
                    }
                }
            }
            Rectangle valRect{ctrlX + 70, y - 6, 346, 48};
            bool vHover = MouseInRect(mouse, valRect);
            if (isKey || isSave) {
                DrawBlade(valRect, FadeC(vHover ? Color{90,160,210,255} : COL_INK,
                                         vHover ? 0.55f : 0.85f),
                          keyCapture == row.id - 100 ? COL_CYAN : COL_GOLD, 14);
            }
            DrawTextC(row.value.c_str(), ctrlX + 243, y, 31,
                      keyCapture == row.id - 100 ? COL_CYAN : COL_PALE);
            if ((isKey || isSave) && vHover && click) {
                if (isKey) { keyCapture = row.id - 100; audio.PlayUi(9); }
                else if (row.id == 200) {
                    SaveGame(save);
                    std::error_code ec;
                    fs::copy_file(SaveDirPath() + "/save.dat",
                                  SaveDirPath() + "/save-manual.bak",
                                  fs::copy_options::overwrite_existing, ec);
                    ShowToast(ec ? "備份失敗" : "存檔已備份");
                    audio.PlayUi(ec ? 3 : 8);
                } else if (row.id == 201) {
                    std::error_code ec;
                    if (fs::exists(SaveDirPath() + "/save-manual.bak")) {
                        fs::copy_file(SaveDirPath() + "/save-manual.bak",
                                      SaveDirPath() + "/save.dat",
                                      fs::copy_options::overwrite_existing, ec);
                        if (!ec && LoadGame(save)) { applyAudio(); ShowToast("已還原備份存檔"); }
                        else ShowToast("還原失敗");
                    } else ShowToast("尚無手動備份");
                    audio.PlayUi(9);
                } else if (row.id == 202) {
                    std::error_code ec;
                    fs::create_directories(SaveDirPath(), ec);
#ifdef _WIN32
                    std::string cmd = "explorer \"" + SaveDirPath() + "\"";
#else
                    std::string cmd = "xdg-open \"" + SaveDirPath() + "\" >/dev/null 2>&1 &";
#endif
                    (void)system(cmd.c_str());
                    ShowToast("已開啟存檔資料夾");
                } else if (row.id == 203) {
                    if (time < resetArmUntil) {
                        SaveData fresh;
                        fresh.resolutionIndex = save.resolutionIndex;
                        fresh.fullscreen = save.fullscreen;
                        fresh.fpsCap = save.fpsCap;
                        save = fresh;
                        SaveGame(save);
                        applyAudio();
                        ShowToast("存檔已重置（顯示設定保留）");
                        audio.PlayUi(8);
                        resetArmUntil = 0;
                    } else {
                        resetArmUntil = time + 3.0;
                        ShowToast("再按一次確認重置存檔（3 秒內）");
                        audio.PlayUi(3);
                    }
                }
            }
        }
        y += 62;
    }
    // scroll indicator
    float trackY = 195, trackH = visible * 62;
    DrawLineEx({panel.x + panel.width - 46, trackY}, {panel.x + panel.width - 46, trackY + trackH},
               3, FadeC(WHITE, 0.25f));
    float thumbH = trackH * visible / (float)rows.size();
    float thumbY = trackY + (trackH - thumbH) * (maxScroll ? (float)settingsScroll / maxScroll : 0);
    DrawLineEx({panel.x + panel.width - 46, thumbY}, {panel.x + panel.width - 46, thumbY + thumbH},
               5, COL_GOLD);
    DrawTextC(en ? "Scroll for more · ESC to save and return"
                 : "滾輪看更多設定 · ESC 返回並儲存",
              VW/2, panel.y + panel.height - 52, 26, FadeC(WHITE, 0.78f));
    if (IsKeyPressed(KEY_ESCAPE) && keyCapture < 0) {
        SaveGame(save);
        ShowToast(en ? "Settings saved" : "設定已儲存");
        audio.PlayUi(2);
        Go(settingsReturn);
    }
}
