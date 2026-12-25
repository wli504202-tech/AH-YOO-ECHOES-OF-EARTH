#pragma once
#include <map>
#include <string>
#include <vector>

// Local save with backup + checksum corruption protection.
// Stored outside the install dir: %APPDATA%/AHYOO/EchoesOfEarth on Windows,
// ~/.local/share/ahyoo-echoes-of-earth on Linux (override: AHYOO_SAVE_DIR).
struct SaveData {
    // settings
    int resolutionIndex = 1;   // 0=720p 1=1080p 2=1440p 3=2160p
    bool fullscreen = false;
    int fpsCap = 60;           // 30/60/120
    int quality = 2;           // 0 low 1 mid 2 high 3 ultra
    float volMaster = 0.9f, volBgm = 0.8f, volSong = 1.0f, volSfx = 0.9f;
    float volUi = 0.9f, volJudge = 0.9f, volVoice = 0.9f;
    int judgeOffsetMs = 0;
    float noteSpeed = 6.5f;
    bool vsync = true;
    float mouseSens = 1.0f, uiScale = 1.0f;
    int language = 0;          // 0=繁體中文 1=English
    // key bindings: 8 directions (W E D C X Z A Q), SKY, pause (raylib key codes)
    int keys[10] = {87, 69, 68, 67, 88, 90, 65, 81, 32, 80};
    // progress
    long currency = 500;       // coins （金幣）
    long diamonds = 60;        // diamonds （鑽石）, starter grant on migration
    std::string playerName = "阿柚";
    std::string avatarPath;    // custom avatar image path (optional)
    // Google account binding (profile only; access token is session-only)
    std::string googleSub, googleEmail, googleName, googlePicture;
    std::string equippedCursor = "cursor_stellar";
    std::string equippedEffect = "effect_gold";
    std::string equippedSymbol = "symbol_star";
    std::map<std::string, int> runeLevels;       // rune id -> 0..7
    std::vector<std::string> equippedRunes;      // up to 3 rune ids
    std::map<std::string, int> inventory;        // consumables e.g. coin_pile
    long cloudRev = 0;
    bool economyTampered = false;  // runtime flag, not serialized
    std::string economyWarning;
    int playerLevel = 1;
    long totalPlaySec = 0;
    int playCount = 0;
    std::map<std::string, long> bestScore;     // songId+difficulty -> score
    std::map<std::string, int>  bestCombo;
    std::map<std::string, bool> owned;         // shop item id -> owned
    std::map<std::string, bool> achievements;
    std::map<std::string, bool> claimed;    // missions / season rewards
    std::map<std::string, bool> storyRead;
    bool chapter1Cleared = false;
    std::string lastPlayDate;               // YYYY-MM-DD for daily missions
    int playsToday = 0, perfectToday = 0, maxComboToday = 0, modPlaysToday = 0;
    int modPlayCount = 0, totalPerfect = 0;
};

std::string SaveDirPath();
bool SaveGame(const SaveData& s);
bool LoadGame(SaveData& s);   // falls back to backup on corruption
