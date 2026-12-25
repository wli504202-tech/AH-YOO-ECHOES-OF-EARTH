#include "game.h"
#include "ui.h"
#include "json.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
namespace fs = std::filesystem;
static const float VW = 1920, VH = 1080;

static bool Btn3(Game& g, Rectangle r, const char* label, bool primary = false,
                 float fontSize = 30) {
    bool hover = MouseInRect(g.mouse, r);
    DrawBlade(r, FadeC(primary || hover ? Color{90,160,210,255} : COL_INK,
                       primary ? (hover ? 0.66f : 0.5f) : (hover ? 0.55f : 0.85f)),
              hover ? COL_CYAN : COL_GOLD, 18);
    DrawTextC(label, r.x + r.width/2, r.y + r.height/2 - fontSize/2 - 2, fontSize, COL_PALE);
    if (hover && g.click) { g.audio.PlayUi(primary ? 1 : 9); return true; }
    return false;
}
static void CurrencyBar(Game& g, float x, float y) {
    char buf[64];
    DrawBlade({x, y, 250, 56}, FadeC(COL_INK, 0.82f), FadeC(COL_GOLD, 0.8f), 20);
    DrawIcon(Icon::Coin, x + 40, y + 28, 18, COL_GOLD);
    snprintf(buf, sizeof buf, "%ld", g.save.currency);
    DrawTextL(buf, x + 72, y + 12, 30, COL_PALE);
    DrawBlade({x + 268, y, 220, 56}, FadeC(COL_INK, 0.82f), FadeC(COL_CYAN, 0.8f), 20);
    DrawIcon(Icon::Diamond, x + 306, y + 28, 17, COL_CYAN);
    snprintf(buf, sizeof buf, "%ld", g.save.diamonds);
    DrawTextL(buf, x + 338, y + 12, 30, COL_PALE);
}

// ---------------- display change confirmation ----------------
void Game::ApplyDisplayChange(int newRes, bool newFullscreen) {
    static const int resXY[4][2] = {{1280,720},{1920,1080},{2560,1440},{3840,2160}};
    prevResIndex = save.resolutionIndex;
    prevFullscreen = save.fullscreen;
    save.resolutionIndex = newRes;
    if (newFullscreen != save.fullscreen) {
        save.fullscreen = newFullscreen;
        if (!shotMode) ToggleFullscreen();
    }
    if (!save.fullscreen && !shotMode) {
        int mon = GetCurrentMonitor();
        int mw = GetMonitorWidth(mon), mh = GetMonitorHeight(mon);
        int w = resXY[newRes][0], h = resXY[newRes][1];
        if (mw > 0 && (w > mw || h > mh)) {  // never exceed the real screen
            float k = fminf((float)mw / w, (float)mh / h) * 0.98f;
            w = (int)(w * k); h = (int)(h * k);
        }
        SetWindowSize(w, h);
        if (mw > 0) SetWindowPosition((mw - w) / 2, (mh - h) / 2);
    }
    displayConfirm = true;
    displayConfirmUntil = time + 10.0;
}
void Game::RevertDisplay() {
    static const int resXY[4][2] = {{1280,720},{1920,1080},{2560,1440},{3840,2160}};
    save.resolutionIndex = prevResIndex;
    if (save.fullscreen != prevFullscreen) {
        save.fullscreen = prevFullscreen;
        if (!shotMode) ToggleFullscreen();
    }
    if (!save.fullscreen && !shotMode) {
        int mon = GetCurrentMonitor();
        int mw = GetMonitorWidth(mon), mh = GetMonitorHeight(mon);
        int w = resXY[prevResIndex][0], h = resXY[prevResIndex][1];
        if (mw > 0 && (w > mw || h > mh)) {
            float k = fminf((float)mw / w, (float)mh / h) * 0.98f;
            w = (int)(w * k); h = (int)(h * k);
        }
        SetWindowSize(w, h);
        if (mw > 0) SetWindowPosition((mw - w) / 2, (mh - h) / 2);
    }
    displayConfirm = false;
    SaveGame(save);
    ShowToast("已回復原本的顯示設定");
}
void Game::DrawDisplayConfirm() {
    if (!displayConfirm) return;
    double remain = displayConfirmUntil - time;
    if (remain <= 0) { RevertDisplay(); return; }
    DrawRectangle(0, 0, (int)VW, (int)VH, FadeC(BLACK, 0.55f));
    Rectangle r{VW/2 - 420, VH/2 - 190, 840, 380};
    DrawRectangleRec(r, FadeC(COL_INK, 0.95f));
    DrawRectangleLinesEx(r, 2.6f, COL_GOLD);
    DrawTextC("保留此顯示設定嗎？", VW/2, r.y + 52, 48, COL_PALE, true);
    char buf[128];
    snprintf(buf, sizeof buf, "%.0f 秒後自動回復，避免畫面壞掉回不來", ceil(remain));
    DrawTextC(buf, VW/2, r.y + 132, 30, COL_CYAN);
    if (Btn3(*this, {VW/2 - 330, r.y + 220, 300, 80}, "保留", true, 36)) {
        displayConfirm = false;
        SaveGame(save);
        ShowToast("顯示設定已儲存");
    }
    if (Btn3(*this, {VW/2 + 30, r.y + 220, 300, 80}, "回復", false, 36))
        RevertDisplay();
}

// ---------------- shop / gacha / runes (preview 07) ----------------
void Game::AfterEconomyChange() {
    std::string why;
    if (!ValidateEconomy(save, why)) ShowToast(why);
    SaveGame(save);
    if (!accessToken.empty()) {  // cloud is authoritative when signed in
        std::string err;
        if (!CloudPush(err)) cloudStatus = "雲端同步失敗：" + err;
    }
}
static std::string RollChest(Game& g) {
    int roll = rand() % 100;
    std::string why;
    if (roll < 30) {
        g.save.inventory["coin_pile"]++;
        return "金幣堆 ×1（使用後 +5000 金幣）";
    }
    if (roll < 55) { AddCoins(g.save, 1500, why); return "金幣 +1500"; }
    if (roll < 70) { AddCoins(g.save, 3000, why); return "金幣 +3000"; }
    if (roll < 85) {
        const RuneDef& rd = kRunes[rand() % kRuneCount];
        int lvl = g.save.runeLevels[rd.id];
        if (lvl >= 7) { AddCoins(g.save, 2000, why);
            return std::string(rd.name) + " 已最高 VII，轉換金幣 +2000"; }
        g.save.runeLevels[rd.id] = lvl + 1;
        return std::string(rd.name) + " 提升為 " + RuneRoman(lvl + 1) + " 級";
    }
    if (roll < 95) { AddDiamonds(g.save, 10, why); return "鑽石 +10"; }
    AddDiamonds(g.save, 40, why); return "鑽石 +40（稀有）";
}
void Game::ScrShopNew(float dt) {
    (void)dt;
    DrawBg(bgShop3, tex3Ok[3], 0.12f);
    DrawTextL("商店", 56, 36, 64, COL_PALE, true);
    DrawTextL("S H O P", 62, 112, 26, COL_GOLD);
    CurrencyBar(*this, 1330, 40);
    // left categories (preview)
    struct Cat { const char* zh; const char* en; const char* key; Icon icon; };
    static const Cat cats[4] = {
        {"滑鼠皮膚", "CURSOR SKIN", "cursor", Icon::Star},
        {"判定特效", "JUDGMENT EFFECT", "effect", Icon::Earth},
        {"符號圖片", "NOTE IMAGE", "symbol", Icon::Note},
        {"擴充包", "EXPANSION PACK", "expansion", Icon::Diamond},
    };
    for (int i = 0; i < 4; i++) {
        Rectangle r{24, 190.0f + i * 168, 280, 140};
        bool sel = shopCategory == i, hover = MouseInRect(mouse, r);
        DrawRectangleRec(r, FadeC(sel ? Color{86,52,140,255} : COL_INK, sel ? 0.72f : 0.8f));
        DrawRectangleLinesEx(r, sel || hover ? 2.6f : 1.6f,
                             sel ? COL_GOLD : FadeC(WHITE, 0.35f));
        DrawIcon(cats[i].icon, r.x + 58, r.y + 70, 30, sel ? COL_PALE : COL_GOLD);
        DrawTextL(cats[i].zh, r.x + 108, r.y + 34, 34, COL_PALE);
        DrawTextL(cats[i].en, r.x + 108, r.y + 82, 19, FadeC(COL_CYAN, 0.9f));
        if (hover && click) { shopCategory = i; audio.PlayUi(9); }
    }
    DrawTextL("星海的商店 · STELLAR SHOP", 40, VH - 64, 24, FadeC(WHITE, 0.75f));
    // cards for selected category
    std::vector<const CatalogItem*> items;
    for (int i = 0; i < kShopCatalogCount; i++)
        if (std::string(kShopCatalog[i].category) == cats[shopCategory].key ||
            (shopCategory == 3 && std::string(kShopCatalog[i].category) == "item"))
            items.push_back(&kShopCatalog[i]);
    for (size_t i = 0; i < items.size() && i < 6; i++) {
        const CatalogItem* it = items[i];
        float x = 340 + (i % 3) * 292, y = 190 + (i / 3) * 400;
        Rectangle r{x, y, 272, 376};
        bool owned = save.owned[it->id];
        bool equipped = (save.equippedCursor == it->id || save.equippedEffect == it->id ||
                         save.equippedSymbol == it->id);
        bool hover = MouseInRect(mouse, r);
        DrawRectangleRec(r, FadeC(COL_INK, 0.88f));
        DrawRectangleLinesEx(r, hover || equipped ? 3.0f : 1.8f,
                             equipped ? COL_GOLD : FadeC(WHITE, 0.4f));
        std::string artKey = std::string("art_") + it->id;
        auto ait = shopArt.find(artKey);
        if (ait != shopArt.end() && ait->second.id) {
            DrawTexturePro(ait->second, {0,0,(float)ait->second.width,(float)ait->second.height},
                           {x + 8, y + 8, 256, 216}, {0,0}, 0, WHITE);
        } else {
            DrawRectangleGradientV((int)x + 8, (int)y + 8, 256, 216,
                                   {44, 30, 92, 255}, {12, 14, 42, 255});
            Icon ic = std::string(it->category) == "symbol" ? Icon::Note : Icon::Diamond;
            if (std::string(it->id) == "symbol_moon") ic = Icon::Heart;
            if (std::string(it->id) == "coin_pile") ic = Icon::Coin;
            DrawIcon(ic, x + 136, y + 116, 56, COL_GOLD);
        }
        if (equipped) {
            DrawBlade({x, y, 120, 40}, FadeC(COL_GOLD, 0.9f), COL_GOLD, 10);
            DrawTextC("已裝備", x + 60, y + 6, 26, COL_INK);
        }
        DrawTextC(it->name, x + 136, y + 238, 32, COL_PALE);
        DrawTextC(it->en, x + 136, y + 280, 19, FadeC(COL_CYAN, 0.9f));
        char buf[96];
        if (std::string(it->id) == "coin_pile") {
            snprintf(buf, sizeof buf, "擁有 %d 個 · 點使用 +5000", save.inventory["coin_pile"]);
            DrawTextC(buf, x + 136, y + 322, 25, COL_GOLD);
        } else if (owned) {
            DrawTextC(equipped ? "裝備中" : "已擁有 · 點卡裝備", x + 136, y + 322, 25,
                      Color{150,230,170,255});
        } else {
            DrawIcon(Icon::Coin, x + 82, y + 336, 16, COL_GOLD);
            snprintf(buf, sizeof buf, "%ld", it->price);
            DrawTextL(buf, x + 108, y + 322, 28,
                      save.currency >= it->price ? COL_PALE : Color{240,130,140,255});
        }
        if (hover && click) {
            std::string why;
            if (std::string(it->id) == "coin_pile") {
                if (save.inventory["coin_pile"] > 0) {
                    save.inventory["coin_pile"]--;
                    AddCoins(save, 5000, why);
                    ShowToast("使用金幣堆：金幣 +5000");
                    SpawnParticles({x + 136, y + 150}, 60, COL_GOLD, 300);
                    audio.PlayUi(8); AfterEconomyChange();
                } else ShowToast("沒有金幣堆 — 抽寶箱有機會獲得");
            } else if (owned) {
                if (std::string(it->category) == "cursor") save.equippedCursor = it->id;
                else if (std::string(it->category) == "effect") save.equippedEffect = it->id;
                else if (std::string(it->category) == "symbol") save.equippedSymbol = it->id;
                ShowToast(std::string("已裝備：") + it->name);
                audio.PlayUi(1); SaveGame(save);
            } else if (AddCoins(save, -it->price, why)) {
                GrantOwned(save, it->id);
                if (std::string(it->category) == "cursor") save.equippedCursor = it->id;
                else if (std::string(it->category) == "effect") save.equippedEffect = it->id;
                else if (std::string(it->category) == "symbol") save.equippedSymbol = it->id;
                CheckAchievements();
                ShowToast(std::string("已購買並裝備：") + it->name);
                SpawnParticles({x + 136, y + 150}, 55, COL_GOLD, 300);
                audio.PlayUi(8); AfterEconomyChange();
            } else {
                ShowToast("金幣不足 — 遊玩歌曲、任務可獲得金幣");
                audio.PlayUi(3);
            }
        }
    }
    // right: treasure chest gacha (preview)
    float cx = 1545;
    DrawTextC("寶箱抽取", cx, 150, 42, COL_PALE, true);
    DrawTextC("TREASURE CHEST", cx, 202, 22, COL_GOLD);
    double chestT = time - chestAnimAt;
    bool animating = chestT < 1.8;
    float shake = animating ? sinf((float)time * 40) * 7 * (1 - (float)chestT / 1.8f) : 0;
    float scale = animating ? 1.0f + 0.10f * sinf((float)chestT * 9) : 1.0f;
    DrawThinRing(cx, 430, 235, FadeC(COL_GOLD, 0.5f), 2.0f);
    DrawThinRing(cx, 430, 205, FadeC(COL_CYAN, 0.3f), 1.4f);
    if (tex3Ok[5]) {
        float w = 520 * scale, h = 375 * scale;
        DrawTexturePro(chestTex, {0,0,(float)chestTex.width,(float)chestTex.height},
                       {cx - w/2 + shake, 430 - h/2, w, h}, {0,0}, 0, WHITE);
    } else DrawIcon(Icon::Diamond, cx + shake, 430, 110, COL_GOLD);
    if (animating && (rand() % 3 == 0))
        SpawnParticles({cx + (rand() % 300 - 150), 380 + (rand() % 120)}, 3, COL_GOLD, 220);
    char buf[128];
    snprintf(buf, sizeof buf, "鑽石 × %ld  單次抽取", kChestCostDiamonds);
    DrawTextC(buf, cx, 650, 30, COL_CYAN);
    if (Btn3(*this, {cx - 290, 700, 580, 86}, "用鑽石抽寶箱", true, 40)) {
        std::string why;
        if (animating) { /* ignore while opening */ }
        else if (AddDiamonds(save, -kChestCostDiamonds, why)) {
            chestResult = RollChest(*this);
            chestAnimAt = time; chestDone = false;
            audio.PlayUi(8);
            AfterEconomyChange();
        } else {
            ShowToast("鑽石不足 — 演奏與符文可獲得鑽石");
            audio.PlayUi(3);
        }
    }
    if (!chestResult.empty() && chestT >= 1.8) {
        if (!chestDone) {
            chestDone = true;
            SpawnParticles({cx, 430}, 90, COL_GOLD, 420);
            ShowToast(std::string("抽到：") + chestResult);
        }
        DrawBlade({cx - 300, 805, 600, 58}, FadeC(COL_INK, 0.9f), COL_GOLD, 16);
        DrawTextC(chestResult.c_str(), cx, 818, 29, COL_PALE);
    }
    // rune tablets I..VII (preview bottom-right) + equip
    DrawTextC("符文石板", cx, 890, 34, COL_PALE, true);
    for (int i = 0; i < kRuneCount; i++) {
        float x = 1235 + i * 158, y = 945;
        int lvl = save.runeLevels[kRunes[i].id];
        bool eq = false;
        for (auto& e : save.equippedRunes) if (e == kRunes[i].id) eq = true;
        Rectangle r{x, y, 140, 108};
        bool hover = MouseInRect(mouse, r);
        DrawRectangleRec(r, FadeC(eq ? Color{96,70,30,255} : COL_INK, 0.9f));
        DrawRectangleLinesEx(r, hover || eq ? 3.0f : 1.8f,
                             eq ? COL_GOLD : FadeC(WHITE, 0.4f));
        DrawIcon(Icon::Star, x + 70, y + 34, 22, lvl > 0 ? COL_GOLD : FadeC(WHITE, 0.35f));
        DrawTextC(RuneRoman(lvl), x + 70, y + 62, 30, lvl > 0 ? COL_PALE : FadeC(WHITE, 0.45f), true);
        DrawTextC(kRunes[i].name, x + 70, y + 108 - 22, 20, FadeC(COL_CYAN, 0.9f));
        if (hover && click) {
            if (lvl <= 0) { ShowToast("尚未獲得此符文 — 抽寶箱有機會獲得"); audio.PlayUi(3); }
            else if (eq) {
                save.equippedRunes.erase(std::remove(save.equippedRunes.begin(),
                    save.equippedRunes.end(), std::string(kRunes[i].id)),
                    save.equippedRunes.end());
                ShowToast(std::string("已卸下") + kRunes[i].name);
                SaveGame(save);
            } else if ((int)save.equippedRunes.size() >= 3) {
                ShowToast("最多裝備 3 個符文，先卸下一個");
                audio.PlayUi(3);
            } else {
                save.equippedRunes.push_back(kRunes[i].id);
                ShowToast(std::string("已裝備") + kRunes[i].name + " " + RuneRoman(lvl) +
                          "：" + kRunes[i].effect);
                audio.PlayUi(1); SaveGame(save);
            }
        }
    }
    DrawTextL("ESC 返回", 700, VH - 58, 26, FadeC(WHITE, 0.85f));
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}

// ---------------- developer mode (F3) ----------------
void Game::DrawDevConfirm() {
    if (!devConfirm) return;
    DrawRectangle(0, 0, (int)VW, (int)VH, FadeC(BLACK, 0.6f));
    Rectangle r{VW/2 - 400, VH/2 - 180, 800, 360};
    DrawRectangleRec(r, FadeC(COL_INK, 0.96f));
    DrawRectangleLinesEx(r, 2.6f, COL_GOLD);
    DrawTextC("進入開發者模式嗎？", VW/2, r.y + 56, 50, COL_PALE, true);
    DrawTextC("選擇模組 · 遊玩 · 畫譜編輯 song.json", VW/2, r.y + 136, 29, COL_CYAN);
    if (Btn3(*this, {VW/2 - 320, r.y + 210, 290, 82}, "是", true, 38)) {
        devConfirm = false; devReady = false; devLoadStart = time;
        RefreshMods();
        Go(Screen::DevMenu);
    }
    if (Btn3(*this, {VW/2 + 30, r.y + 210, 290, 82}, "不是", false, 38) ||
        IsKeyPressed(KEY_ESCAPE))
        devConfirm = false;
}
static const ModSong* DevSelSong(Game& g) {
    if (g.mods.empty() || g.devModSel >= (int)g.mods.size()) return nullptr;
    const ModInfo& m = g.mods[g.devModSel];
    if (m.songs.empty() || g.devSongSel >= (int)m.songs.size()) return nullptr;
    return &m.songs[g.devSongSel];
}
void Game::ScrDevMenu(float dt) {
    (void)dt;
    DrawRectangle(0, 0, (int)VW, (int)VH, BLACK);
    for (int i = 0; i < 110; i++) {
        unsigned h = (unsigned)(i * 2654435761u);
        DrawCircleV({(float)(h % 1920), (float)((h >> 11) % 1080)}, 1.5f,
                    FadeC(WHITE, 0.3f + 0.3f * sinf((float)time * 2 + i)));
    }
    if (!devReady) {
        double t = time - devLoadStart;
        const char* steps[] = {"加載中...", "啟動開發者模式中...", "設定中...", "成功"};
        int step = (int)fminf(3, t / 0.7);
        DrawIcon(Icon::Star, VW/2, 430, 54, COL_GOLD);
        DrawThinRing(VW/2, 430, 110, FadeC(COL_GOLD, 0.7f), 2.2f);
        DrawTextC("開發者模式", VW/2, 600, 54, COL_PALE, true);
        float prog = fminf(1.0f, (float)t / 2.8f);
        DrawLineEx({VW/2 - 420, 760}, {VW/2 + 420, 760}, 2, FadeC(WHITE, 0.25f));
        DrawLineEx({VW/2 - 420, 760}, {VW/2 - 420 + 840 * prog, 760}, 3.4f, COL_GOLD);
        DrawTextC(steps[step], VW/2, 800, 34, COL_CYAN);
        if (t > 2.9) devReady = true;
        return;
    }
    DrawTextL("開發者模式", 64, 44, 56, COL_PALE, true);
    DrawTextL("DEVELOPER MODE · 選擇模組歌曲，遊玩或畫譜編輯", 66, 112, 27, COL_CYAN);
    if (mods.empty())
        DrawTextC("尚未安裝模組 — 先到模組頁新增模組", VW/2, 500, 36, COL_PALE);
    float y = 190;
    for (int i = 0; i < (int)mods.size() && i < 4; i++) {
        Rectangle r{100, y, 760, 86};
        bool sel = i == devModSel, hover = MouseInRect(mouse, r);
        DrawRectangleRec(r, FadeC(sel ? Color{70,50,120,255} : COL_INK, 0.88f));
        DrawRectangleLinesEx(r, sel || hover ? 2.8f : 1.6f, sel ? COL_GOLD : FadeC(WHITE, 0.35f));
        DrawTextL(mods[i].name.c_str(), r.x + 36, y + 12, 34, COL_PALE, true);
        char buf[128];
        snprintf(buf, sizeof buf, "製作人：%s · %d 首歌曲", mods[i].author.c_str(),
                 (int)mods[i].songs.size());
        DrawTextL(buf, r.x + 36, y + 52, 24, COL_CYAN);
        if (hover && click) { devModSel = i; devSongSel = 0; audio.PlayUi(9); }
        y += 102;
    }
    if (!mods.empty() && devModSel < (int)mods.size()) {
        const ModInfo& m = mods[devModSel];
        float sy = 190;
        for (int i = 0; i < (int)m.songs.size() && i < 6; i++) {
            Rectangle r{940, sy, 860, 86};
            bool sel = i == devSongSel, hover = MouseInRect(mouse, r);
            DrawRectangleRec(r, FadeC(sel ? Color{70,50,120,255} : COL_INK, 0.88f));
            DrawRectangleLinesEx(r, sel || hover ? 2.8f : 1.6f, sel ? COL_GOLD : FadeC(WHITE, 0.35f));
            DrawTextL(m.songs[i].name.c_str(), r.x + 36, sy + 12, 34, COL_PALE, true);
            char buf[192];
            snprintf(buf, sizeof buf, "BPM %.0f · 難度：%s · Lua：%s", m.songs[i].bpm,
                     m.songs[i].difficulty.c_str(), m.songs[i].hasLua ? "有" : "無");
            DrawTextL(buf, r.x + 36, sy + 52, 24, COL_CYAN);
            if (hover && click) { devSongSel = i; audio.PlayUi(9); }
            sy += 102;
        }
    }
    const ModSong* sel = DevSelSong(*this);
    if (Btn3(*this, {100, 900, 420, 84}, "遊玩", false, 38)) {
        if (sel) { modSel = devModSel; modSongSel = devSongSel; StartModLoading(); }
        else ShowToast("先選擇一首模組歌曲");
    }
    if (Btn3(*this, {560, 900, 420, 84}, "編譜", true, 38)) {
        if (sel) OpenDevEditor();
        else ShowToast("先選擇一首模組歌曲");
    }
    DrawTextL("ESC 退出開發者模式", 1040, 930, 28, FadeC(WHITE, 0.85f));
    if (IsKeyPressed(KEY_ESCAPE)) Go(Screen::Lobby);
}
void Game::OpenDevEditor() {
    const ModSong* sel = DevSelSong(*this);
    if (!sel) return;
    ModSong meta = *sel; std::string err;
    devNotes.clear(); devActions.clear();
    if (!ParseSongJson(sel->chartPath, meta, &devNotes, err)) {
        // empty / missing chart: start blank, still editable
        devNotes.clear();
        devStatus = "現有譜面讀不到（" + err + "），從空白開始編";
    } else devStatus = "已載入現有 song.json，可直接修改";
    devTestMode = false; devSaving = false; devSavedOk = false;
    audio.StopBgm();
    devPlaying = audio.PlaySong(sel->audioPath);
    devWallStart = time; devClock = 0;
    if (!devPlaying) devStatus = "音訊裝置不可用，使用備援時鐘編譜";
    Go(Screen::DevEditor);
}
static int DirFromMouse(Vector2 m, float cx, float cy) {
    float ang = atan2f(m.y - cy, m.x - cx) + 1.5708f;
    return ((int)roundf(ang / 0.785398f) % 8 + 8) % 8;
}
void Game::ScrDevEditor(float dt) {
    const ModSong* sel = DevSelSong(*this);
    if (!sel) { Go(Screen::DevMenu); return; }
    DrawBg(bgPlay, texOk[4], 0.45f);
    const float CX = 900, CY = 500, R = 300;
    if (devPlaying) devClock = audio.songOn ? audio.SongTime() : (time - devWallStart);
    // top bar (preview 08)
    DrawRectangle(0, 0, (int)VW, 92, FadeC(COL_INK, 0.92f));
    DrawTextL("開發者模式", 40, 16, 36, COL_PALE, true);
    DrawTextL("DEVELOPER MODE", 42, 58, 19, COL_GOLD);
    DrawTextL(sel->name.c_str(), 330, 14, 38, COL_PALE, true);
    char buf[256];
    snprintf(buf, sizeof buf, "BPM %.0f · %02d:%05.2f · 總音符 %d",
             sel->bpm, (int)devClock / 60, fmod(devClock, 60.0), (int)devNotes.size());
    DrawTextL(buf, 330, 58, 24, COL_CYAN);
    if (Btn3(*this, {1420, 16, 210, 60}, "測試", false, 32)) {
        devTestMode = true; devTestIdx = 0;
        audio.StopSong();
        devPlaying = audio.PlaySong(sel->audioPath);
        devWallStart = time; devClock = 0;
        devStatus = "測試重播中：重複演示你剛剛的動作";
        for (auto& n : devNotes) n.judge = Judge::None;
        score = ScoreState{};
    }
    if (Btn3(*this, {1660, 16, 220, 60}, "確認歌譜", true, 32)) {
        devSaving = true; devSaveAt = time; devSavedOk = false;
    }
    // left note-type legend
    struct Legend { const char* en; const char* zh; };
    static const Legend legends[5] = {{"Tap","點擊"},{"Hold","長按"},{"Trace","軌跡"},
                                      {"Flick","滑動"},{"Dodge","E+點擊 閃避"}};
    for (int i = 0; i < 5; i++) {
        Rectangle r{24, 130.0f + i * 118, 210, 100};
        DrawRectangleRec(r, FadeC(COL_INK, 0.85f));
        DrawRectangleLinesEx(r, 1.6f, FadeC(WHITE, 0.3f));
        DrawTextL(legends[i].en, r.x + 28, r.y + 16, 30, COL_PALE, true);
        DrawTextL(legends[i].zh, r.x + 28, r.y + 56, 24, COL_CYAN);
    }
    DrawTextL("空白鍵 暫停/繼續", 28, 750, 24, FadeC(WHITE, 0.85f));
    DrawTextL("R 重新開始", 28, 792, 24, FadeC(WHITE, 0.85f));
    DrawTextL("右鍵 刪除最近音符", 28, 834, 24, FadeC(WHITE, 0.85f));
    DrawTextL("ESC 退出編輯", 28, 876, 24, FadeC(WHITE, 0.85f));
    // star ring + gates
    DrawThinRing(CX, CY, R, FadeC(COL_GOLD, 0.9f), 3.0f);
    DrawThinRing(CX, CY, R - 90, FadeC(COL_VIOLET, 0.4f), 1.4f);
    DrawThinRing(CX, CY, R - 180, FadeC(COL_CYAN, 0.3f), 1.2f);
    DrawIcon(Icon::Star, CX, CY, 30, COL_GOLD);
    for (int i = 0; i < 8; i++) {
        float a = -1.5708f + i * 0.785398f;
        Vector2 gate{CX + cosf(a) * R, CY + sinf(a) * R};
        DrawLineEx({CX, CY}, gate, 1.2f, FadeC(WHITE, 0.18f));
        DrawCircleV(gate, 42, FadeC(COL_INK, 0.7f));
        DrawThinRing(gate.x, gate.y, 42, FadeC(COL_GOLD, 0.9f), 2.2f);
        DrawIcon(Icon::Star, gate.x, gate.y, 16, COL_PALE);
    }
    // notes approaching (same approach window as gameplay)
    double approach = 2.1;
    for (auto& n : devNotes) {
        double remain = n.time - devClock;
        if (remain < -0.4 || remain > approach) continue;
        float k = 1.0f - (float)(remain / approach);
        float a = -1.5708f + n.dir * 0.785398f;
        float dist = 60 + (R - 60) * k;
        Vector2 p{CX + cosf(a) * dist, CY + sinf(a) * dist};
        Color c = n.type == NoteType::Dodge ? Color{240,130,140,255}
                : n.type == NoteType::Hold ? COL_CYAN
                : n.type == NoteType::Flick ? Color{255,190,110,255} : COL_GOLD;
        if (n.type == NoteType::Hold || n.type == NoteType::Trace) {
            double endRemain = n.time + n.duration - devClock;
            float k2 = 1.0f - (float)(endRemain / approach);
            float d2 = 60 + (R - 60) * fmaxf(0, fminf(1, k2));
            DrawLineEx(p, {CX + cosf(a) * d2, CY + sinf(a) * d2}, 12, FadeC(c, 0.75f));
        }
        if (n.type == NoteType::Dodge) {
            DrawRectanglePro({p.x, p.y, 34, 34}, {17, 17}, 45, c);
        } else DrawCircleV(p, 20, c);
        DrawThinRing(p.x, p.y, 24, FadeC(WHITE, 0.8f), 1.8f);
    }
    // test replay: re-perform recorded gestures
    if (devTestMode) {
        while (devTestIdx < devActions.size() &&
               devActions[devTestIdx].time <= devClock) {
            auto& act = devActions[devTestIdx++];
            float a = -1.5708f + act.dir * 0.785398f;
            Vector2 gate{CX + cosf(a) * R, CY + sinf(a) * R};
            SpawnParticles(gate, act.type == NoteType::Dodge ? 8 : 30,
                           act.type == NoteType::Dodge ? Color{240,130,140,255} : COL_GOLD, 280);
            DrawThinRing(gate.x, gate.y, 64, COL_CYAN, 4.0f);
            char ab[96];
            snprintf(ab, sizeof ab, "重播：%s 方向 %d", NoteTypeName(act.type), act.dir);
            devStatus = ab;
            audio.PlayUi(4);
        }
        DrawTextC("測試重播中", CX, 130, 40, COL_CYAN, true);
        if (devTestIdx >= devActions.size() && devClock > 1)
            devStatus = "測試重播完成，確認無誤可按「確認歌譜」";
    }
    // gesture capture (draw the chart by playing)
    bool inField = mouse.x > 260 && mouse.x < 1640 && mouse.y > 110 && mouse.y < 850;
    if (!devTestMode && !devSaving) {
        if (click && inField) {
            gestureDown = true; gestureStart = devClock;
            gestureStartPos = mouse; gestureMaxMove = 0;
            gestureE = IsKeyDown(KEY_E);
        }
        if (gestureDown && clickDown) {
            float mv = sqrtf(powf(mouse.x - gestureStartPos.x, 2) +
                             powf(mouse.y - gestureStartPos.y, 2));
            if (mv > gestureMaxMove) gestureMaxMove = mv;
            DrawLineEx(gestureStartPos, mouse, 4, FadeC(COL_CYAN, 0.8f));
            DrawThinRing(mouse.x, mouse.y, 26, COL_CYAN, 2.6f);
        }
        if (gestureDown && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            gestureDown = false;
            double dur = devClock - gestureStart;
            int dir = DirFromMouse(gestureStartPos, CX, CY);
            NoteType type;
            double noteDur = 0;
            if (gestureE) type = NoteType::Dodge;
            else if (gestureMaxMove >= 90 && dur < 0.35) type = NoteType::Flick;
            else if (gestureMaxMove >= 90) { type = NoteType::Trace; noteDur = fmax(0.2, dur); }
            else if (dur >= 0.35) { type = NoteType::Hold; noteDur = dur; }
            else type = NoteType::Tap;
            Note n; n.time = gestureStart; n.dir = dir; n.type = type; n.duration = noteDur;
            devNotes.push_back(n);
            std::sort(devNotes.begin(), devNotes.end(),
                      [](const Note& a, const Note& b) { return a.time < b.time; });
            devActions.push_back({gestureStart, dir, type, noteDur});
            std::sort(devActions.begin(), devActions.end(),
                      [](const DevAction& a, const DevAction& b) { return a.time < b.time; });
            float a = -1.5708f + dir * 0.785398f;
            SpawnParticles({CX + cosf(a) * R, CY + sinf(a) * R}, 26, COL_GOLD, 260);
            char ab[128];
            snprintf(ab, sizeof ab, "已寫入 %s（方向 %d，%.2f 秒）",
                     NoteTypeName(type), dir, gestureStart);
            devStatus = ab;
            audio.PlayUi(9);
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && !devNotes.empty()) {
            int dir = DirFromMouse(mouse, CX, CY);
            int best = -1; double bestD = 1e9;
            for (int i = 0; i < (int)devNotes.size(); i++) {
                double d = fabs(devNotes[i].time - devClock) +
                           (devNotes[i].dir == dir ? 0 : 2.0);
                if (d < bestD) { bestD = d; best = i; }
            }
            if (best >= 0) {
                devStatus = std::string("已刪除 ") + NoteTypeName(devNotes[best].type);
                devNotes.erase(devNotes.begin() + best);
            }
        }
    }
    if (IsKeyPressed(KEY_SPACE)) {
        devPlaying = !devPlaying;
        if (audio.songOn) audio.PauseSong(!devPlaying);
        if (devPlaying) devWallStart = time - devClock;
    }
    if (IsKeyPressed(KEY_R)) {
        audio.StopSong();
        devPlaying = audio.PlaySong(sel->audioPath);
        devWallStart = time; devClock = 0;
        if (devTestMode) devTestIdx = 0;
    }
    // timeline
    double total = sel->duration > 0 ? sel->duration
                   : (audio.songOn ? audio.SongLength() : 180);
    Rectangle tl{260, 880, 1380, 120};
    DrawRectangleRec(tl, FadeC(COL_INK, 0.9f));
    DrawRectangleLinesEx(tl, 1.8f, FadeC(COL_GOLD, 0.7f));
    DrawTextL("時間軸 TIMELINE", tl.x + 24, tl.y + 12, 24, COL_CYAN);
    for (auto& n : devNotes) {
        float x = tl.x + 24 + (float)(n.time / fmax(1.0, total)) * (tl.width - 48);
        float y = tl.y + 62 + (n.dir % 4) * 12;
        DrawCircleV({x, y}, 5, n.type == NoteType::Dodge ? Color{240,130,140,255} : COL_GOLD);
    }
    float px = tl.x + 24 + (float)(devClock / fmax(1.0, total)) * (tl.width - 48);
    DrawLineEx({px, tl.y + 44}, {px, tl.y + tl.height - 12}, 2.6f, COL_CYAN);
    if (click && MouseInRect(mouse, {tl.x + 24, tl.y + 40, tl.width - 48, 70})) {
        double seek = (mouse.x - tl.x - 24) / (tl.width - 48) * total;
        if (audio.songOn) SeekMusicStream(audio.song, (float)seek);
        devClock = seek; devWallStart = time - seek;
        if (devTestMode) {
            devTestIdx = 0;
            while (devTestIdx < devActions.size() && devActions[devTestIdx].time < seek)
                devTestIdx++;
        }
    }
    // right inspector
    Rectangle insp{1680, 130, 220, 620};
    DrawRectangleRec(insp, FadeC(COL_INK, 0.88f));
    DrawRectangleLinesEx(insp, 1.8f, FadeC(WHITE, 0.3f));
    DrawTextL("筆記屬性", insp.x + 24, insp.y + 20, 30, COL_PALE, true);
    DrawTextL("INSPECTOR", insp.x + 24, insp.y + 58, 19, COL_GOLD);
    int dodgeCount = 0;
    for (auto& n : devNotes) if (n.type == NoteType::Dodge) dodgeCount++;
    snprintf(buf, sizeof buf, "總音符\n%d\n\nDODGE\n%d\n\n已記錄動作\n%d",
             (int)devNotes.size(), dodgeCount, (int)devActions.size());
    DrawTextL(buf, insp.x + 24, insp.y + 110, 27, COL_PALE);
    DrawTextL("點擊 TAP\n滑動 FLICK\n拖曳 TRACE\n長按 HOLD\nE+點擊 DODGE", insp.x + 24,
              insp.y + 360, 25, COL_CYAN);
    DrawTextC(devStatus.c_str(), CX, 1030, 28, COL_CYAN);
    // saving progress
    if (devSaving) {
        double t = time - devSaveAt;
        DrawRectangle(0, 0, (int)VW, (int)VH, FadeC(BLACK, 0.62f));
        DrawTextC("編曲歌譜中......", VW/2, 440, 52, COL_PALE, true);
        float prog = fminf(1.0f, (float)t / 1.6f);
        DrawLineEx({VW/2 - 420, 560}, {VW/2 + 420, 560}, 3, FadeC(WHITE, 0.25f));
        DrawLineEx({VW/2 - 420, 560}, {VW/2 - 420 + 840 * prog, 560}, 4, COL_GOLD);
        if (t >= 1.6 && !devSavedOk) {
            ModSong meta = *sel;
            if (meta.duration <= 0) meta.duration = total;
            std::string err;
            std::string path = sel->dir + "/song.json";
            if (WriteSongJson(path, meta, devNotes, err)) {
                devSavedOk = true;
                devStatus = "成功！已儲存到 " + path;
                RefreshMods();
                // re-select same mod/song after refresh
                for (int i = 0; i < (int)mods.size(); i++)
                    for (int j = 0; j < (int)mods[i].songs.size(); j++)
                        if (mods[i].songs[j].dir == sel->dir) { devModSel = i; devSongSel = j; }
                audio.PlayUi(8);
            } else {
                devSaving = false;
                devStatus = "儲存失敗：" + err;
                modalMsg = devStatus; modalUntil = time + 5;
                audio.PlayUi(3);
            }
        }
        if (devSavedOk) {
            DrawTextC("成功", VW/2, 620, 48, Color{150,230,170,255}, true);
            if (t > 2.6) devSaving = false;
        }
    }
    if (IsKeyPressed(KEY_ESCAPE) && !devSaving) {
        if (devTestMode) { devTestMode = false; devStatus = "已退出測試重播"; }
        else {
            audio.StopSong(); devPlaying = false;
            Go(Screen::DevMenu);   // ESC again there exits developer mode
        }
    }
}

// ---------------- Google account / cloud sync ----------------
static std::string JsonStr(const std::string& s) { return "\"" + JsonEscape(s) + "\""; }
std::string Game::GameCloudJson() {
    std::string o = "{";
    auto add = [&](const std::string& kv) { if (o.size() > 1) o += ","; o += kv; };
    char buf[256];
    snprintf(buf, sizeof buf, "\"coins\":%ld,\"diamonds\":%ld,\"level\":%d,"
             "\"playCount\":%d,\"totalPlaySec\":%ld,\"chapter1Cleared\":%s,\"cloudRev\":%ld",
             save.currency, save.diamonds, save.playerLevel, save.playCount,
             save.totalPlaySec, save.chapter1Cleared ? "true" : "false", save.cloudRev);
    add(buf);
    add("\"playerName\":" + JsonStr(save.playerName));
    add("\"equippedCursor\":" + JsonStr(save.equippedCursor));
    add("\"equippedEffect\":" + JsonStr(save.equippedEffect));
    add("\"equippedSymbol\":" + JsonStr(save.equippedSymbol));
    std::string owned = "\"owned\":[";
    bool first = true;
    for (auto& kv : save.owned) if (kv.second) {
        if (!first) owned += ","; first = false; owned += JsonStr(kv.first);
    }
    add(owned + "]");
    std::string runes = "\"runeLevels\":{";
    first = true;
    for (auto& kv : save.runeLevels) {
        if (!first) runes += ","; first = false;
        runes += JsonStr(kv.first) + ":" + std::to_string(kv.second);
    }
    add(runes + "}");
    std::string eq = "\"equippedRunes\":[";
    first = true;
    for (auto& e : save.equippedRunes) {
        if (!first) eq += ","; first = false; eq += JsonStr(e);
    }
    add(eq + "]");
    std::string inv = "\"inventory\":{";
    first = true;
    for (auto& kv : save.inventory) {
        if (!first) inv += ","; first = false;
        inv += JsonStr(kv.first) + ":" + std::to_string(kv.second);
    }
    add(inv + "}");
    std::string best = "\"bestScore\":{";
    first = true;
    for (auto& kv : save.bestScore) {
        if (!first) best += ","; first = false;
        best += JsonStr(kv.first) + ":" + std::to_string(kv.second);
    }
    add(best + "}");
    std::string ach = "\"achievements\":[";
    first = true;
    for (auto& kv : save.achievements) if (kv.second) {
        if (!first) ach += ","; first = false; ach += JsonStr(kv.first);
    }
    add(ach + "]");
    o += "}";
    return o;
}
bool Game::ApplyGameCloudJson(const std::string& json, std::string& err) {
    Json root;
    if (!ParseJson(json, root, err) || root.type != Json::Obj) {
        err = "雲端資料格式錯誤"; return false;
    }
    SaveData next = save;
    next.currency = (long)root.GetNum("coins", save.currency);
    next.diamonds = (long)root.GetNum("diamonds", save.diamonds);
    next.playerLevel = (int)root.GetNum("level", save.playerLevel);
    next.playCount = (int)root.GetNum("playCount", save.playCount);
    next.totalPlaySec = (long)root.GetNum("totalPlaySec", save.totalPlaySec);
    next.chapter1Cleared = root.GetBool("chapter1Cleared", save.chapter1Cleared);
    next.cloudRev = (long)root.GetNum("cloudRev", save.cloudRev);
    if (!root.GetStr("playerName").empty()) next.playerName = root.GetStr("playerName");
    if (!root.GetStr("equippedCursor").empty()) next.equippedCursor = root.GetStr("equippedCursor");
    if (!root.GetStr("equippedEffect").empty()) next.equippedEffect = root.GetStr("equippedEffect");
    if (!root.GetStr("equippedSymbol").empty()) next.equippedSymbol = root.GetStr("equippedSymbol");
    if (const Json* a = root.Find("owned"); a && a->type == Json::Arr) {
        next.owned.clear();
        for (auto& v : a->arr) if (v.type == Json::Str) next.owned[v.str] = true;
    }
    if (const Json* r = root.Find("runeLevels"); r && r->type == Json::Obj) {
        next.runeLevels.clear();
        for (auto& kv : r->obj) next.runeLevels[kv.first] = (int)kv.second.num;
    }
    if (const Json* a = root.Find("equippedRunes"); a && a->type == Json::Arr) {
        next.equippedRunes.clear();
        for (auto& v : a->arr) if (v.type == Json::Str && next.equippedRunes.size() < 3)
            next.equippedRunes.push_back(v.str);
    }
    if (const Json* r = root.Find("inventory"); r && r->type == Json::Obj) {
        next.inventory.clear();
        for (auto& kv : r->obj) next.inventory[kv.first] = (int)kv.second.num;
    }
    if (const Json* r = root.Find("bestScore"); r && r->type == Json::Obj) {
        for (auto& kv : r->obj) {
            long v = (long)kv.second.num;
            if (v > next.bestScore[kv.first]) next.bestScore[kv.first] = v;
        }
    }
    if (const Json* a = root.Find("achievements"); a && a->type == Json::Arr)
        for (auto& v : a->arr) if (v.type == Json::Str) next.achievements[v.str] = true;
    std::string why;
    bool clean = ValidateEconomy(next, why);
    save = next;
    if (!clean) {
        save.economyTampered = true;
        ShowToast(std::string("雲端資料檢查：") + why);
    }
    SaveGame(save);
    return true;
}
bool Game::CloudPull(std::string& err) {
    if (accessToken.empty()) { err = "尚未登入 Google"; return false; }
    // Prefer game endpoint (worker-game-update.js); fall back to merging
    // into the website /data object under "echoesGame" without touching
    // website keys (playlists/settings stay intact).
    HttpResult r = HttpRequest("GET", std::string(kCloudBase) + "/game/data", "", accessToken);
    if (r.status == 200) {
        Json root; std::string e;
        if (ParseJson(r.body, root, e)) {
            const Json* data = root.Find("data");
            if (!data || data->type == Json::Null) return true;  // nothing yet
            // re-serialize via Apply on the raw nested object is complex;
            // worker returns data as object, so extract by parsing body again
            // in ApplyGameCloudJson-compatible form:
            return ApplyGameCloudJson(r.body.substr(r.body.find("\"data\":") + 7,
                r.body.rfind('}') - (r.body.find("\"data\":") + 7)), err);
        }
    }
    if (r.status != 404 && r.status != 0) { err = "雲端讀取失敗（HTTP " +
        std::to_string(r.status) + "）"; return false; }
    HttpResult w = HttpRequest("GET", std::string(kCloudBase) + "/data", "", accessToken);
    if (w.status != 200) { err = w.error.empty() ? "雲端讀取失敗" : w.error; return false; }
    Json root; std::string e;
    if (!ParseJson(w.body, root, e)) { err = "雲端資料格式錯誤"; return false; }
    const Json* data = root.Find("data");
    if (!data || data->type != Json::Obj) return true;
    const Json* game = data->Find("echoesGame");
    if (!game || game->type != Json::Obj) return true;  // first time on this account
    // Serialize the nested object back through our own writer by applying
    // field-by-field: simplest is to hand Apply a reconstructed JSON.
    // (Values are numbers/strings/arrays/objects from our own writer.)
    std::string nested = w.body.substr(w.body.find("\"echoesGame\":") + 13);
    // trim trailing wrapper braces: find matching close by brace counting
    int depth = 0; size_t end = 0; bool inStr = false, esc = false;
    for (size_t i = 0; i < nested.size(); i++) {
        char c = nested[i];
        if (esc) { esc = false; continue; }
        if (c == '\\') { esc = true; continue; }
        if (c == '"') inStr = !inStr;
        if (!inStr) {
            if (c == '{') depth++;
            if (c == '}' && --depth == 0) { end = i + 1; break; }
        }
    }
    return ApplyGameCloudJson(nested.substr(0, end), err);
}
bool Game::CloudPush(std::string& err) {
    if (accessToken.empty()) { err = "尚未登入 Google"; return false; }
    save.cloudRev++;
    std::string gameJson = GameCloudJson();
    HttpResult r = HttpRequest("PUT", std::string(kCloudBase) + "/game/data",
                               "{\"data\":" + gameJson + "}", accessToken);
    if (r.status == 200) { SaveGame(save); return true; }
    if (r.status == 400) {  // server-side anti-tamper rejection
        err = "雲端拒絕異常資料，已以雲端為準重新同步";
        std::string e2; CloudPull(e2);
        return false;
    }
    if (r.status != 404 && r.status != 0) {
        err = "雲端寫入失敗（HTTP " + std::to_string(r.status) + "）"; return false;
    }
    // Fallback: merge into website /data, preserving every website key.
    HttpResult w = HttpRequest("GET", std::string(kCloudBase) + "/data", "", accessToken);
    std::string merged = "{\"echoesGame\":" + gameJson + "}";
    if (w.status == 200) {
        Json root; std::string e;
        if (ParseJson(w.body, root, e)) {
            const Json* data = root.Find("data");
            if (data && data->type == Json::Obj && !data->obj.empty()) {
                // rebuild object: keep original raw data, replace echoesGame
                size_t pos = w.body.find("\"data\":");
                std::string raw = w.body.substr(pos + 7);
                int depth = 0; size_t end = 0; bool inStr = false, esc = false;
                for (size_t i = 0; i < raw.size(); i++) {
                    char c = raw[i];
                    if (esc) { esc = false; continue; }
                    if (c == '\\') { esc = true; continue; }
                    if (c == '"') inStr = !inStr;
                    if (!inStr) {
                        if (c == '{') depth++;
                        if (c == '}' && --depth == 0) { end = i + 1; break; }
                    }
                }
                raw = raw.substr(0, end);
                size_t eg = raw.find("\"echoesGame\":");
                if (eg != std::string::npos) {
                    // remove old echoesGame value (brace-counted)
                    size_t vstart = raw.find('{', eg);
                    int d2 = 0; size_t vend = vstart; bool s2 = false, e2f = false;
                    for (size_t i = vstart; i < raw.size(); i++) {
                        char c = raw[i];
                        if (e2f) { e2f = false; continue; }
                        if (c == '\\') { e2f = true; continue; }
                        if (c == '"') s2 = !s2;
                        if (!s2) {
                            if (c == '{') d2++;
                            if (c == '}' && --d2 == 0) { vend = i + 1; break; }
                        }
                    }
                    raw = raw.substr(0, eg) + "\"echoesGame\":" + gameJson +
                          raw.substr(vend);
                    merged = raw;
                } else {
                    merged = raw.substr(0, raw.size() - 1) +
                             ",\"echoesGame\":" + gameJson + "}";
                }
            }
        }
    }
    HttpResult put = HttpRequest("PUT", std::string(kCloudBase) + "/data",
        "{\"data\":" + merged + ",\"updatedAt\":" +
        std::to_string((long long)std::time(nullptr) * 1000) + "}", accessToken);
    if (put.status != 200) {
        err = put.error.empty() ? "雲端寫入失敗" : put.error; return false;
    }
    SaveGame(save);
    return true;
}
void Game::StartGoogleLogin() {
    std::string err;
    loopback.Stop();
    if (!loopback.Start(err)) {
        authStatus = err; modalMsg = err; modalUntil = time + 5;
        audio.PlayUi(3); return;
    }
    authVerifier = RandomToken(48);
    authState = RandomToken(24);
    std::string redirect = "http://127.0.0.1:" + std::to_string(loopback.Port()) +
                           "/oauth2callback";
    std::string url = std::string(kOuthPage) +
        "?client_id=" + UrlEncode(kGoogleClientId) +
        "&redirect_uri=" + UrlEncode(redirect) +
        "&state=" + UrlEncode(authState) +
        "&code_challenge=" + UrlEncode(Sha256Base64Url(authVerifier)) +
        "&code_challenge_method=S256&scope=openid%20email%20profile&app=echoes-of-earth";
    authWaiting = true;
    authStatus = "已開啟瀏覽器，請選擇 Google 帳號（已登入的或其他帳號）";
    if (!OpenBrowserUrl(url)) {
        authStatus = "無法自動開啟瀏覽器，請手動開啟登入頁";
        modalMsg = authStatus; modalUntil = time + 6;
    }
    audio.PlayUi(1);
}
void Game::PollGoogleLogin() {
    if (!authWaiting) return;
    std::string code, state, error;
    if (!loopback.Poll(code, state, error)) return;
    authWaiting = false;
    std::string redirect = "http://127.0.0.1:" + std::to_string(loopback.Port()) +
                           "/oauth2callback";
    loopback.Stop();
    if (!error.empty() || code.empty()) {
        authStatus = error == "timeout" ? "登入逾時，請重新登入"
                                        : "登入已取消或失敗（" + error + "）";
        modalMsg = authStatus; modalUntil = time + 6;
        audio.PlayUi(3); return;
    }
    if (state != authState) {
        authStatus = "登入驗證失敗（state 不一致），請重新登入";
        modalMsg = authStatus; modalUntil = time + 6;
        audio.PlayUi(3); return;
    }
    std::string body = "{\"code\":" + JsonStr(code) +
        ",\"clientId\":" + JsonStr(kGoogleClientId) +
        ",\"redirectUri\":" + JsonStr(redirect) +
        ",\"codeVerifier\":" + JsonStr(authVerifier) + "}";
    HttpResult r = HttpRequest("POST", kExchangeUrl, body, "");
    Json root; std::string e;
    if (r.status != 200 || !ParseJson(r.body, root, e)) {
        authStatus = "帳號交換失敗" + (r.error.empty()
            ? "（HTTP " + std::to_string(r.status) + "）" : "：" + r.error);
        modalMsg = authStatus; modalUntil = time + 6;
        audio.PlayUi(3); return;
    }
    const Json* profile = root.Find("profile");
    if (!profile) {
        authStatus = "帳號交換失敗：回傳缺少 profile";
        modalMsg = authStatus; modalUntil = time + 6;
        audio.PlayUi(3); return;
    }
    save.googleSub = profile->GetStr("sub");
    save.googleEmail = profile->GetStr("email");
    save.googleName = profile->GetStr("name");
    save.googlePicture = profile->GetStr("picture");
    if (!save.googleName.empty()) save.playerName = save.googleName;
    accessToken = root.GetStr("access_token");
    tokenExpiry = time + root.GetNum("expires_in", 3600);
    SaveGame(save);
    profilePopup = true;
    authStatus = "帳號綁定成功";
    // pull cloud save for this account (other devices' progress)
    std::string err;
    if (!accessToken.empty() && CloudPull(err)) {
        cloudStatus = "已同步雲端存檔";
        if (!CloudPush(err)) cloudStatus = "雲端寫入失敗：" + err;
    } else cloudStatus = "雲端讀取失敗：" + err;
    audio.PlayUi(8);
    SpawnParticles({VW/2, VH/2}, 80, COL_GOLD, 380);
}
void Game::DrawProfilePopup() {
    if (!profilePopup) return;
    DrawRectangle(0, 0, (int)VW, (int)VH, FadeC(BLACK, 0.55f));
    Rectangle r{VW/2 - 380, VH/2 - 260, 760, 520};
    DrawRectangleRec(r, FadeC(COL_INK, 0.96f));
    DrawRectangleLinesEx(r, 2.6f, COL_GOLD);
    DrawTextC("帳號綁定成功", VW/2, r.y + 44, 50, COL_PALE, true);
    if (texOk[5]) DrawTexturePro(avatar, {0,0,(float)avatar.width,(float)avatar.height},
                                  {VW/2 - 70, r.y + 130, 140, 140}, {0,0}, 0, WHITE);
    DrawThinRing(VW/2, r.y + 200, 74, COL_GOLD, 2.6f);
    DrawTextC(save.playerName.c_str(), VW/2, r.y + 292, 44, COL_PALE, true);
    DrawTextC(save.googleEmail.c_str(), VW/2, r.y + 350, 27, COL_CYAN);
    DrawTextC(cloudStatus.c_str(), VW/2, r.y + 392, 26, FadeC(WHITE, 0.85f));
    if (Btn3(*this, {VW/2 - 320, r.y + 436, 300, 64}, "改名稱/頭像", false, 30)) {
        profilePopup = false; Go(Screen::Account);
    }
    if (Btn3(*this, {VW/2 + 20, r.y + 436, 300, 64}, "開始遊玩", true, 30))
        profilePopup = false;
}
void Game::ScrAccount(float dt) {
    (void)dt;
    DrawBg(bgLobby3, tex3Ok[0], 0.45f);
    DrawTextC("帳號", VW/2, 70, 58, COL_PALE, true);
    DrawTextC("GOOGLE 帳號綁定 · 跨裝置同步", VW/2, 140, 27, COL_CYAN);
    Rectangle panel{VW/2 - 520, 220, 1040, 640};
    DrawRectangleRec(panel, FadeC(COL_INK, 0.92f));
    DrawRectangleLinesEx(panel, 2.4f, FadeC(COL_GOLD, 0.85f));
    if (texOk[5]) DrawTexturePro(avatar, {0,0,(float)avatar.width,(float)avatar.height},
                                  {panel.x + 70, panel.y + 60, 170, 170}, {0,0}, 0, WHITE);
    DrawThinRing(panel.x + 155, panel.y + 145, 90, COL_GOLD, 2.6f);
    bool signedIn = !save.googleSub.empty();
    DrawTextL(save.playerName.c_str(), panel.x + 290, panel.y + 70, 48, COL_PALE, true);
    char buf[256];
    snprintf(buf, sizeof buf, "Lv. %d · 金幣 %ld · 鑽石 %ld",
             save.playerLevel, save.currency, save.diamonds);
    DrawTextL(buf, panel.x + 290, panel.y + 136, 30, COL_GOLD);
    DrawTextL(signedIn ? save.googleEmail.c_str() : "尚未綁定 Google 帳號",
              panel.x + 290, panel.y + 186, 28, COL_CYAN);
    DrawTextL(signedIn ? "進度/貨幣/收藏/符文會同步到 Google 帳號，換裝置登入自動抓回"
                       : "綁定後換裝置登入即可抓回進度，不怕電腦壞掉紀錄消失",
              panel.x + 70, panel.y + 275, 27, FadeC(WHITE, 0.88f));
    if (!authStatus.empty())
        DrawTextL(authStatus.c_str(), panel.x + 70, panel.y + 325, 27, COL_CYAN);
    if (!cloudStatus.empty())
        DrawTextL(cloudStatus.c_str(), panel.x + 70, panel.y + 368, 27, FadeC(WHITE, 0.8f));
    float by = panel.y + 430;
    if (authWaiting) {
        DrawTextC("等待瀏覽器登入中…（選已登入帳號或其他帳號）", VW/2, by + 16, 32, COL_GOLD);
        if (Btn3(*this, {VW/2 - 180, by + 80, 360, 64}, "取消登入", false, 30)) {
            authWaiting = false; loopback.Stop();
            authStatus = "已取消登入";
        }
    } else if (!signedIn || accessToken.empty()) {
        if (Btn3(*this, {panel.x + 70, by, 430, 78},
                 signedIn ? "重新登入同步" : "使用 Google 登入綁定", true, 34))
            StartGoogleLogin();
        if (signedIn && Btn3(*this, {panel.x + 540, by, 430, 78}, "解除綁定", false, 34)) {
            save.googleSub.clear(); save.googleEmail.clear();
            save.googleName.clear(); save.googlePicture.clear();
            accessToken.clear();
            SaveGame(save);
            authStatus = "已解除綁定（本機進度保留）";
        }
    } else {
        if (Btn3(*this, {panel.x + 70, by, 430, 78}, "立即同步雲端", true, 34)) {
            std::string err;
            cloudStatus = CloudPush(err) ? "雲端同步成功" : "雲端同步失敗：" + err;
            ShowToast(cloudStatus);
        }
        if (Btn3(*this, {panel.x + 540, by, 430, 78}, "登出", false, 34)) {
            accessToken.clear();
            authStatus = "已登出（綁定保留，下次登入自動同步）";
        }
    }
    // rename (click name field, type, Enter saves + syncs)
    Rectangle nameField{panel.x + 70, panel.y + 545, 560, 64};
    DrawRectangleRec(nameField, FadeC(BLACK, 0.5f));
    DrawRectangleLinesEx(nameField, 2.0f, editingName ? COL_CYAN : FadeC(COL_GOLD, 0.7f));
    DrawTextL(save.playerName.c_str(), nameField.x + 24, nameField.y + 14, 32, COL_PALE);
    if (editingName) {
        int ch;
        while ((ch = GetCharPressed()) != 0) {
            if (ch >= 32 && save.playerName.size() < 48) {
                // append UTF-8
                if (ch < 0x80) save.playerName += (char)ch;
                else if (ch < 0x800) {
                    save.playerName += (char)(0xC0 | (ch >> 6));
                    save.playerName += (char)(0x80 | (ch & 0x3F));
                } else {
                    save.playerName += (char)(0xE0 | (ch >> 12));
                    save.playerName += (char)(0x80 | ((ch >> 6) & 0x3F));
                    save.playerName += (char)(0x80 | (ch & 0x3F));
                }
            }
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !save.playerName.empty()) {
            size_t cut = save.playerName.size() - 1;
            while (cut > 0 && (save.playerName[cut] & 0xC0) == 0x80) cut--;
            save.playerName = save.playerName.substr(0, cut);
        }
        if (IsKeyPressed(KEY_ENTER)) {
            editingName = false;
            if (save.playerName.empty()) save.playerName = "阿柚";
            SaveGame(save);
            if (!accessToken.empty()) { std::string err; CloudPush(err); }
            ShowToast("名稱已儲存");
        }
    }
    if (Btn3(*this, {panel.x + 660, panel.y + 545, 310, 64},
             editingName ? "按 Enter 儲存" : "改名稱", false, 30))
        editingName = !editingName;
    DrawTextL("ESC 返回", 44, VH - 58, 26, FadeC(WHITE, 0.85f));
    if (IsKeyPressed(KEY_ESCAPE) && !editingName) Go(Screen::Lobby);
}
