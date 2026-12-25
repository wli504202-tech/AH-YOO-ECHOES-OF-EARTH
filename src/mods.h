#pragma once
#include "rhythm.h"
#include <string>
#include <vector>

// FNF-style mod system. Layout (see MODDING.md):
//   <ModName>/icon.png, game.json
//   <ModName>/mod/<SongName>/song.json, picture.png, <audio>.mp3|ogg|wav,
//                             script.lua (optional)
// Flat variants are tolerated (song.json in mod root, songs/ instead of mod/,
// song folders directly under the mod root).
struct ModSong {
    std::string name, author, difficulty = "NORMAL";
    std::string dir, chartPath, picturePath, audioPath, luaPath;
    double bpm = 0, duration = 0;   // duration 0 = unknown until audio loads
    bool hasLua = false;
};
struct ModInfo {
    std::string name, desc, author, dir, iconPath;
    std::vector<ModSong> songs;
    std::string warning;            // non-fatal problems, shown to the player
};

std::string ModsRootUser();         // <save dir>/mods (survives uninstall)
std::vector<ModInfo> ScanMods(const std::vector<std::string>& roots);
bool LoadModInfo(const std::string& dir, ModInfo& out, std::string& err);
// Install a folder or .zip into destRoot. On failure returns false + reason.
bool InstallMod(const std::string& srcPath, const std::string& destRoot,
                std::string& msg, std::string& installedDir);
// Parse song.json. notes may be null (metadata only).
bool ParseSongJson(const std::string& path, ModSong& meta,
                   std::vector<Note>* notes, std::string& err);
bool ExtractZip(const std::string& zipPath, const std::string& destDir, std::string& err);
std::string ReadTextFile(const std::string& path, bool* ok = nullptr);

// Write a chart back to mod/<song>/song.json (developer-mode editor).
bool WriteSongJson(const std::string& path, const ModSong& meta,
                   const std::vector<Note>& notes, std::string& err);
std::string JsonEscape(const std::string& s);
