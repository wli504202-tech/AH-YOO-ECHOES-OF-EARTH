#include "mods.h"
#include "json.h"
#include "save.h"
#include "raylib.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;

std::string ModsRootUser() { return SaveDirPath() + "/mods"; }

std::string ReadTextFile(const std::string& path, bool* ok) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { if (ok) *ok = false; return ""; }
    std::stringstream ss; ss << in.rdbuf();
    if (ok) *ok = true;
    return ss.str();
}
static std::string Lower(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}
static std::string Ext(const fs::path& p) { return Lower(p.extension().string()); }
static bool IsAudio(const fs::path& p) {
    std::string e = Ext(p);
    return e == ".mp3" || e == ".ogg" || e == ".wav" || e == ".flac";
}
static bool IsImage(const fs::path& p) {
    std::string e = Ext(p);
    return e == ".png" || e == ".jpg" || e == ".jpeg" || e == ".webp";
}
static std::string FirstFile(const fs::path& dir, const std::vector<std::string>& names) {
    for (auto& n : names) {
        fs::path p = dir / n;
        std::error_code ec;
        if (fs::is_regular_file(p, ec)) return p.string();
    }
    return "";
}

// ---- song.json -------------------------------------------------------------
bool ParseSongJson(const std::string& path, ModSong& meta,
                   std::vector<Note>* notes, std::string& err) {
    bool ok = false;
    std::string text = ReadTextFile(path, &ok);
    if (!ok) { err = "讀不到 song.json：" + path; return false; }
    Json root;
    if (!ParseJson(text, root, err)) { err = "song.json 格式錯誤：" + err; return false; }
    if (root.type != Json::Obj) { err = "song.json 根目錄必須是物件 {}"; return false; }
    if (!root.GetStr("name").empty()) meta.name = root.GetStr("name");
    if (!root.GetStr("song").empty() && meta.name.empty()) meta.name = root.GetStr("song");
    if (!root.GetStr("author").empty()) meta.author = root.GetStr("author");
    if (!root.GetStr("artist").empty() && meta.author.empty()) meta.author = root.GetStr("artist");
    if (!root.GetStr("difficulty").empty()) meta.difficulty = root.GetStr("difficulty");
    double bpm = root.GetNum("bpm", 0);
    if (bpm > 0) meta.bpm = bpm;
    double dur = root.GetNum("duration", 0);
    if (dur > 0) meta.duration = dur;
    double offset = root.GetNum("offset", 0);
    const Json* arr = root.Find("notes");
    if (!arr) arr = root.Find("chart");
    if (!arr || arr->type != Json::Arr) {
        if (notes) { err = "song.json 缺少 notes 陣列"; return false; }
        return true;  // metadata-only scan tolerates it, warning set by caller
    }
    if (notes) {
        notes->clear();
        for (const Json& n : arr->arr) {
            Note note;
            if (n.type == Json::Obj) {
                note.time = n.GetNum("time", n.GetNum("t", 0)) + offset;
                note.dir = (int)n.GetNum("dir", n.GetNum("direction", 0));
                note.type = NoteTypeFromName(n.GetStr("type", "TAP"));
                note.duration = n.GetNum("duration", n.GetNum("length", 0));
                note.burstCount = (int)n.GetNum("burst", n.GetNum("burstCount", 1));
            } else if (n.type == Json::Arr && n.arr.size() >= 2) {
                // [time, dir, "TYPE"?, duration?, burst?]
                note.time = n.arr[0].num + offset;
                note.dir = (int)n.arr[1].num;
                if (n.arr.size() > 2 && n.arr[2].type == Json::Str)
                    note.type = NoteTypeFromName(n.arr[2].str);
                if (n.arr.size() > 3) note.duration = n.arr[3].num;
                if (n.arr.size() > 4) note.burstCount = (int)n.arr[4].num;
            } else continue;
            note.dir = ((note.dir % 8) + 8) % 8;
            if (note.burstCount < 1) note.burstCount = 1;
            if (note.time >= 0) notes->push_back(note);
        }
        std::sort(notes->begin(), notes->end(),
                  [](const Note& a, const Note& b) { return a.time < b.time; });
        if (notes->empty()) { err = "song.json 的 notes 是空的"; return false; }
        if (meta.duration <= 0)
            meta.duration = notes->back().time + notes->back().duration + 2.0;
    }
    return true;
}

// ---- mod scanning ----------------------------------------------------------
static bool FillSongDir(const fs::path& dir, const std::string& fallbackName,
                        const std::string& modAuthor, ModSong& song, std::string& warn) {
    std::error_code ec;
    fs::path chart = dir / "song.json";
    if (!fs::is_regular_file(chart, ec)) return false;
    song = ModSong{};
    song.dir = dir.string();
    song.chartPath = chart.string();
    song.name = fallbackName;
    song.author = modAuthor;
    song.picturePath = FirstFile(dir, {"picture.png", "picture.jpg", "picture.jpeg",
                                       "cover.png", "cover.jpg", "icon.png"});
    if (song.picturePath.empty())
        for (auto& e : fs::directory_iterator(dir, ec))
            if (e.is_regular_file(ec) && IsImage(e.path())) { song.picturePath = e.path().string(); break; }
    for (auto& e : fs::directory_iterator(dir, ec))
        if (e.is_regular_file(ec) && IsAudio(e.path())) { song.audioPath = e.path().string(); break; }
    song.luaPath = FirstFile(dir, {"script.lua", "main.lua", "mod.lua"});
    song.hasLua = !song.luaPath.empty();
    std::string err;
    if (!ParseSongJson(song.chartPath, song, nullptr, err)) {
        warn += song.name + "：" + err + "；";
        return false;
    }
    if (song.audioPath.empty()) warn += song.name + "：找不到音樂檔（mp3/ogg/wav）；";
    if (song.picturePath.empty()) warn += song.name + "：找不到 picture.png；";
    return true;
}

bool LoadModInfo(const std::string& dir, ModInfo& out, std::string& err) {
    std::error_code ec;
    fs::path root(dir);
    if (!fs::is_directory(root, ec)) { err = "不是資料夾：" + dir; return false; }
    out = ModInfo{};
    out.dir = dir;
    out.name = root.filename().string();
    out.author = "unknown";
    out.iconPath = FirstFile(root, {"icon.png", "icon.jpg", "icon.jpeg", "cover.png"});
    std::string gj = FirstFile(root, {"game.json", "mod.json"});
    if (!gj.empty()) {
        Json j; std::string jerr;
        if (ParseJson(ReadTextFile(gj), j, jerr)) {
            if (!j.GetStr("name").empty()) out.name = j.GetStr("name");
            if (!j.GetStr("title").empty() && j.GetStr("name").empty()) out.name = j.GetStr("title");
            out.desc = j.GetStr("description", j.GetStr("desc"));
            if (!j.GetStr("author").empty()) out.author = j.GetStr("author");
            if (!j.GetStr("creator").empty() && j.GetStr("author").empty())
                out.author = j.GetStr("creator");
        } else out.warning += "game.json 格式錯誤：" + jerr + "；";
    } else out.warning += "缺少 game.json，使用資料夾名稱；";
    if (out.iconPath.empty()) out.warning += "缺少 icon.png；";

    // song folders: mod/<song>/, songs/<song>/, direct subfolders, flat root
    std::vector<fs::path> containers;
    for (const char* c : {"mod", "songs", "song"})
        if (fs::is_directory(root / c, ec)) containers.push_back(root / c);
    containers.push_back(root);
    for (auto& cont : containers) {
        std::vector<fs::path> subs;
        for (auto& e : fs::directory_iterator(cont, ec))
            if (e.is_directory(ec)) subs.push_back(e.path());
        std::sort(subs.begin(), subs.end());
        for (auto& sub : subs) {
            ModSong s;
            if (FillSongDir(sub, sub.filename().string(), out.author, s, out.warning))
                out.songs.push_back(s);
        }
        if (!out.songs.empty() && cont != root) break;
    }
    if (out.songs.empty()) {  // flat variant: song.json in mod root
        ModSong s;
        if (FillSongDir(root, out.name, out.author, s, out.warning)) out.songs.push_back(s);
    }
    if (out.songs.empty()) {
        err = "找不到任何歌曲（需要 mod/音樂名稱/song.json）";
        return false;
    }
    return true;
}

std::vector<ModInfo> ScanMods(const std::vector<std::string>& roots) {
    std::vector<ModInfo> mods;
    std::vector<std::string> seen;
    for (auto& root : roots) {
        std::error_code ec;
        if (!fs::is_directory(root, ec)) continue;
        std::vector<fs::path> subs;
        for (auto& e : fs::directory_iterator(root, ec))
            if (e.is_directory(ec)) subs.push_back(e.path());
        std::sort(subs.begin(), subs.end());
        for (auto& sub : subs) {
            ModInfo m; std::string err;
            if (LoadModInfo(sub.string(), m, err)) {
                std::error_code ec2;
                std::string canon = fs::weakly_canonical(fs::absolute(sub, ec2), ec2).string();
                bool dup = false;
                for (auto& s : seen) if (s == canon) dup = true;
                if (!dup) { seen.push_back(canon); mods.push_back(m); }
            }
        }
    }
    return mods;
}

// ---- zip extraction (stored + deflate, zip-slip guarded) -------------------
static unsigned Rd16(const unsigned char* p) { return p[0] | (p[1] << 8); }
static unsigned Rd32(const unsigned char* p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned)p[3] << 24);
}
static unsigned Crc32(const unsigned char* data, size_t len) {
    static unsigned table[256];
    static bool init = false;
    if (!init) {
        for (unsigned i = 0; i < 256; i++) {
            unsigned c = i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        init = true;
    }
    unsigned c = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) c = table[(c ^ data[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}
bool ExtractZip(const std::string& zipPath, const std::string& destDir, std::string& err) {
    std::ifstream in(zipPath, std::ios::binary);
    if (!in) { err = "讀不到 ZIP 檔案"; return false; }
    std::vector<unsigned char> buf((std::istreambuf_iterator<char>(in)),
                                   std::istreambuf_iterator<char>());
    if (buf.size() < 22) { err = "ZIP 檔案太小或損壞"; return false; }
    // find End Of Central Directory
    size_t eocd = std::string::npos;
    for (size_t i = buf.size() - 22;; i--) {
        if (Rd32(&buf[i]) == 0x06054b50) { eocd = i; break; }
        if (i == 0) break;
    }
    if (eocd == std::string::npos) { err = "不是有效的 ZIP（找不到目錄）"; return false; }
    unsigned count = Rd16(&buf[eocd + 10]);
    size_t cd = Rd32(&buf[eocd + 16]);
    std::error_code ec;
    fs::create_directories(destDir, ec);
    fs::path destAbs = fs::weakly_canonical(fs::absolute(destDir, ec), ec);
    int extracted = 0;
    for (unsigned i = 0; i < count; i++) {
        if (cd + 46 > buf.size() || Rd32(&buf[cd]) != 0x02014b50) {
            err = "ZIP 目錄損壞"; return false;
        }
        unsigned method = Rd16(&buf[cd + 10]);
        unsigned crc = Rd32(&buf[cd + 16]);
        unsigned compSize = Rd32(&buf[cd + 20]);
        unsigned rawSize = Rd32(&buf[cd + 24]);
        unsigned nameLen = Rd16(&buf[cd + 28]);
        unsigned extraLen = Rd16(&buf[cd + 30]);
        unsigned commentLen = Rd16(&buf[cd + 32]);
        unsigned localOff = Rd32(&buf[cd + 42]);
        std::string name((const char*)&buf[cd + 46], nameLen);
        cd += 46 + nameLen + extraLen + commentLen;
        std::replace(name.begin(), name.end(), '\\', '/');
        if (name.empty() || name.back() == '/') continue;  // directory entry
        fs::path out = fs::weakly_canonical(destAbs / name, ec);
        std::string outStr = out.string(), destStr = destAbs.string();
        if (outStr.rfind(destStr, 0) != 0) { err = "ZIP 含不安全路徑：" + name; return false; }
        if (rawSize > 512u * 1024 * 1024) { err = "ZIP 內檔案過大：" + name; return false; }
        if (localOff + 30 > buf.size() || Rd32(&buf[localOff]) != 0x04034b50) {
            err = "ZIP 本地標頭損壞：" + name; return false;
        }
        size_t dataOff = localOff + 30 + Rd16(&buf[localOff + 26]) + Rd16(&buf[localOff + 28]);
        if (dataOff + compSize > buf.size()) { err = "ZIP 資料不完整：" + name; return false; }
        std::vector<unsigned char> data;
        if (method == 0) {
            data.assign(buf.begin() + dataOff, buf.begin() + dataOff + compSize);
        } else if (method == 8) {
            int outSize = 0;
            unsigned char* dec = DecompressData(&buf[dataOff], (int)compSize, &outSize);
            if (!dec || outSize != (int)rawSize) {
                if (dec) MemFree(dec);
                err = "ZIP 解壓失敗：" + name; return false;
            }
            data.assign(dec, dec + outSize);
            MemFree(dec);
        } else { err = "不支援的 ZIP 壓縮方式（method " + std::to_string(method) + "）"; return false; }
        if (Crc32(data.data(), data.size()) != crc) { err = "ZIP 校驗失敗：" + name; return false; }
        fs::create_directories(out.parent_path(), ec);
        std::ofstream o(out, std::ios::binary);
        if (!o) { err = "無法寫入：" + out.string(); return false; }
        o.write((const char*)data.data(), data.size());
        extracted++;
    }
    if (extracted == 0) { err = "ZIP 裡沒有檔案"; return false; }
    return true;
}

// ---- install ---------------------------------------------------------------
static fs::path FindModRoot(const fs::path& dir) {
    std::error_code ec;
    ModInfo m; std::string err;
    if (LoadModInfo(dir.string(), m, err)) return dir;
    // single top-level folder?
    std::vector<fs::path> subs;
    for (auto& e : fs::directory_iterator(dir, ec))
        if (e.is_directory(ec)) subs.push_back(e.path());
    for (auto& s : subs)
        if (LoadModInfo(s.string(), m, err)) return s;
    return dir;
}
bool InstallMod(const std::string& srcPath, const std::string& destRoot,
                std::string& msg, std::string& installedDir) {
    std::error_code ec;
    fs::path src(srcPath);
    fs::create_directories(destRoot, ec);
    fs::path staging = fs::path(destRoot) / ".installing_tmp";
    fs::remove_all(staging, ec);
    fs::create_directories(staging, ec);
    auto cleanup = [&]() { fs::remove_all(staging, ec); };
    std::string err;
    if (fs::is_regular_file(src, ec)) {
        if (Ext(src) != ".zip") { cleanup(); msg = "只支援 .zip 檔案或模組資料夾"; return false; }
        if (!ExtractZip(srcPath, staging.string(), err)) {
            cleanup(); msg = "解壓失敗：" + err; return false;
        }
    } else if (fs::is_directory(src, ec)) {
        fs::copy(src, staging, fs::copy_options::recursive, ec);
        if (ec) { cleanup(); msg = "複製資料夾失敗：" + ec.message(); return false; }
    } else { cleanup(); msg = "找不到要安裝的檔案/資料夾"; return false; }

    fs::path modRoot = FindModRoot(staging);
    ModInfo info;
    if (!LoadModInfo(modRoot.string(), info, err)) {
        cleanup();
        msg = "這不是有效的模組：" + err + "（結構請看 MODDING.md）";
        return false;
    }
    std::string folder = info.name;
    for (auto& c : folder)
        if (std::string("\\/:*?\"<>|").find(c) != std::string::npos) c = '_';
    if (folder.empty() || folder == "." || folder == "..") folder = "mod";
    fs::path dest = fs::path(destRoot) / folder;
    bool updating = fs::exists(dest, ec);
    if (updating) fs::remove_all(dest, ec);
    if (modRoot == staging) {
        fs::rename(staging, dest, ec);
        if (ec) {  // cross-device fallback
            fs::copy(staging, dest, fs::copy_options::recursive, ec);
            cleanup();
        }
    } else {
        fs::rename(modRoot, dest, ec);
        if (ec) {
            fs::copy(modRoot, dest, fs::copy_options::recursive, ec);
        }
        cleanup();
    }
    if (!fs::is_directory(dest, ec)) { msg = "安裝失敗：無法建立模組資料夾"; return false; }
    installedDir = dest.string();
    msg = std::string(updating ? "模組更新成功：" : "安裝成功：") + info.name +
          "（" + std::to_string(info.songs.size()) + " 首歌曲）";
    if (!info.warning.empty()) msg += " 提醒：" + info.warning;
    return true;
}

std::string JsonEscape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"') o += "\\\"";
        else if (c == '\\') o += "\\\\";
        else if (c == '\n') o += "\\n";
        else o += c;
    }
    return o;
}
bool WriteSongJson(const std::string& path, const ModSong& meta,
                   const std::vector<Note>& notes, std::string& err) {
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    std::string tmp = path + ".tmp";
    {
        std::ofstream o(tmp, std::ios::binary);
        if (!o) { err = "無法寫入 " + path; return false; }
        o << "{\n  \"name\": \"" << JsonEscape(meta.name) << "\",\n"
          << "  \"author\": \"" << JsonEscape(meta.author) << "\",\n"
          << "  \"bpm\": " << meta.bpm << ",\n"
          << "  \"difficulty\": \"" << JsonEscape(meta.difficulty) << "\",\n"
          << "  \"duration\": " << meta.duration << ",\n  \"notes\": [\n";
        for (size_t i = 0; i < notes.size(); i++) {
            const Note& n = notes[i];
            o << "    {\"time\": " << n.time << ", \"dir\": " << n.dir
              << ", \"type\": \"" << NoteTypeName(n.type) << "\"";
            if (n.duration > 0) o << ", \"duration\": " << n.duration;
            if (n.type == NoteType::Burst) o << ", \"count\": " << n.burstCount;
            o << "}" << (i + 1 < notes.size() ? "," : "") << "\n";
        }
        o << "  ]\n}\n";
        if (!o.good()) { err = "寫入 song.json 失敗"; return false; }
    }
    fs::rename(tmp, path, ec);
    if (ec) { err = "儲存 song.json 失敗：" + ec.message(); return false; }
    return true;
}
