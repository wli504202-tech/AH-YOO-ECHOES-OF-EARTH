#pragma once
#include "save.h"
#include <cmath>
#include <string>
#include <vector>

// Dual-currency economy (coins + diamonds), shop catalog, runes.
// Every balance change goes through AddCoins/AddDiamonds so validation and
// cloud sync see one ledger path. Caps reject tampered values such as
// 99999999 / inf / everything-unlocked.
static const long kCoinCap = 10000000L;      // 99999999 is rejected
static const long kDiamondCap = 100000L;
static const long kChestCostDiamonds = 30;

struct CatalogItem {
    const char* id; const char* name; const char* en; const char* category;
    long price; const char* desc;
};
static const CatalogItem kShopCatalog[] = {
    {"cursor_stellar", "星芒之羽", "STELLAR FEATHER", "cursor", 800, "金色星芒滑鼠皮膚"},
    {"cursor_azure",   "蒼藍極光", "AZURE AURORA", "cursor", 1200, "蒼藍極光滑鼠皮膚"},
    {"cursor_scarlet", "緋櫻星塵", "SCARLET STARDUST", "cursor", 1200, "緋櫻星塵滑鼠皮膚"},
    {"effect_violet",  "紫夜軌跡", "VIOLET TRAIL", "effect", 600, "紫色判定特效"},
    {"effect_gold",    "金曜迴響", "GOLDEN ECHO", "effect", 600, "金色判定特效"},
    {"effect_teal",    "碧海回廊", "TEAL CORRIDOR", "effect", 600, "碧海判定特效"},
    {"symbol_star",    "星環符號", "STAR RING SYMBOL", "symbol", 500, "判定門星環符號圖片"},
    {"symbol_moon",    "月牙符號", "MOON SYMBOL", "symbol", 500, "判定門月牙符號圖片"},
    {"symbol_heart",   "心之符號", "HEART SYMBOL", "symbol", 500, "判定門心形符號圖片"},
    {"expansion_stellar", "星海擴充包", "STELLAR EXPANSION", "expansion", 3000,
     "擴充包：解鎖星芒滑鼠+金曜特效+星環符號"},
    {"coin_pile",      "金幣堆", "COIN PILE", "item", 0, "使用後獲得 5000 金幣（寶箱獎勵）"},
};
static const int kShopCatalogCount = (int)(sizeof(kShopCatalog) / sizeof(kShopCatalog[0]));

inline const CatalogItem* FindShopItem(const std::string& id) {
    for (int i = 0; i < kShopCatalogCount; i++)
        if (id == kShopCatalog[i].id) return &kShopCatalog[i];
    return nullptr;
}
// Legacy v0.2 shop ids stay owned (they were real purchases).
inline bool IsKnownOwnedId(const std::string& id) {
    if (FindShopItem(id)) return true;
    static const char* legacy[] = {"cursor_star", "note_moon", "ring_gold",
                                   "nameplate_astra", "bg_nebula", "fx_burst"};
    for (auto l : legacy) if (id == l) return true;
    return false;
}

struct RuneDef { const char* id; const char* name; const char* effect; };
static const RuneDef kRunes[] = {
    {"rune_coin",    "金幣符文", "演奏金幣獎勵 +5%/級"},
    {"rune_diamond", "鑽石符文", "演奏後鑽石掉落機率 +2%/級"},
    {"rune_judge",   "判定符文", "判定窗口 +3ms/級"},
    {"rune_score",   "星光符文", "演奏金幣與經驗 +2%/級"},
};
static const int kRuneCount = 4;
// User's numeral style: I II III IIII V VI VII (max level 7)
inline const char* RuneRoman(int level) {
    static const char* r[] = {"-", "I", "II", "III", "IIII", "V", "VI", "VII"};
    if (level < 0) level = 0; if (level > 7) level = 7;
    return r[level];
}
inline int EquippedRuneLevel(const SaveData& s, const std::string& id) {
    int lvl = 0;
    for (auto& e : s.equippedRunes) if (e == id) {
        auto it = s.runeLevels.find(id);
        if (it != s.runeLevels.end()) lvl = it->second;
    }
    return lvl < 0 ? 0 : (lvl > 7 ? 7 : lvl);
}

// Returns false (and explains) when a value looks tampered; clamps to safe range.
inline bool ValidateEconomy(SaveData& s, std::string& why) {
    bool ok = true;
    if (s.currency < 0 || s.currency > kCoinCap) {
        why = "金幣數值異常，已回復到安全範圍";
        s.currency = s.currency < 0 ? 0 : kCoinCap; ok = false;
    }
    if (s.diamonds < 0 || s.diamonds > kDiamondCap) {
        why = "鑽石數值異常，已回復到安全範圍";
        s.diamonds = s.diamonds < 0 ? 0 : kDiamondCap; ok = false;
    }
    int ownedCount = 0;
    for (auto it = s.owned.begin(); it != s.owned.end();) {
        if (it->second && !IsKnownOwnedId(it->first)) {
            why = "發現未知解鎖項目，已移除";
            it = s.owned.erase(it); ok = false;
        } else { if (it->second) ownedCount++; ++it; }
    }
    for (auto& kv : s.runeLevels) {
        if (kv.second < 0 || kv.second > 7) {
            why = "符文等級異常，已修正為最高 VII";
            kv.second = kv.second < 0 ? 0 : 7; ok = false;
        }
    }
    for (auto& kv : s.inventory) {
        if (kv.second < 0 || kv.second > 999) { kv.second = 0; ok = false;
            why = "道具數量異常，已修正"; }
    }
    if (s.playerLevel < 1 || s.playerLevel > 999) { s.playerLevel = 1; ok = false; }
    return ok;
}
inline bool AddCoins(SaveData& s, long delta, std::string& why) {
    long next = s.currency + delta;
    if (next < 0) { why = "金幣不足"; return false; }
    if (next > kCoinCap) { why = "金幣已達上限"; next = kCoinCap; }
    s.currency = next; return true;
}
inline bool AddDiamonds(SaveData& s, long delta, std::string& why) {
    long next = s.diamonds + delta;
    if (next < 0) { why = "鑽石不足"; return false; }
    if (next > kDiamondCap) { why = "鑽石已達上限"; next = kDiamondCap; }
    s.diamonds = next; return true;
}
inline void GrantOwned(SaveData& s, const std::string& id) {
    s.owned[id] = true;
    if (id == "expansion_stellar") {
        s.owned["cursor_stellar"] = true;
        s.owned["effect_gold"] = true;
        s.owned["symbol_star"] = true;
    }
}
