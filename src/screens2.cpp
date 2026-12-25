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
    g.DrawBg4(0, g.bgLobby, g.texOk[1], 0.55f);
    DrawIcon(icon, VW/2 - TextW(title, 54, true)/2 - 56, 104, 34, COL_GOLD);
    DrawTextC(title, VW/2 + 20, 78, 54, COL_PALE, true);
    if (sub) DrawTextC(sub, VW/2, 142, 26, FadeC(COL_CYAN, 0.92f));
    DrawLineEx({VW/2 - 460, 182}, {VW/2 + 460, 182}, 1.8f, FadeC(COL_GOLD, 0.8f));
    DrawTextL("ESC 返回", 44, VH - 58, 26, FadeC(WHITE, 0.85f));
}
static bool BladeBtn(Game& g, Rectangle r, const char* label, bool primary = false,
                     float fontSize = 32) {
    bool hover = DrawGoldButtonFace(r, g.mouse, primary);
    DrawTextC(label, r.x + r.width/2, r.y + r.height/2 - fontSize/2 - 2, fontSize,
              primary ? COL_INK : COL_PALE);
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
    DrawBg4(4, bgLobby, texOk[1], 0.35f);
    DrawIcon(Icon::Star, 58, 58, 24, COL_GOLD);
    DrawTextL("劇情回顧", 96, 22, 62, COL_PALE, true);
    DrawTextSpacedL("STORY REVIEW", 100, 94, 24, COL_GOLD, 6);
    DrawTextL("第一章 HEAL YOUR HEART · 治療你的心情", 100, 130, 27,
              FadeC(COL_CYAN, 0.92f));
    DrawTextL("ESC 返回", 44, VH - 58, 26, FadeC(WHITE, 0.85f));
    const SongInfo* songs[6];
    int n = 0;
    for (int i = 0; i < kSongCount && n < 6; i++)
        if (std::string(kSongs[i].group) == "chapter1") songs[n++] = &kSongs[i];
    float y = 195;
    for (int i = 0; i < n; i++) {
        Rectangle r{120, y, 760, 104};
        bool sel = i == storySel, hover = MouseInRect(mouse, r);
        DrawRectangleRec(r, FadeC(sel ? Color{70,52,120,255} : Color{12,14,42,255},
                                  sel ? 0.92f : 0.88f));
        DrawRectangleLinesEx(r, sel || hover ? 2.8f : 1.6f,
                             sel ? COL_GOLD : FadeC(WHITE, 0.32f));
        if (sel) DrawRectangleRec({r.x, r.y, 6, r.height}, COL_GOLD);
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
    Rectangle lock{120, y + 2, 760, 64};
    DrawBlade(lock, FadeC(COL_INK, 0.7f), FadeC(WHITE, 0.3f), 20);
    DrawIcon(Icon::Lock, lock.x + 62, lock.y + 32, 22, FadeC(WHITE, 0.55f));
    DrawTextL("第二章 FIND YOUR JOY · 第三章 RECALL THE WORLD（尚未開放）",
              lock.x + 116, lock.y + 16, 27, FadeC(WHITE, 0.6f));
    // right: selected story
    const SongInfo* sel = songs[storySel];
    Rectangle panel{960, 225, 840, 640};
    DrawGlassPanel(panel, 0.93f);
    if (artAstraFaceOk) {
        DrawTexturePro(artAstraFace,
                       {0, 0, (float)artAstraFace.width, (float)artAstraFace.height},
                       {panel.x + panel.width - 284, panel.y + 24, 260, 115},
                       {0,0}, 0, WHITE);
        DrawRectangleLinesEx({panel.x + panel.width - 284, panel.y + 24, 260, 115},
                             1.8f, FadeC(COL_GOLD, 0.8f));
    }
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
static void ScrMissionsSeason(Game& g, bool seasonMode) {
    RollDaily(g);
    // Preview 06 measured layout: 任務·季節 title top-left, currency pills
    // top-right, daily-mission glass panel left (x45 w740), season panel
    // right (x820 w1055) with ASTRA lantern art, rewards + season button.
    g.DrawBg4(5, g.bgLobby, g.texOk[1], 0.0f);
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    int month = tmv.tm_mon + 1, year = tmv.tm_year + 1900;
    const char* seasonName = (month >= 3 && month <= 5) ? "春季星願" :
                             (month >= 6 && month <= 8) ? "夏季星願" :
                             (month >= 9 && month <= 11) ? "秋季星願" : "冬季星願";
    const char* seasonEn = (month >= 3 && month <= 5) ? "SPRING WISH" :
                           (month >= 6 && month <= 8) ? "SUMMER WISH" :
                           (month >= 9 && month <= 11) ? "AUTUMN WISH" : "WINTER WISH";
    const char* seasonKey = (month >= 3 && month <= 5) ? "spring" :
                            (month >= 6 && month <= 8) ? "summer" :
                            (month >= 9 && month <= 11) ? "autumn" : "winter";
    int seasonStartMonth = (month >= 3 && month <= 5) ? 3 : (month >= 6 && month <= 8) ? 6 :
                           (month >= 9 && month <= 11) ? 9 : 12;
    int seasonEndMonth = seasonStartMonth == 12 ? 3 : seasonStartMonth + 3;
    std::tm end = tmv;
    end.tm_mon = seasonEndMonth - 1; end.tm_mday = 1;
    end.tm_hour = end.tm_min = end.tm_sec = 0;
    if (seasonEndMonth <= month) end.tm_year++;
    double secsLeft = difftime(mktime(&end), t);
    // header
    bool backH = MouseInRect(g.mouse, {24, 18, 190, 54});
    DrawIcon(Icon::Back, 52, 45, 18, backH ? COL_CYAN : COL_GOLD);
    DrawTextL("返回", 84, 22, 30, backH ? COL_CYAN : COL_PALE);
    DrawTextSpacedL("BACK", 86, 56, 17, FadeC(COL_GOLD, 0.85f), 4);
    if (backH && g.click) { g.Go(Screen::Lobby); return; }
    DrawTextL("任務 · 季節", 104, 84, 72, COL_PALE, true);
    DrawTextSpacedL("MISSIONS / SEASON", 112, 164, 23, COL_GOLD, 6);
    // top-right currency pills + level + gear + close
    DrawPill({1060, 26, 250, 58}, FadeC(Color{10,12,40,255}, 0.88f),
             FadeC(COL_GOLD, 0.75f), 1.8f);
    DrawIcon(Icon::Coin, 1100, 55, 19, COL_GOLD);
    DrawTextL(FormatNum(g.save.currency).c_str(), 1132, 40, 32, COL_PALE);
    DrawTextC("+", 1278, 40, 30, COL_GOLD);
    DrawPill({1326, 26, 230, 58}, FadeC(Color{10,12,40,255}, 0.88f),
             FadeC(COL_CYAN, 0.75f), 1.8f);
    DrawIcon(Icon::Diamond, 1364, 55, 18, COL_CYAN);
    DrawTextL(FormatNum(g.save.diamonds).c_str(), 1394, 40, 32, COL_PALE);
    DrawTextC("+", 1524, 40, 30, COL_CYAN);
    char buf[256];
    snprintf(buf, sizeof buf, "Lv. %d", g.save.playerLevel);
    DrawPill({1572, 26, 170, 58}, FadeC(Color{10,12,40,255}, 0.88f),
             FadeC(COL_GOLD, 0.6f), 1.6f);
    DrawTextC(buf, 1657, 40, 30, COL_PALE);
    bool gearH = MouseInCircle(g.mouse, 1796, 55, 30);
    DrawCircleV({1796, 55}, 30, FadeC(COL_INK, 0.85f));
    DrawThinRing(1796, 55, 30, gearH ? COL_CYAN : FadeC(COL_GOLD, 0.8f), 2.0f);
    DrawIcon(Icon::Gear, 1796, 55, 18, COL_PALE);
    if (gearH && g.click) { g.settingsReturn = Screen::Missions; g.Go(Screen::Settings); return; }
    bool closeH = MouseInCircle(g.mouse, 1872, 55, 30);
    DrawCircleV({1872, 55}, 30, FadeC(COL_INK, 0.85f));
    DrawThinRing(1872, 55, 30, closeH ? COL_CYAN : FadeC(COL_GOLD, 0.8f), 2.0f);
    DrawLineEx({1860, 43}, {1884, 67}, 3, COL_PALE);
    DrawLineEx({1884, 43}, {1860, 67}, 3, COL_PALE);
    if (closeH && g.click) { g.Go(Screen::Lobby); return; }

    static const MissionDef daily[] = {
        {"play1", "今日演奏", "完成 1 首歌曲", 1, 60, 0},
        {"play3", "星環熱身", "完成 3 首歌曲", 3, 120, 0},
        {"perfect50", "閃耀之手", "今日打出 50 個 PERFECT", 50, 100, 1},
        {"combo100", "連擊大師", "今日單曲 MAX COMBO 達到 100", 100, 150, 2},
        {"mod1", "模組探險家", "遊玩 1 首模組歌曲", 1, 100, 3},
    };
    static const MissionDef season[] = {
        {"play20", "季節演奏家", "累積完成 20 首歌曲", 20, 500, 4},
        {"perfect1000", "千星閃耀", "累積打出 1000 個 PERFECT", 1000, 800, 5},
        {"mod5", "模組收藏家", "累積遊玩 5 首模組歌曲", 5, 400, 6},
        {"story6", "讀完第一章", "閱讀第一章全部 6 段劇情", 6, 300, 7},
        {"own3", "小小奇蹟", "擁有 3 件商店物品", 3, 300, 8},
    };
    const MissionDef* defs = seasonMode ? season : daily;
    std::string keyPrefix = seasonMode
        ? "season_" + std::to_string(year) + "_" + seasonKey + "_"
        : "daily_" + TodayStr() + "_";
    // left panel
    Rectangle panel{45, 215, 740, 828};
    DrawGlassPanel(panel, 0.93f);
    DrawIcon(Icon::Book, panel.x + 58, panel.y + 52, 26, COL_GOLD);
    DrawTextL(seasonMode ? "季節任務" : "每日任務", panel.x + 104, panel.y + 24,
              42, COL_PALE, true);
    DrawTextSpacedL(seasonMode ? "SEASON MISSIONS" : "DAILY MISSIONS",
                    panel.x + 106, panel.y + 74, 19, FadeC(COL_CYAN, 0.85f), 4);
    if (!seasonMode) {
        int secsToMidnight = 86400 - (tmv.tm_hour * 3600 + tmv.tm_min * 60 + tmv.tm_sec);
        snprintf(buf, sizeof buf, "每日重置 %02d:%02d:%02d",
                 secsToMidnight / 3600, (secsToMidnight / 60) % 60, secsToMidnight % 60);
    } else {
        snprintf(buf, sizeof buf, "換季倒數 %.0f 天", secsLeft / 86400.0);
    }
    DrawTextL(buf, panel.x + panel.width - 34 - TextW(buf, 25), panel.y + 38, 25,
              FadeC(WHITE, 0.85f));
    int doneCount = 0;
    for (int i = 0; i < 5; i++)
        if (MissionProgress(g, defs[i].kind) >= defs[i].target) doneCount++;
    DrawTextL(seasonMode ? "季節進度" : "今日進度", panel.x + 40, panel.y + 118, 26,
              FadeC(WHITE, 0.88f));
    DrawLineEx({panel.x + 170, panel.y + 134}, {panel.x + 560, panel.y + 134}, 5,
               FadeC(WHITE, 0.22f));
    DrawLineEx({panel.x + 170, panel.y + 134},
               {panel.x + 170 + 390 * doneCount / 5.0f, panel.y + 134}, 5, COL_GOLD);
    snprintf(buf, sizeof buf, "%d / 5", doneCount);
    DrawTextL(buf, panel.x + 596, panel.y + 118, 28, COL_GOLD);
    const Icon missionIcons[5] = {Icon::Note, Icon::Star, Icon::Diamond,
                                  Icon::Calendar, Icon::Earth};
    float y = panel.y + 168;
    for (int i = 0; i < 5; i++) {
        const MissionDef& d = defs[i];
        int prog = MissionProgress(g, d.kind);
        bool done = prog >= d.target;
        std::string key = keyPrefix + d.id;
        bool claimed = g.save.claimed[key];
        Rectangle r{panel.x + 28, y, panel.width - 56, 112};
        DrawRectangleRec(r, FadeC(Color{18,20,52,255}, 0.88f));
        DrawRectangleLinesEx(r, 1.6f,
                             FadeC(done && !claimed ? COL_GOLD : WHITE,
                                   done && !claimed ? 0.85f : 0.22f));
        DrawCircleV({r.x + 58, y + 56}, 38, FadeC(COL_INK, 0.9f));
        DrawThinRing(r.x + 58, y + 56, 38,
                     FadeC(claimed ? Color{150,230,170,255} : COL_GOLD,
                           claimed ? 0.9f : 0.8f), 2.2f);
        DrawIcon(claimed ? Icon::Check : missionIcons[i], r.x + 58, y + 56, 22,
                 claimed ? Color{150,230,170,255} : COL_GOLD);
        DrawTextL(d.name, r.x + 118, y + 16, 33, COL_PALE);
        DrawTextL(d.desc, r.x + 118, y + 58, 24, FadeC(COL_CYAN, 0.9f));
        float frac = d.target > 0 ? fminf(1.0f, (float)prog / d.target) : 0;
        DrawLineEx({r.x + 118, y + 96}, {r.x + 330, y + 96}, 4, FadeC(WHITE, 0.22f));
        DrawLineEx({r.x + 118, y + 96}, {r.x + 118 + 212 * frac, y + 96}, 4, COL_GOLD);
        snprintf(buf, sizeof buf, "%d / %d", prog > d.target ? d.target : prog, d.target);
        DrawTextL(buf, r.x + 348, y + 82, 26, done ? COL_GOLD : COL_PALE);
        DrawIcon(Icon::Coin, r.x + 470, y + 56, 17, COL_GOLD);
        snprintf(buf, sizeof buf, "× %ld", d.reward);
        DrawTextL(buf, r.x + 496, y + 42, 27, COL_PALE);
        Rectangle btn{r.x + 566, y + 28, 118, 56};
        if (claimed) {
            DrawPill(btn, FadeC(Color{10,12,40,255}, 0.85f), FadeC(WHITE, 0.3f), 1.6f);
            DrawTextC("已領取", btn.x + 59, btn.y + 14, 26, FadeC(WHITE, 0.6f));
        } else if (done) {
            bool h = DrawGoldButtonFace(btn, g.mouse, true);
            DrawTextC("領取", btn.x + 59, btn.y + 13, 29, COL_INK);
            if (h && g.click) {
                g.save.currency += d.reward;
                g.save.claimed[key] = true;
                SaveGame(g.save);
                g.audio.PlayUi(8);
                g.ShowToast(std::string("任務完成：") + d.name);
                g.SpawnParticles({btn.x + 59, btn.y + 28}, 40, COL_GOLD, 260);
            }
        } else {
            bool h = DrawGoldButtonFace(btn, g.mouse, false);
            DrawTextC("進行中", btn.x + 59, btn.y + 14, 26, FadeC(WHITE, 0.8f));
            if (h && g.click) { g.audio.PlayUi(3); g.ShowToast("任務尚未完成"); }
        }
        y += 126;
    }
    DrawTextC(seasonMode ? "季節獎勵每季可領取一次" : "每日任務將於重置時間後更新",
              panel.x + panel.width/2, panel.y + panel.height - 48, 25,
              FadeC(WHITE, 0.75f));
    // right season panel (ASTRA lantern art in bg)
    Rectangle sp{820, 120, 1055, 923};
    DrawRectangleLinesEx(sp, 2.2f, FadeC(COL_GOLD, 0.8f));
    DrawRectangleLinesEx({sp.x + 7, sp.y + 7, sp.width - 14, sp.height - 14}, 1.0f,
                         FadeC(COL_GOLD, 0.35f));
    DrawTextL(seasonName, sp.x + 64, sp.y + 330, 76, COL_PALE, true);
    DrawTextSpacedL(seasonEn, sp.x + 70, sp.y + 422, 28, COL_GOLD, 7);
    snprintf(buf, sizeof buf, "%d.%02d.01 — %d.%02d.01", year, seasonStartMonth,
             seasonEndMonth <= month ? year + 1 : year, seasonEndMonth);
    DrawTextL(buf, sp.x + 70, sp.y + 462, 26, FadeC(WHITE, 0.88f));
    DrawTextL("在雪落之前，向星空許下一個願望。", sp.x + 70, sp.y + 500, 29, COL_PALE);
    DrawTextL("Make a wish upon the falling snow and stars.", sp.x + 70, sp.y + 540,
              23, FadeC(COL_CYAN, 0.88f));
    int dLeft = (int)(secsLeft / 86400), hLeft = (int)(secsLeft / 3600) % 24,
        mLeft = (int)(secsLeft / 60) % 60;
    snprintf(buf, sizeof buf, "剩餘時間 %d 天 %02d 小時 %02d 分", dLeft, hLeft, mLeft);
    Rectangle timePill{sp.x + 64, sp.y + 592, 430, 58};
    DrawPill(timePill, FadeC(Color{10,12,40,255}, 0.85f), FadeC(COL_GOLD, 0.65f), 1.6f);
    DrawIcon(Icon::Calendar, timePill.x + 40, timePill.y + 29, 18, COL_GOLD);
    DrawTextL(buf, timePill.x + 72, timePill.y + 15, 27, COL_PALE);
    int seasonDone = 0;
    for (int i = 0; i < 5; i++)
        if (g.save.claimed["season_" + std::to_string(year) + "_" + seasonKey +
                           "_" + season[i].id]) seasonDone++;
    snprintf(buf, sizeof buf, "季節進度  %d / 5", seasonDone);
    DrawTextL(buf, sp.x + 540, sp.y + 600, 27, COL_PALE);
    DrawLineEx({sp.x + 540, sp.y + 642}, {sp.x + 820, sp.y + 642}, 5,
               FadeC(WHITE, 0.22f));
    DrawLineEx({sp.x + 540, sp.y + 642},
               {sp.x + 540 + 280 * seasonDone / 5.0f, sp.y + 642}, 5, COL_GOLD);
    // season rewards row (preview): coin / diamond / rune / avatar frame
    Rectangle rewards{sp.x + 40, sp.y + 700, 720, 150};
    DrawGlassPanel(rewards, 0.88f, false);
    DrawTextL("季節獎勵", rewards.x + 28, rewards.y + 34, 30, COL_PALE, true);
    DrawTextSpacedL("SEASON REWARDS", rewards.x + 30, rewards.y + 76, 17,
                    FadeC(COL_CYAN, 0.85f), 3);
    struct Reward { Icon icon; const char* name; const char* amount; };
    const Reward rewardList[4] = {
        {Icon::Coin, "金幣", "× 2,300"}, {Icon::Diamond, "鑽石", "抽寶箱"},
        {Icon::Star, "季節符文", "× 1"}, {Icon::Heart, "限定頭像框", "× 1"},
    };
    for (int i = 0; i < 4; i++) {
        float bx = rewards.x + 190 + i * 132;
        Rectangle box{bx, rewards.y + 18, 116, 114};
        DrawRectangleRec(box, FadeC(Color{16,18,48,255}, 0.92f));
        DrawRectangleLinesEx(box, 1.8f, FadeC(COL_GOLD, 0.75f));
        if (i == 3 && g.artAstraFaceOk) {
            DrawTexturePro(g.artAstraFace,
                           {60, 0, 220, 150}, {box.x + 14, box.y + 10, 88, 60},
                           {0,0}, 0, WHITE);
        } else {
            DrawIcon(rewardList[i].icon, box.x + 58, box.y + 40, 26, COL_GOLD);
        }
        DrawTextC(rewardList[i].name, box.x + 58, box.y + 74, 23, COL_PALE);
        DrawTextC(rewardList[i].amount, box.x + 58, box.y + 98, 20,
                  FadeC(COL_CYAN, 0.9f));
    }
    Rectangle seasonBtn{sp.x + 640, sp.y + 862, 380, 64};
    bool sbH = DrawGoldButtonFace(seasonBtn, g.mouse, false);
    DrawTextC(seasonMode ? "返回每日任務" : "前往季節任務",
              seasonBtn.x + 190, seasonBtn.y + 8, 32, COL_PALE);
    DrawTextSpacedC(seasonMode ? "DAILY MISSIONS" : "VIEW SEASON TASKS",
                    seasonBtn.x + 190, seasonBtn.y + 44, 15,
                    FadeC(COL_GOLD, 0.85f), 3);
    if (sbH && g.click) { g.Go(seasonMode ? Screen::Missions : Screen::Season); return; }
    if (IsKeyPressed(KEY_ESCAPE)) g.Go(Screen::Lobby);
}
void Game::ScrMissions(float dt) { (void)dt; ScrMissionsSeason(*this, false); }
void Game::ScrSeason(float dt) { (void)dt; ScrMissionsSeason(*this, true); }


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
    // Preview 03 measured layout: 模組 title top-left, search pill +
    // icons top-right, tabs row, 4-column card grid (first = 新增模組),
    // bottom bar with real mod folder path.
    DrawBg4(2, bgMods3, tex3Ok[2], 0.0f);
    DrawTextL("模組", 104, 22, 76, COL_PALE, true);
    DrawTextSpacedL("MODS", 112, 104, 25, COL_GOLD, 9);
    int totalSongs = 0;
    for (auto& m : mods) totalSongs += (int)m.songs.size();
    char mb[160];
    snprintf(mb, sizeof mb, "共 %d 個模組 · %d 首歌曲", (int)mods.size(), totalSongs);
    DrawTextL(mb, 112, 142, 27, FadeC(COL_CYAN, 0.92f));
    // search pill (real filter) + top-right icons
    Rectangle search{1190, 34, 430, 58};
    bool searchHover = MouseInRect(mouse, search);
    DrawPill(search, FadeC(Color{10,12,40,255}, 0.88f),
             modFilterEdit ? COL_CYAN : FadeC(COL_GOLD, 0.65f), 1.8f);
    DrawThinRing(search.x + 36, search.y + 29, 13, COL_GOLD, 2.2f);
    DrawLineEx({search.x + 46, search.y + 39}, {search.x + 58, search.y + 51}, 2.6f, COL_GOLD);
    DrawTextL(modFilter.empty() ? "搜尋模組..." : modFilter.c_str(),
              search.x + 72, search.y + 14, 28,
              modFilter.empty() ? FadeC(WHITE, 0.55f) : COL_PALE);
    if (searchHover && click) modFilterEdit = true;
    if (modFilterEdit) {
        int ch;
        while ((ch = GetCharPressed()) != 0) {
            if (ch >= 32 && modFilter.size() < 40) {
                if (ch < 0x80) modFilter += (char)ch;
                else if (ch < 0x800) {
                    modFilter += (char)(0xC0 | (ch >> 6));
                    modFilter += (char)(0x80 | (ch & 0x3F));
                } else {
                    modFilter += (char)(0xE0 | (ch >> 12));
                    modFilter += (char)(0x80 | ((ch >> 6) & 0x3F));
                    modFilter += (char)(0x80 | (ch & 0x3F));
                }
            }
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !modFilter.empty()) {
            size_t cut = modFilter.size() - 1;
            while (cut > 0 && (modFilter[cut] & 0xC0) == 0x80) cut--;
            modFilter = modFilter.substr(0, cut);
        }
        if (IsKeyPressed(KEY_ENTER)) modFilterEdit = false;
    }
    struct TopIcon { Icon icon; int act; };
    const TopIcon tops[3] = {{Icon::Diamond, 0}, {Icon::Gear, 1}, {Icon::Star, 2}};
    for (int i = 0; i < 3; i++) {
        float bx = 1690 + i * 84, by = 63;
        bool h = MouseInCircle(mouse, bx, by, 32);
        DrawCircleV({bx, by}, 32, FadeC(COL_INK, 0.8f));
        DrawThinRing(bx, by, 32, h ? COL_CYAN : FadeC(COL_GOLD, 0.75f), 2.0f);
        if (i == 2 && texOk[5])
            DrawTexturePro(avatar, {0,0,(float)avatar.width,(float)avatar.height},
                           {bx - 28, by - 28, 56, 56}, {0,0}, 0, WHITE);
        else
            DrawIcon(tops[i].icon, bx, by, 18, COL_PALE);
        if (h && click) {
            if (tops[i].act == 0) { pickSel.clear(); pickScroll = 0; Go(Screen::FilePick); return; }
            if (tops[i].act == 1) { settingsReturn = Screen::Mods; Go(Screen::Settings); return; }
            Go(Screen::Account); return;
        }
    }
    // tabs (preview labels; real filter/sort behaviour)
    const char* tabNames[5] = {"全部", "已啟用", "新上架", "熱門", "收藏"};
    float tx = 112;
    for (int i = 0; i < 5; i++) {
        float w = TextW(tabNames[i], 30) + 36;
        bool sel = modTab == i;
        bool hover = MouseInRect(mouse, {tx, 196, w, 48});
        DrawTextC(tabNames[i], tx + w/2, 202, 30,
                  sel ? COL_GOLD : FadeC(WHITE, hover ? 0.95f : 0.72f));
        if (sel) DrawLineEx({tx + 8, 244}, {tx + w - 8, 244}, 3, COL_GOLD);
        if (hover && click) { modTab = i; audio.PlayUi(9); }
        tx += w + 26;
    }
    DrawTextL("排序：", 1560, 202, 27, FadeC(WHITE, 0.8f));
    DrawTextL(modTab == 3 ? "歌曲最多" : modTab == 2 ? "最新加入" : "名稱",
              1640, 202, 27, COL_PALE);
    // filtered / sorted view (indices into mods)
    std::vector<int> view;
    for (int i = 0; i < (int)mods.size(); i++) {
        if (modTab == 1 && mods[i].songs.empty()) continue;
        if (modTab == 4) {
            bool hasLua = false;
            for (auto& s : mods[i].songs) if (s.hasLua) hasLua = true;
            if (!hasLua) continue;
        }
        if (!modFilter.empty() &&
            mods[i].name.find(modFilter) == std::string::npos &&
            mods[i].author.find(modFilter) == std::string::npos) continue;
        view.push_back(i);
    }
    if (modTab == 2) std::reverse(view.begin(), view.end());
    if (modTab == 3) std::sort(view.begin(), view.end(), [&](int a, int b) {
        return mods[a].songs.size() > mods[b].songs.size();
    });
    if (modOpenIdx >= 0) {
        double k = (time - modOpenAt) / 0.9;
        if (k >= 1.0) {
            modSel = modOpenIdx; modSongSel = 0; modOpenIdx = -1;
            Go(Screen::ModSongs);
            return;
        }
    }
    // card grid: cell 0 = 新增模組, then filtered mods (4 per row, 2 rows)
    for (int cell = 0; cell < (int)view.size() + 1 && cell < 8; cell++) {
        float x = 80 + (cell % 4) * 450, y = 268 + (cell / 4) * 362;
        Rectangle r{x, y, 420, 338};
        bool hover = MouseInRect(mouse, r);
        if (cell == 0) {
            DrawRectangleRec(r, FadeC(Color{12,14,42,255}, 0.9f));
            DrawRectangleLinesEx(r, hover ? 3.2f : 2.0f,
                                 hover ? COL_CYAN : FadeC(COL_GOLD, 0.85f));
            DrawRectangleLinesEx({r.x + 7, r.y + 7, r.width - 14, r.height - 14},
                                 1.0f, FadeC(COL_GOLD, 0.3f));
            DrawThinRing(x + 210, y + 112, 54, COL_GOLD, 2.6f);
            DrawTextC("+", x + 210, y + 74, 74, COL_GOLD, true);
            DrawTextC("新增模組", x + 210, y + 196, 46, COL_PALE, true);
            DrawTextC("放入資料夾或 ZIP", x + 210, y + 256, 28, COL_CYAN);
            DrawTextC("自動安裝", x + 210, y + 292, 28, COL_CYAN);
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
        int i = view[cell - 1];
        const ModInfo& m = mods[i];
        bool opening = (i == modOpenIdx);
        float scale = opening ? 1.0f + (float)((time - modOpenAt) / 0.9) * 0.35f : 1.0f;
        Rectangle rr{r.x + r.width/2 - r.width*scale/2, r.y + r.height/2 - r.height*scale/2,
                     r.width*scale, r.height*scale};
        DrawRectangleRec(rr, FadeC(Color{12,14,42,255}, 0.94f));
        DrawRectangleLinesEx(rr, hover || opening ? 3.4f : 1.8f,
                             hover || opening ? COL_GOLD : FadeC(WHITE, 0.4f));
        if (hover || opening)
            DrawThinRing(rr.x + rr.width/2, rr.y + rr.height/2, rr.width * 0.62f,
                         FadeC(COL_GOLD, 0.45f), 3.0f);
        Texture2D icon = ModTexFor(m.iconPath);
        Rectangle ir{rr.x + 6, rr.y + 6, rr.width - 12, 196};
        if (icon.id) {
            float ta = ir.width / ir.height, sa = (float)icon.width / icon.height;
            Rectangle src{0, 0, (float)icon.width, (float)icon.height};
            if (sa > ta) { src.width = icon.height * ta; src.x = (icon.width - src.width) / 2; }
            else { src.height = icon.width / ta; src.y = (icon.height - src.height) / 2; }
            DrawTexturePro(icon, src, ir, {0,0}, 0, WHITE);
        } else {
            DrawRectangleGradientV((int)ir.x, (int)ir.y, (int)ir.width, (int)ir.height,
                                   {40, 28, 86, 255}, {12, 14, 40, 255});
            DrawIcon(Icon::Diamond, ir.x + ir.width/2, ir.y + 98, 52, COL_GOLD);
        }
        DrawRectangleLinesEx(ir, 1.8f, FadeC(COL_GOLD, 0.7f));
        std::string nm = m.name;
        float nameSize = 36;
        while (TextW(nm.c_str(), nameSize, true) > 262 && nm.size() > 4) {
            size_t cut = nm.size() - 1;
            while (cut > 0 && (nm[cut] & 0xC0) == 0x80) cut--;
            nm = nm.substr(0, cut);
        }
        DrawTextL(nm.c_str(), rr.x + 24, rr.y + 214, nameSize, COL_PALE, true);
        // 已啟用 badge (preview)
        bool enabled = !m.songs.empty();
        Rectangle badge{rr.x + rr.width - 118, rr.y + 216, 98, 38};
        DrawPill(badge, FadeC(Color{10,12,40,255}, 0.9f),
                 FadeC(enabled ? COL_GOLD : WHITE, enabled ? 0.85f : 0.35f), 1.6f);
        DrawTextC(enabled ? "已啟用" : "無歌曲", badge.x + 49, badge.y + 6, 24,
                  enabled ? COL_GOLD : FadeC(WHITE, 0.6f));
        std::string desc = m.desc.empty() ? "（沒有說明）" : m.desc;
        while (TextW(desc.c_str(), 25) > 372 && desc.size() > 4) {
            size_t cut = desc.size() - 1;
            while (cut > 0 && (desc[cut] & 0xC0) == 0x80) cut--;
            desc = desc.substr(0, cut);
        }
        DrawTextL(desc.c_str(), rr.x + 24, rr.y + 262, 25, FadeC(WHITE, 0.88f));
        char buf[160];
        snprintf(buf, sizeof buf, "作者 %s", m.author.c_str());
        DrawTextL(buf, rr.x + 24, rr.y + 300, 25, COL_CYAN);
        snprintf(buf, sizeof buf, "%d 首", (int)m.songs.size());
        DrawTextL(buf, rr.x + rr.width - 24 - TextW(buf, 25), rr.y + 300, 25,
                  FadeC(WHITE, 0.85f));
        if (hover && click && modOpenIdx < 0) {
            if (m.songs.empty()) {
                modalMsg = "這個模組沒有歌曲（需要 mod/音樂名稱/song.json）";
                modalUntil = time + 5.0;
                audio.PlayUi(3);
            } else {
                modOpenIdx = i; modOpenAt = time;
                audio.PlayUi(1);
                SpawnParticles({r.x + r.width/2, r.y + r.height/2}, 46, COL_GOLD, 320);
            }
        }
        if (opening) {
            float k = (float)((time - modOpenAt) / 0.9);
            float cx = r.x + r.width/2, cy = r.y + r.height/2;
            float radius = 60 + k * k * 1500;
            DrawRing({cx, cy}, radius - 26, radius, 0, 360, 96, FadeC(COL_GOLD, 0.95f * (1 - k * 0.4f)));
            DrawRing({cx, cy}, radius * 0.82f - 10, radius * 0.82f, 0, 360, 96,
                     FadeC(Color{255, 220, 130, 255}, 0.6f * (1 - k)));
            DrawCircleV({cx, cy}, radius * 0.5f, FadeC(COL_GOLD, 0.10f * (1 - k)));
        }
    }
    // faint empty slots fill the grid (no fake mods, preview density)
    for (int cell = (int)view.size() + 1; cell < 8; cell++) {
        float x = 80 + (cell % 4) * 450, y = 268 + (cell / 4) * 362;
        Rectangle r{x, y, 420, 338};
        DrawRectangleRec(r, FadeC(Color{10,12,38,255}, 0.55f));
        DrawRectangleLinesEx(r, 1.4f, FadeC(COL_GOLD, 0.28f));
        DrawIcon(Icon::Star, x + 210, y + 140, 34, FadeC(COL_GOLD, 0.4f));
        DrawTextC("空位", x + 210, y + 200, 30, FadeC(WHITE, 0.45f));
        DrawTextC("新增模組後會出現在這裡", x + 210, y + 242, 24,
                  FadeC(WHITE, 0.38f));
    }
    if (view.empty() && mods.empty()) {
        DrawTextC("尚未安裝任何模組 — 按「新增模組」或把 ZIP 拖進視窗",
                  1150, 560, 34, FadeC(WHITE, 0.85f));
        DrawTextC("模組做法請看遊戲資料夾裡的 MODDING.md（超簡單）",
                  1150, 612, 27, FadeC(COL_CYAN, 0.85f));
    } else if (view.empty()) {
        DrawTextC("沒有符合的模組（換個分頁或清除搜尋）", 1150, 560, 34,
                  FadeC(WHITE, 0.85f));
    }
    // bottom bar: real folder, drag hint, refresh
    DrawLineEx({0, 1006}, {VW, 1006}, 1.2f, FadeC(COL_GOLD, 0.35f));
    DrawIcon(Icon::Book, 72, 1042, 18, COL_GOLD);
    std::string folder = "資料夾：" + ModsRootUser();
    while (TextW(folder.c_str(), 24) > 760 && folder.size() > 8) {
        size_t cut = folder.size() - 1;
        while (cut > 0 && (folder[cut] & 0xC0) == 0x80) cut--;
        folder = folder.substr(0, cut);
    }
    DrawTextL(folder.c_str(), 104, 1028, 24, FadeC(WHITE, 0.85f));
    DrawTextC("拖放 ZIP 檔案至此亦可快速安裝", VW/2 + 60, 1028, 26,
              FadeC(WHITE, 0.88f));
    Rectangle refresh{1560, 1018, 200, 50};
    bool refH = DrawGoldButtonFace(refresh, mouse, false);
    DrawTextC("重新整理", refresh.x + 100, refresh.y + 11, 27, COL_PALE);
    if (refH && click) { RefreshMods(); ShowToast("模組列表已重新整理"); audio.PlayUi(9); }
    DrawTextL("ESC 返回", 1790, 1030, 25, FadeC(WHITE, 0.8f));
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (modFilterEdit) { modFilterEdit = false; modFilter.clear(); }
        else Go(Screen::Lobby);
    }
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
    if (mod.songs.empty()) { Go(Screen::Mods); return; }
    if (modSongSel >= (int)mod.songs.size()) modSongSel = 0;
    const ModSong& sel = mod.songs[modSongSel];
    // Preview 04 measured layout: big picture left (song name baked into
    // its lower-left), golden arc, info panel center, arc song list right
    // with enlarged selected row, 開始遊戲 pill bottom-right.
    DrawBg4(3, bgSong, texOk[3], 0.0f);
    Rectangle pic{0, 0, 1015, 1080};
    Texture2D tex = ModTexFor(sel.picturePath);
    bool hasPic = tex.id != 0;
    if (hasPic) {
        float targetAspect = pic.width / pic.height;
        float srcAspect = (float)tex.width / tex.height;
        Rectangle src{0, 0, (float)tex.width, (float)tex.height};
        if (srcAspect > targetAspect) {
            src.width = tex.height * targetAspect;
            src.x = 0;
        } else {
            src.height = tex.width / targetAspect;
            src.y = tex.height - src.height;
        }
        DrawTexturePro(tex, src, pic, {0,0}, 0, WHITE);
    } else if (artModLeftOk) {
        DrawTexturePro(artModLeft, {0, 0, (float)artModLeft.width, (float)artModLeft.height},
                       pic, {0,0}, 0, WHITE);
    } else {
        DrawRectangleGradientV(0, 0, (int)pic.width, (int)pic.height,
                               {34, 24, 72, 255}, {10, 12, 34, 255});
        DrawIcon(Icon::Music, pic.width/2, 380, 80, COL_GOLD);
    }
    if (!hasPic) {
        // fallback art: song name big at lower-left, preview style
        DrawRectangleGradientV(0, 760, (int)pic.width, 320,
                               FadeC(BLACK, 0), FadeC(BLACK, 0.8f));
        float nameSize = 88;
        while (TextW(sel.name.c_str(), nameSize, true) > 880 && nameSize > 40)
            nameSize -= 6;
        DrawTextL(sel.name.c_str(), 70, 880, nameSize, COL_PALE, true);
        DrawTextSpacedL(mod.name.c_str(), 74, 982, 34, FadeC(WHITE, 0.92f), 6, true);
        DrawTextL("MOD · SONG SELECT", 74, 1030, 22, FadeC(COL_GOLD, 0.9f));
    }
    // back link top-left
    bool backH = MouseInRect(mouse, {24, 22, 180, 52});
    DrawIcon(Icon::Back, 52, 48, 18, backH ? COL_CYAN : COL_GOLD);
    DrawTextL("返回", 84, 32, 30, backH ? COL_CYAN : COL_PALE);
    if (backH && click) { Go(Screen::Mods); return; }
    // golden arc separating picture and menu
    DrawRing({2050, 540}, 1036, 1042, 118, 242, 72, FadeC(COL_GOLD, 0.75f));
    DrawRing({2050, 540}, 980, 983, 118, 242, 72, FadeC(COL_CYAN, 0.3f));
    float wheel = GetMouseWheelMove();
    if (wheel < 0) modSongSel = (modSongSel + 1) % (int)mod.songs.size();
    if (wheel > 0) modSongSel = (modSongSel + (int)mod.songs.size() - 1) % (int)mod.songs.size();
    if (IsKeyPressed(KEY_DOWN)) { modSongSel = (modSongSel + 1) % (int)mod.songs.size(); audio.PlayUi(0); }
    if (IsKeyPressed(KEY_UP)) {
        modSongSel = (modSongSel + (int)mod.songs.size() - 1) % (int)mod.songs.size();
        audio.PlayUi(0);
    }
    // arc song list (selected enlarged, preview)
    for (int i = 0; i < (int)mod.songs.size(); i++) {
        int rel = i - modSongSel;
        if (rel < -2 || rel > 2) continue;
        bool isSel = rel == 0;
        float y = 430 + rel * 152;
        float x = 1362 + fabsf((float)rel) * 46;
        float w = 510 - fabsf((float)rel) * 30;
        float h = isSel ? 168 : 128;
        Rectangle r{x, y - h/2, w, h};
        bool hover = MouseInRect(mouse, r);
        if (isSel) {
            DrawRectangleRec(r, FadeC(Color{16,18,48,255}, 0.92f));
            DrawRectangleLinesEx(r, 3.0f, COL_GOLD);
            DrawRectangleLinesEx({r.x + 6, r.y + 6, r.width - 12, r.height - 12},
                                 1.0f, FadeC(COL_GOLD, 0.4f));
        } else if (hover) {
            DrawRectangleRec(r, FadeC(Color{16,18,48,255}, 0.72f));
            DrawRectangleLinesEx(r, 1.6f, FadeC(COL_GOLD, 0.55f));
        }
        // cover thumb
        Texture2D thumb = ModTexFor(mod.songs[i].picturePath);
        float ts = isSel ? 148 : 108;
        Rectangle tr{r.x + 12, y - ts/2, ts, ts};
        if (thumb.id) {
            float sa = (float)thumb.width / thumb.height;
            Rectangle src{0, 0, (float)thumb.width, (float)thumb.height};
            if (sa > 1) { src.width = thumb.height; src.x = (thumb.width - src.width) / 2; }
            else { src.height = thumb.width; src.y = (thumb.height - src.height) / 2; }
            DrawTexturePro(thumb, src, tr, {0,0}, 0,
                           isSel ? WHITE : Color{190, 195, 215, 255});
        } else if (artModLeftOk) {
            DrawTexturePro(artModLeft, {120, 120, 700, 700}, tr, {0,0}, 0,
                           isSel ? WHITE : Color{190, 195, 215, 255});
        } else {
            DrawRectangleRec(tr, FadeC(COL_INK, 0.9f));
            DrawIcon(Icon::Note, tr.x + ts/2, y, 30, COL_GOLD);
        }
        DrawRectangleLinesEx(tr, isSel ? 2.4f : 1.4f,
                             FadeC(COL_GOLD, isSel ? 0.95f : 0.5f));
        float textX = tr.x + ts + 26;
        DrawTextL(mod.songs[i].name.c_str(), textX, y - (isSel ? 62 : 50),
                  isSel ? 54 : 38, COL_PALE, isSel);
        DrawTextL(mod.songs[i].author.c_str(), textX, y + (isSel ? 2 : -2),
                  isSel ? 28 : 25, FadeC(WHITE, 0.85f));
        char buf[96];
        snprintf(buf, sizeof buf, "難度  %s", mod.songs[i].difficulty.c_str());
        DrawTextL(buf, textX, y + (isSel ? 38 : 30), isSel ? 27 : 24,
                  FadeC(COL_CYAN, 0.92f));
        double d = ModSongDuration(*this, mod.songs[i]);
        snprintf(buf, sizeof buf, "%d:%02d", (int)d / 60, (int)d % 60);
        DrawTextL(buf, r.x + r.width - TextW(buf, 28) - 22, y + (isSel ? 34 : 26),
                  28, FadeC(WHITE, 0.9f));
        if (hover && click) {
            if (isSel) { StartModLoading(); return; }
            modSongSel = i; audio.PlayUi(9);
        }
    }
    // info panel center (preview): name + author/BPM/Lua/difficulty/time
    double dur = ModSongDuration(*this, sel);
    Rectangle info{1006, 492, 330, 528};
    DrawGlassPanel(info, 0.92f);
    float infoNameSize = 46;
    while (TextW(sel.name.c_str(), infoNameSize, true) > 270 && infoNameSize > 28)
        infoNameSize -= 4;
    DrawTextL(sel.name.c_str(), info.x + 30, info.y + 24, infoNameSize, COL_PALE, true);
    DrawTextSpacedL(mod.name.c_str(), info.x + 32, info.y + 84, 22,
                    FadeC(COL_GOLD, 0.9f), 4);
    struct InfoRow { Icon icon; const char* label; std::string value; };
    char bpmBuf[32], durBuf[32];
    snprintf(bpmBuf, sizeof bpmBuf, "%.0f", sel.bpm);
    snprintf(durBuf, sizeof durBuf, "%d:%02d", (int)dur / 60, (int)dur % 60);
    InfoRow infoRows[5] = {
        {Icon::Star, "製作人", sel.author},
        {Icon::Music, "BPM", bpmBuf},
        {Icon::Diamond, "Lua 螢幕動畫", sel.hasLua ? "有" : "無"},
        {Icon::Trophy, "難度", sel.difficulty},
        {Icon::Calendar, "時長", durBuf},
    };
    float iy = info.y + 132;
    for (auto& row : infoRows) {
        DrawLineEx({info.x + 30, iy - 12}, {info.x + info.width - 30, iy - 12},
                   1.0f, FadeC(WHITE, 0.16f));
        DrawIcon(row.icon, info.x + 52, iy + 26, 20, COL_GOLD);
        DrawTextL(row.label, info.x + 92, iy, 25, FadeC(WHITE, 0.85f));
        DrawTextL(row.value.c_str(), info.x + 92, iy + 32, 30, COL_PALE);
        iy += 80;
    }
    if (!mod.warning.empty())
        DrawTextL(("提醒：" + mod.warning).c_str(), info.x + 30, info.y + info.height - 42,
                  22, Color{240, 190, 120, 255});
    // start pill bottom-right (preview)
    Rectangle start{1396, 918, 466, 86};
    bool startH = MouseInRect(mouse, start);
    DrawPill(start, FadeC(startH ? Color{70, 56, 30, 255} : Color{14,16,42,255}, 0.94f),
             startH ? COL_CYAN : COL_GOLD, 2.4f);
    DrawThinRing(start.x + 52, start.y + 43, 30, COL_GOLD, 2.2f);
    DrawIcon(Icon::Play, start.x + 54, start.y + 43, 17, COL_PALE);
    DrawTextC("開始遊戲", start.x + 256, start.y + 20, 44, COL_PALE, true);
    DrawIcon(Icon::Back, start.x + start.width - 44, start.y + 43, 16, COL_GOLD);
    if (startH && click) { StartModLoading(); return; }
    DrawTextL("↑↓ 選擇 · Enter 開始 · ESC 返回", 1396, VH - 52, 25,
              FadeC(WHITE, 0.85f));
    if (IsKeyPressed(KEY_ENTER)) { StartModLoading(); return; }
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Mods);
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
    // Preview 09 layout for mod loading: ASTRA + earth art, song title
    // left-center, gold loading bar along the bottom, 點擊開始遊戲.
    DrawBg4(8, bgTitle, texOk[0], 0.12f);
    double t = time - (irisAt + 0.75);
    float tx = 610;
    DrawTextSpacedC("NOW LOADING", tx, 252, 26, FadeC(COL_GOLD, 0.95f), 8);
    DrawGoldRule(tx, 302, 300);
    float nameSize = 104;
    while (TextW(playTitle.c_str(), nameSize, true) > 860 && nameSize > 44)
        nameSize -= 8;
    DrawTextC(playTitle.c_str(), tx, 336, nameSize, COL_PALE, true);
    char buf[192];
    snprintf(buf, sizeof buf, "%d 個音符 · BPM %.0f%s", (int)notes.size(), playBpm,
             playLuaPath.empty() ? "" : " · Lua 動畫：有");
    DrawTextC(buf, tx, 478, 32, FadeC(COL_CYAN, 0.95f));
    const char* steps[] = {"載入譜面……", "載入音樂……", "載入 Lua 動畫……", "載入完成！"};
    int step = (int)fminf(3, t / 0.45);
    float prog = fminf(1.0f, (float)t / 1.8f);
    if (t > 1.9) {
        float blink = 0.6f + 0.4f * sinf((float)time * 2.6f);
        DrawLineEx({tx - 360, 640}, {tx - 220, 640}, 1.6f, FadeC(COL_GOLD, blink));
        DrawLineEx({tx + 220, 640}, {tx + 360, 640}, 1.6f, FadeC(COL_GOLD, blink));
        DrawTextC("點擊開始遊戲", tx, 610, 54,
                  FadeC(Color{255, 232, 180, 255}, blink), true);
        DrawTextSpacedC("CLICK TO START", tx, 680, 22,
                        FadeC(WHITE, 0.8f * blink), 6);
        if (click || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            if (!playLuaPath.empty()) {
                if (!lua.Load(playLuaPath))
                    ShowToast("Lua 載入失敗，錯誤會顯示在畫面下方");
            } else lua.Close();
            countdown = 0.05;
            playClock = -0.05;
            Go(Screen::Play);
            return;
        }
    } else {
        DrawTextC(steps[step], tx, 612, 38, FadeC(COL_PALE, 0.92f));
    }
    // bottom gold loading bar (preview)
    DrawLineEx({300, 1002}, {1620, 1002}, 2, FadeC(WHITE, 0.3f));
    DrawLineEx({300, 1002}, {300 + 1320 * prog, 1002}, 3.6f, COL_GOLD);
    DrawIcon(Icon::Star, 300 + 1320 * prog, 1002, 14, COL_GOLD);
    DrawTextC(steps[step], VW/2, 1018, 27, COL_PALE);
    DrawTextSpacedC("LOADING", VW/2, 1050, 17, FadeC(COL_GOLD, 0.85f), 5);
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
    // Preview 02 measured layout: 設定 title top-left, category rail
    // x28 w400, glass panel x470 y150 w1080 h790, ASTRA at right edge,
    // 套用 (gold) / 返回 (dark) blades under the panel.
    DrawBg4(1, bgSettings3, tex3Ok[1], 0.0f);
    bool en = save.language == 1;
    DrawTextL(en ? "SETTINGS" : "設定", 104, 24, 84, COL_PALE, true);
    DrawTextSpacedL("SETTINGS", 112, 116, 25, COL_GOLD, 9);
    DrawGoldRule(210, 158, 110, 0.7f);
    struct Cat { const char* zh; const char* en; Icon icon; };
    static const Cat cats[6] = {{"畫面","GRAPHICS",Icon::Earth},{"音訊","AUDIO",Icon::Note},
        {"遊玩","GAMEPLAY",Icon::Music},{"操作","CONTROLS",Icon::Star},
        {"系統","SYSTEM",Icon::Gear},{"存檔","DATA",Icon::Book}};
    int activeCat = settingsScroll < 5 ? 0 : settingsScroll < 11 ? 1
                  : settingsScroll < 16 ? 2 : settingsScroll < 26 ? 3 : 5;
    for (int i = 0; i < 6; i++) {
        Rectangle r{28, 196.0f + i * 132, 400, 118};
        bool sel = i == activeCat;
        bool hover = MouseInRect(mouse, r);
        if (sel) {
            DrawRectangleGradientH((int)r.x, (int)r.y, (int)r.width, (int)r.height,
                                   FadeC(Color{120, 92, 52, 255}, 0.88f),
                                   FadeC(Color{30, 26, 62, 255}, 0.88f));
            DrawRectangleRec({r.x, r.y, 6, r.height}, COL_GOLD);
        } else {
            DrawRectangleRec(r, FadeC(Color{12, 14, 42, 255}, hover ? 0.9f : 0.8f));
        }
        DrawRectangleLinesEx(r, sel ? 2.6f : 1.4f,
                             sel ? COL_GOLD : FadeC(WHITE, 0.3f));
        DrawIcon(cats[i].icon, r.x + 66, r.y + 59, 30, sel ? COL_PALE : COL_GOLD);
        DrawTextL(cats[i].zh, r.x + 126, r.y + 24, 40, COL_PALE);
        DrawTextSpacedL(cats[i].en, r.x + 128, r.y + 76, 20,
                        FadeC(COL_CYAN, 0.9f), 3);
        if (sel) DrawIcon(Icon::Star, r.x + r.width - 36, r.y + 59, 14, COL_GOLD);
        if (hover && click) {
            static const int jumps[6] = {0, 5, 11, 16, 14, 26};
            settingsScroll = jumps[i]; audio.PlayUi(9);
        }
    }
    Rectangle panel{470, 150, 1080, 790};
    DrawGlassPanel(panel, 0.94f);
    static const char* resNames[4] = {"1280 × 720", "1920 × 1080", "2560 × 1440", "3840 × 2160"};
    const char* qNames[4] = {en?"LOW":"低", en?"MEDIUM":"中", en?"HIGH":"高", en?"ULTRA":"極高"};
    struct Row { const char* label; const char* sub; std::string value; int id;
                 bool slider; float frac; };
    char buf[96];
    std::vector<Row> rows;
    auto pct = [&](float v) { snprintf(buf, sizeof buf, "%.0f", v * 100); return std::string(buf); };
    rows.push_back({en?"Resolution":"解析度", "RESOLUTION", resNames[save.resolutionIndex], 0, false, 0});
    rows.push_back({en?"Fullscreen":"全螢幕", "FULL SCREEN", save.fullscreen ? (en?"ON":"開") : (en?"OFF":"關"), 1, false, 0});
    snprintf(buf, sizeof buf, "%d", save.fpsCap);
    rows.push_back({en?"Frame rate":"FPS", "FRAME RATE", buf, 2, false, 0});
    rows.push_back({en?"Quality":"畫質", "QUALITY", qNames[save.quality], 3, false, 0});
    rows.push_back({en?"VSync":"垂直同步", "VSYNC", save.vsync ? (en?"ON":"開") : (en?"OFF":"關"), 4, false, 0});
    rows.push_back({en?"Master volume":"主音量", "MASTER VOLUME", pct(save.volMaster), 5, true, save.volMaster});
    rows.push_back({en?"BGM volume":"背景音樂", "BGM VOLUME", pct(save.volBgm), 6, true, save.volBgm});
    rows.push_back({en?"Song volume":"遊戲歌曲", "SONG VOLUME", pct(save.volSong), 7, true, save.volSong});
    rows.push_back({en?"UI sound":"介面音效", "UI SOUND", pct(save.volUi), 8, true, save.volUi});
    rows.push_back({en?"Judge sound":"判定音效", "JUDGE SOUND", pct(save.volJudge), 9, true, save.volJudge});
    rows.push_back({en?"Voice volume":"語音音量", "VOICE VOLUME", pct(save.volVoice), 10, true, save.volVoice});
    snprintf(buf, sizeof buf, "%+d ms", save.judgeOffsetMs);
    rows.push_back({en?"Judge offset":"判定偏移", "JUDGEMENT OFFSET", buf, 11, false, 0});
    snprintf(buf, sizeof buf, "%.1f", save.noteSpeed);
    rows.push_back({en?"Note speed":"音符速度", "NOTE SPEED", buf, 12, true, (save.noteSpeed - 3) / 7});
    snprintf(buf, sizeof buf, "%.2f", save.mouseSens);
    rows.push_back({en?"Mouse sensitivity":"滑鼠靈敏度", "MOUSE SENSITIVITY", buf, 13, true, (save.mouseSens - 0.4f) / 1.6f});
    snprintf(buf, sizeof buf, "%.0f%%", save.uiScale * 100);
    rows.push_back({en?"UI scale":"介面縮放", "UI SCALE", buf, 14, true, (save.uiScale - 0.8f) / 0.5f});
    rows.push_back({en?"Language":"語言", "LANGUAGE", en ? "English" : "繁體中文", 15, false, 0});
    const char* dirNames[10] = {"上", "右上", "右", "右下", "下", "左下", "左", "左上", "SKY", "暫停"};
    for (int i = 0; i < 10; i++) {
        static std::string labels[10];
        labels[i] = std::string(en ? "Key " : "鍵位 · ") + dirNames[i];
        rows.push_back({labels[i].c_str(), "KEY BINDING",
                        keyCapture == i ? (en ? "press a key…" : "請按一個鍵…") : KeyName(save.keys[i]),
                        100 + i, false, 0});
    }
    rows.push_back({en?"Save: backup now":"存檔管理 · 立即備份", "DATA", en?"BACKUP":"備份", 200, false, 0});
    rows.push_back({en?"Save: restore backup":"存檔管理 · 還原備份", "DATA", en?"RESTORE":"還原", 201, false, 0});
    rows.push_back({en?"Save: open folder":"存檔管理 · 開啟資料夾", "DATA", en?"OPEN":"開啟", 202, false, 0});
    rows.push_back({en?"Save: reset all":"存檔管理 · 重置存檔", "DATA", en?"RESET":"重置", 203, false, 0});

    float wheel = GetMouseWheelMove();
    if (wheel < 0) settingsScroll++;
    if (wheel > 0) settingsScroll--;
    const int visible = 8;
    const float rowH = 92;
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
    auto stepValue = [&](int id, int d) {
        audio.PlayUi(9);
        switch (id) {
            case 0: ApplyDisplayChange((save.resolutionIndex + d + 4) % 4, save.fullscreen); break;
            case 1: ApplyDisplayChange(save.resolutionIndex, !save.fullscreen); break;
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
    };
    static double resetArmUntil = 0;
    float y = panel.y + 36;
    for (int idx = settingsScroll; idx < (int)rows.size() && idx < settingsScroll + visible; idx++) {
        Row& row = rows[idx];
        DrawTextL(row.label, panel.x + 56, y, 36, COL_PALE);
        DrawTextSpacedL(row.sub, panel.x + 58, y + 46, 19, FadeC(COL_CYAN, 0.75f), 3);
        if (idx > settingsScroll)
            DrawLineEx({panel.x + 56, y - 14}, {panel.x + panel.width - 56, y - 14},
                       1.0f, FadeC(WHITE, 0.14f));
        float ctrlX = panel.x + 560, ctrlW = 420;
        bool isKey = row.id >= 100 && row.id < 200;
        bool isSave = row.id >= 200;
        if (row.slider) {
            float sx = ctrlX, sw = 330;
            DrawLineEx({sx, y + 34}, {sx + sw, y + 34}, 4, FadeC(WHITE, 0.28f));
            DrawLineEx({sx, y + 34}, {sx + sw * row.frac, y + 34}, 4.5f, COL_GOLD);
            DrawCircleV({sx + sw * row.frac, y + 34}, 17, FadeC(COL_INK, 0.95f));
            DrawThinRing(sx + sw * row.frac, y + 34, 17, COL_GOLD, 2.4f);
            DrawIcon(Icon::Star, sx + sw * row.frac, y + 34, 10, COL_GOLD);
            DrawTextL(row.value.c_str(), sx + sw + 34, y + 14, 34, COL_PALE);
            if (clickDown && MouseInRect(mouse, {sx - 14, y, sw + 28, 70})) {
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
                    case 14: save.uiScale = 0.8f + f * 0.5f; break;
                }
                applyAudio();
            }
            if (click && MouseInRect(mouse, {sx - 14, y, sw + 28, 70})) audio.PlayUi(0);
        } else if (row.id == 1 || row.id == 4) {
            // toggle pill 開 / 關 (preview)
            bool on = row.id == 1 ? save.fullscreen : save.vsync;
            Rectangle pill{ctrlX + 40, y + 6, 380, 58};
            DrawPill(pill, FadeC(Color{10,12,40,255}, 0.92f), FadeC(COL_GOLD, 0.7f), 1.8f);
            Rectangle half{on ? pill.x + 4 : pill.x + pill.width/2,
                           pill.y + 4, pill.width/2 - 4, pill.height - 8};
            DrawPill(half, Color{232, 201, 138, 255}, Color{255, 236, 190, 255}, 1.6f);
            DrawTextC(en ? "ON" : "開", pill.x + pill.width/4, pill.y + 13, 32,
                      on ? COL_INK : FadeC(WHITE, 0.75f));
            DrawTextC(en ? "OFF" : "關", pill.x + pill.width*3/4, pill.y + 13, 32,
                      on ? FadeC(WHITE, 0.75f) : COL_INK);
            if (MouseInRect(mouse, pill) && click) stepValue(row.id, 1);
        } else if (row.id == 3) {
            // segmented quality 低 / 中 / 高 / 極高 (preview)
            Rectangle pill{ctrlX + 10, y + 6, 440, 58};
            DrawPill(pill, FadeC(Color{10,12,40,255}, 0.92f), FadeC(COL_GOLD, 0.7f), 1.8f);
            for (int q = 0; q < 4; q++) {
                Rectangle seg{pill.x + 4 + q * (pill.width - 8) / 4, pill.y + 4,
                              (pill.width - 8) / 4, pill.height - 8};
                if (q == save.quality)
                    DrawPill(seg, Color{232, 201, 138, 255},
                             Color{255, 236, 190, 255}, 1.6f);
                DrawTextC(qNames[q], seg.x + seg.width/2, seg.y + 9, 30,
                          q == save.quality ? COL_INK : FadeC(WHITE, 0.8f));
                if (MouseInRect(mouse, seg) && click) {
                    save.quality = q; audio.PlayUi(9); applyAudio();
                }
            }
        } else {
            // value pill with < > steppers (preview), or action button
            Rectangle pill{ctrlX + 40, y + 6, 380, 58};
            bool vHover = MouseInRect(mouse, pill);
            DrawPill(pill, FadeC(vHover && (isKey || isSave)
                                     ? Color{52, 44, 96, 255} : Color{10,12,40,255}, 0.92f),
                     keyCapture == row.id - 100 ? COL_CYAN : FadeC(COL_GOLD, 0.7f), 1.8f);
            DrawTextC(row.value.c_str(), pill.x + pill.width/2, pill.y + 12, 33,
                      keyCapture == row.id - 100 ? COL_CYAN : COL_PALE);
            if (row.id == 2)
                DrawTextL("Hz", pill.x + pill.width + 22, pill.y + 14, 30,
                          FadeC(WHITE, 0.85f));
            if (!isKey && !isSave) {
                for (int b = 0; b < 2; b++) {
                    float bx = b == 0 ? ctrlX - 6 : ctrlX + ctrlW + 6;
                    bool hover = MouseInCircle(mouse, bx + 20, y + 35, 26);
                    DrawTextC(b == 0 ? "<" : ">", bx + 20, y + 16, 40,
                              hover ? COL_CYAN : COL_GOLD, true);
                    if (hover && click) stepValue(row.id, b == 0 ? -1 : 1);
                }
            }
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
        y += rowH;
    }
    // scroll indicator
    float trackY = panel.y + 40, trackH = visible * rowH - 20;
    DrawLineEx({panel.x + panel.width - 34, trackY},
               {panel.x + panel.width - 34, trackY + trackH}, 3, FadeC(WHITE, 0.22f));
    float thumbH = trackH * visible / (float)rows.size();
    float thumbY = trackY + (trackH - thumbH) * (maxScroll ? (float)settingsScroll / maxScroll : 0);
    DrawLineEx({panel.x + panel.width - 34, thumbY},
               {panel.x + panel.width - 34, thumbY + thumbH}, 5, COL_GOLD);
    // 套用 / 返回 blades under panel (preview)
    Rectangle apply{690, 962, 320, 76}, back{1042, 962, 320, 76};
    bool applyH = DrawGoldButtonFace(apply, mouse, true);
    DrawIcon(Icon::Star, apply.x + 56, apply.y + 38, 18, COL_INK);
    DrawTextC(en ? "APPLY" : "套用", apply.x + 178, apply.y + 10, 36, COL_INK);
    DrawTextSpacedC("APPLY", apply.x + 178, apply.y + 50, 16, FadeC(COL_INK, 0.75f), 4);
    bool backH = DrawGoldButtonFace(back, mouse, false);
    DrawIcon(Icon::Back, back.x + 56, back.y + 38, 18, COL_GOLD);
    DrawTextC(en ? "BACK" : "返回", back.x + 178, back.y + 10, 36, COL_PALE);
    DrawTextSpacedC("BACK", back.x + 178, back.y + 50, 16, FadeC(COL_GOLD, 0.85f), 4);
    if (applyH && click) {
        SaveGame(save);
        ShowToast(en ? "Settings saved" : "設定已儲存");
        audio.PlayUi(8);
    }
    if ((backH && click) || (IsKeyPressed(KEY_ESCAPE) && keyCapture < 0)) {
        SaveGame(save);
        ShowToast(en ? "Settings saved" : "設定已儲存");
        audio.PlayUi(2);
        Go(settingsReturn);
    }
}
