#include "save.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;

std::string SaveDirPath() {
    if (const char* env = std::getenv("AHYOO_SAVE_DIR")) return env;
#ifdef _WIN32
    const char* app = std::getenv("APPDATA");
    std::string base = app ? app : ".";
    return base + "/AHYOO/EchoesOfEarth";
#else
    const char* home = std::getenv("HOME");
    std::string base = home ? home : ".";
    return base + "/.local/share/ahyoo-echoes-of-earth";
#endif
}
static unsigned long long Checksum(const std::string& s) {
    unsigned long long h = 1469598103934665603ULL;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
    return h;
}
static std::string Serialize(const SaveData& s) {
    std::ostringstream o;
    o << "version=3\n";
    o << "resolutionIndex=" << s.resolutionIndex << "\nfullscreen=" << (s.fullscreen?1:0)
      << "\nfpsCap=" << s.fpsCap << "\nquality=" << s.quality
      << "\nvolMaster=" << s.volMaster << "\nvolBgm=" << s.volBgm
      << "\nvolSong=" << s.volSong << "\nvolSfx=" << s.volSfx
      << "\nvolUi=" << s.volUi << "\nvolJudge=" << s.volJudge
      << "\nvolVoice=" << s.volVoice << "\nvsync=" << (s.vsync?1:0)
      << "\nmouseSens=" << s.mouseSens << "\nuiScale=" << s.uiScale
      << "\nlanguage=" << s.language
      << "\njudgeOffsetMs=" << s.judgeOffsetMs << "\nnoteSpeed=" << s.noteSpeed
      << "\ncurrency=" << s.currency << "\nplayerLevel=" << s.playerLevel
      << "\ntotalPlaySec=" << s.totalPlaySec << "\nplayCount=" << s.playCount
      << "\nchapter1Cleared=" << (s.chapter1Cleared?1:0)
      << "\nlastPlayDate=" << s.lastPlayDate
      << "\nplaysToday=" << s.playsToday << "\nperfectToday=" << s.perfectToday
      << "\nmaxComboToday=" << s.maxComboToday << "\nmodPlaysToday=" << s.modPlaysToday
      << "\nmodPlayCount=" << s.modPlayCount << "\ntotalPerfect=" << s.totalPerfect
      << "\ndiamonds=" << s.diamonds << "\nplayerName=" << s.playerName
      << "\navatarPath=" << s.avatarPath
      << "\ngoogleSub=" << s.googleSub << "\ngoogleEmail=" << s.googleEmail
      << "\ngoogleName=" << s.googleName << "\ngooglePicture=" << s.googlePicture
      << "\nequippedCursor=" << s.equippedCursor
      << "\nequippedEffect=" << s.equippedEffect
      << "\nequippedSymbol=" << s.equippedSymbol
      << "\ncloudRev=" << s.cloudRev << "\n";
    for (auto& kv : s.runeLevels) o << "rune." << kv.first << "=" << kv.second << "\n";
    for (size_t i = 0; i < s.equippedRunes.size() && i < 3; i++)
        o << "equippedRune." << i << "=" << s.equippedRunes[i] << "\n";
    for (auto& kv : s.inventory) o << "inv." << kv.first << "=" << kv.second << "\n";
    for (int i = 0; i < 10; i++) o << "key." << i << "=" << s.keys[i] << "\n";
    for (auto& kv : s.bestScore) o << "bestScore." << kv.first << "=" << kv.second << "\n";
    for (auto& kv : s.bestCombo) o << "bestCombo." << kv.first << "=" << kv.second << "\n";
    for (auto& kv : s.owned) if (kv.second) o << "owned." << kv.first << "=1\n";
    for (auto& kv : s.achievements) if (kv.second) o << "ach." << kv.first << "=1\n";
    for (auto& kv : s.claimed) if (kv.second) o << "claimed." << kv.first << "=1\n";
    for (auto& kv : s.storyRead) if (kv.second) o << "story." << kv.first << "=1\n";
    return o.str();
}
static bool Parse(const std::string& body, SaveData& s) {
    std::istringstream in(body);
    std::string line; bool sawVersion = false; int version = 0;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        try {
            if (k == "version") { sawVersion = true; version = std::stoi(v); }
            else if (k == "resolutionIndex") s.resolutionIndex = std::stoi(v);
            else if (k == "fullscreen") s.fullscreen = v == "1";
            else if (k == "fpsCap") s.fpsCap = std::stoi(v);
            else if (k == "quality") s.quality = std::stoi(v);
            else if (k == "volMaster") s.volMaster = std::stof(v);
            else if (k == "volBgm") s.volBgm = std::stof(v);
            else if (k == "volSong") s.volSong = std::stof(v);
            else if (k == "volSfx") s.volSfx = std::stof(v);
            else if (k == "judgeOffsetMs") s.judgeOffsetMs = std::stoi(v);
            else if (k == "noteSpeed") s.noteSpeed = std::stof(v);
            else if (k == "currency") s.currency = std::stol(v);
            else if (k == "playerLevel") s.playerLevel = std::stoi(v);
            else if (k == "totalPlaySec") s.totalPlaySec = std::stol(v);
            else if (k == "playCount") s.playCount = std::stoi(v);
            else if (k == "volUi") s.volUi = std::stof(v);
            else if (k == "volJudge") s.volJudge = std::stof(v);
            else if (k == "volVoice") s.volVoice = std::stof(v);
            else if (k == "vsync") s.vsync = v == "1";
            else if (k == "mouseSens") s.mouseSens = std::stof(v);
            else if (k == "uiScale") s.uiScale = std::stof(v);
            else if (k == "language") s.language = std::stoi(v);
            else if (k == "lastPlayDate") s.lastPlayDate = v;
            else if (k == "playsToday") s.playsToday = std::stoi(v);
            else if (k == "perfectToday") s.perfectToday = std::stoi(v);
            else if (k == "maxComboToday") s.maxComboToday = std::stoi(v);
            else if (k == "modPlaysToday") s.modPlaysToday = std::stoi(v);
            else if (k == "modPlayCount") s.modPlayCount = std::stoi(v);
            else if (k == "totalPerfect") s.totalPerfect = std::stoi(v);
            else if (k.rfind("key.", 0) == 0) {
                int i = std::stoi(k.substr(4));
                if (i >= 0 && i < 10) s.keys[i] = std::stoi(v);
            }
            else if (k == "chapter1Cleared") s.chapter1Cleared = v == "1";
            else if (k.rfind("bestScore.", 0) == 0) s.bestScore[k.substr(10)] = std::stol(v);
            else if (k.rfind("bestCombo.", 0) == 0) s.bestCombo[k.substr(10)] = std::stoi(v);
            else if (k.rfind("owned.", 0) == 0) s.owned[k.substr(6)] = v == "1";
            else if (k.rfind("ach.", 0) == 0) s.achievements[k.substr(4)] = v == "1";
            else if (k.rfind("claimed.", 0) == 0) s.claimed[k.substr(8)] = v == "1";
            else if (k.rfind("story.", 0) == 0) s.storyRead[k.substr(6)] = v == "1";
            else if (k == "diamonds") s.diamonds = std::stol(v);
            else if (k == "playerName") s.playerName = v;
            else if (k == "avatarPath") s.avatarPath = v;
            else if (k == "googleSub") s.googleSub = v;
            else if (k == "googleEmail") s.googleEmail = v;
            else if (k == "googleName") s.googleName = v;
            else if (k == "googlePicture") s.googlePicture = v;
            else if (k == "equippedCursor") s.equippedCursor = v;
            else if (k == "equippedEffect") s.equippedEffect = v;
            else if (k == "equippedSymbol") s.equippedSymbol = v;
            else if (k == "cloudRev") s.cloudRev = std::stol(v);
            else if (k.rfind("rune.", 0) == 0) s.runeLevels[k.substr(5)] = std::stoi(v);
            else if (k.rfind("equippedRune.", 0) == 0) {
                int i = std::stoi(k.substr(13));
                if ((int)s.equippedRunes.size() <= i) s.equippedRunes.resize(i + 1);
                s.equippedRunes[i] = v;
            }
            else if (k.rfind("inv.", 0) == 0) s.inventory[k.substr(4)] = std::stoi(v);
        } catch (...) { return false; }
    }
    if (!sawVersion) return false;
    if (version < 3) {
        // v0.2 display settings could crop/zoom the game unrecoverably on
        // some Windows machines. Reset display only; progress is kept.
        s.resolutionIndex = 1; s.fullscreen = false; s.uiScale = 1.0f;
    }
    if (s.resolutionIndex < 0 || s.resolutionIndex > 3) s.resolutionIndex = 1;
    if (s.uiScale < 0.8f || s.uiScale > 1.3f) s.uiScale = 1.0f;
    return true;
}
static bool LoadFile(const std::string& path, SaveData& s) {
    std::ifstream in(path);
    if (!in) return false;
    std::stringstream ss; ss << in.rdbuf();
    std::string all = ss.str();
    auto pos = all.rfind("\nchecksum=");
    if (pos == std::string::npos) return false;
    std::string body = all.substr(0, pos + 1);
    unsigned long long want = 0;
    std::string tail = all.substr(pos + 10);
    size_t used = 0;
    try { want = std::stoull(tail, &used); } catch (...) { return false; }
    for (size_t i = used; i < tail.size(); i++)
        if (tail[i] != '\n' && tail[i] != '\r') return false;  // trailing garbage = corrupt
    if (Checksum(body) != want) return false;   // corrupted
    SaveData tmp;
    if (!Parse(body, tmp)) return false;
    s = tmp;
    return true;
}
bool SaveGame(const SaveData& s) {
    std::error_code ec;
    fs::create_directories(SaveDirPath(), ec);
    std::string main = SaveDirPath() + "/save.dat";
    std::string bak  = SaveDirPath() + "/save.bak";
    std::string tmp  = SaveDirPath() + "/save.tmp";
    std::string body = Serialize(s);
    {
        std::ofstream out(tmp, std::ios::binary);
        if (!out) return false;
        out << body << "checksum=" << Checksum(body) << "\n";
        if (!out.good()) return false;
    }
    if (fs::exists(main)) fs::copy_file(main, bak, fs::copy_options::overwrite_existing, ec);
    fs::rename(tmp, main, ec);
    return !ec;
}
bool LoadGame(SaveData& s) {
    if (LoadFile(SaveDirPath() + "/save.dat", s)) return true;
    if (LoadFile(SaveDirPath() + "/save.bak", s)) return true;  // corruption fallback
    return false;
}
