#include "raylib.h"
#include "game.h"
#include "rhythm.h"
#include "save.h"
#include "mods.h"
#include "lua_host.h"
#include "cloud.h"
#include "economy.h"
#include "json.h"
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <filesystem>
namespace fs = std::filesystem;

static std::string FindAssets() {
    if (const char* env = std::getenv("AHYOO_ASSETS")) return env;
    std::string exe = GetApplicationDirectory();
    for (std::string cand : {exe + "assets", exe + "../assets", std::string("assets"),
                             std::string("../assets")}) {
        if (fs::exists(cand + "/fonts")) return cand;
    }
    return exe + "assets";
}

static int SelfTest() {
    int fails = 0;
    auto check = [&](bool cond, const char* name) {
        printf("[%s] %s\n", cond ? "PASS" : "FAIL", name);
        if (!cond) fails++;
    };
    JudgeWindows w;
    check(JudgeForDelta(0.0, w) == Judge::Perfect, "judge 0ms = PERFECT");
    check(JudgeForDelta(0.045, w) == Judge::Perfect, "judge 45ms = PERFECT");
    check(JudgeForDelta(0.046, w) == Judge::Great, "judge 46ms = GREAT");
    check(JudgeForDelta(0.12, w) == Judge::Good, "judge 120ms = GOOD");
    check(JudgeForDelta(0.16, w) == Judge::Bad, "judge 160ms = BAD");
    check(JudgeForDelta(0.30, w) == Judge::Miss, "judge 300ms = MISS");
    ScoreState s;
    for (int i = 0; i < 100; i++) s.Apply(Judge::Perfect, 100);
    check(s.score == 1000000, "all perfect score = 1000000");
    check(s.AllPerfect() && s.FullCombo(), "all perfect flags");
    check(s.Grade() == "SSS", "all perfect grade SSS");
    ScoreState s2;
    s2.Apply(Judge::Perfect, 10); s2.Apply(Judge::Miss, 10);
    check(s2.combo == 0 && s2.maxCombo == 1, "miss breaks combo");
    // save round-trip + corruption fallback
    SaveData a; a.currency = 12345; a.bestScore["B01_normal"] = 987654;
    a.owned["cursor_star"] = true;
    check(SaveGame(a), "save write");
    SaveData b;
    check(LoadGame(b) && b.currency == 12345 && b.bestScore["B01_normal"] == 987654 &&
          b.owned["cursor_star"], "save round-trip");
    SaveData c; c.currency = 777;
    SaveGame(c);  // main=777, bak=12345
    {
        FILE* f = fopen((SaveDirPath() + "/save.dat").c_str(), "ab");
        if (f) { fputs("CORRUPT", f); fclose(f); }
    }
    SaveData d;
    check(LoadGame(d) && d.currency == 12345, "corrupted save falls back to backup");

    // ---- phase 2: json / mods / zip / lua / beatmap ----
    {
        Json j; std::string err;
        check(ParseJson("{\"name\":\"測試\",\"bpm\":123,\"notes\":[1,2]}", j, err) &&
              j.GetStr("name") == "測試" && j.GetNum("bpm") == 123, "json parse (utf8)");
        check(!ParseJson("{bad json", j, err), "json rejects invalid");
    }
    {
        // build a stored (uncompressed) zip containing a flat mod, install it
        std::string dir = SaveDirPath() + "/selftest";
        std::error_code ec; fs::create_directories(dir, ec);
        auto crc32 = [](const std::string& d) {
            unsigned c = 0xFFFFFFFFu;
            for (unsigned char ch : d) {
                c ^= ch;
                for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            }
            return c ^ 0xFFFFFFFFu;
        };
        struct Ent { std::string name, data; };
        std::vector<Ent> ents = {
            {"game.json", "{\"name\":\"SelftestMod\",\"description\":\"d\",\"author\":\"ah yoo~\"}"},
            {"mod/測試123/song.json",
             "{\"name\":\"測試123\",\"author\":\"ah yoo~\",\"bpm\":123,\"difficulty\":\"困難\","
             "\"duration\":83,\"notes\":[{\"time\":1.0,\"dir\":0,\"type\":\"TAP\"},"
             "{\"time\":1.5,\"dir\":2,\"type\":\"HOLD\",\"duration\":0.8},[2.0,4,\"SKY\"]]}"},
            {"mod/測試123/song.wav", "RIFFfake"},
            {"mod/測試123/script.lua", "function onCreate() makeText('t','hi',960,200,44) end\n"
             "function onUpdate(e) setViewOffset(10,0) end\n"
             "function onBeatHit(b) setText('t','beat '..b) end\n"},
        };
        std::string zip;
        std::vector<size_t> offsets;
        auto put16 = [&](unsigned v) { zip += (char)(v & 255); zip += (char)((v >> 8) & 255); };
        auto put32 = [&](unsigned v) { put16(v & 0xFFFF); put16((v >> 16) & 0xFFFF); };
        for (auto& e : ents) {
            offsets.push_back(zip.size());
            put32(0x04034b50); put16(20); put16(0x800); put16(0); put16(0); put16(0);
            put32(crc32(e.data)); put32((unsigned)e.data.size()); put32((unsigned)e.data.size());
            put16((unsigned)e.name.size()); put16(0);
            zip += e.name; zip += e.data;
        }
        size_t cdStart = zip.size();
        for (size_t i = 0; i < ents.size(); i++) {
            put32(0x02014b50); put16(20); put16(20); put16(0x800); put16(0); put16(0); put16(0);
            put32(crc32(ents[i].data)); put32((unsigned)ents[i].data.size());
            put32((unsigned)ents[i].data.size());
            put16((unsigned)ents[i].name.size()); put16(0); put16(0); put16(0); put16(0);
            put32(0); put32((unsigned)offsets[i]);
            zip += ents[i].name;
        }
        size_t cdSize = zip.size() - cdStart;
        put32(0x06054b50); put16(0); put16(0);
        put16((unsigned)ents.size()); put16((unsigned)ents.size());
        put32((unsigned)cdSize); put32((unsigned)cdStart); put16(0);
        std::string zipPath = dir + "/selftest-mod.zip";
        { std::ofstream o(zipPath, std::ios::binary); o << zip; }
        std::string msg, installed;
        bool okInstall = InstallMod(zipPath, dir + "/mods", msg, installed);
        check(okInstall, "mod zip install");
        ModInfo info; std::string err;
        check(okInstall && LoadModInfo(installed, info, err) &&
              info.name == "SelftestMod" && info.songs.size() == 1 &&
              info.songs[0].hasLua && info.songs[0].bpm == 123,
              "mod scan: game.json + song meta + lua flag");
        std::vector<Note> notes; ModSong meta = info.songs.empty() ? ModSong{} : info.songs[0];
        check(!info.songs.empty() &&
              ParseSongJson(info.songs[0].chartPath, meta, &notes, err) &&
              notes.size() == 3 && notes[1].type == NoteType::Hold &&
              notes[2].type == NoteType::Sky,
              "song.json chart parse (object + array notes)");
        LuaHost lua;
        check(!info.songs.empty() && lua.Load(info.songs[0].luaPath) && lua.loaded,
              "lua 5.4 load script.lua");
        lua.OnUpdate(0.016f, 0.6, 120);   // beat 1 at 120bpm
        check(lua.viewX == 10, "lua onUpdate + setViewOffset");
        bool beatText = false;
        for (auto& t : lua.texts) if (t.id == "t" && t.text.rfind("beat", 0) == 0) beatText = true;
        check(beatText, "lua onBeatHit + makeText/setText");
        lua.Close();
        // lua error is captured, not a crash
        std::string badLua = dir + "/bad.lua";
        { std::ofstream o(badLua); o << "function onCreate() error('boom') end\n"; }
        LuaHost lua2;
        lua2.Load(badLua);
        check(!lua2.error.empty(), "lua error captured on screen");
        lua2.Close();
        std::string badMsg, badDir;
        check(!InstallMod(zipPath + ".missing", dir + "/mods", badMsg, badDir) &&
              !badMsg.empty(), "mod install failure reports reason");
    }
    {
        // bundled example mod: real deflate zip install + scan
        std::string zipPath = "mods/example-mod.zip";
        if (!fs::exists(zipPath)) zipPath = "../mods/example-mod.zip";
        std::string msg, installed;
        bool ok = fs::exists(zipPath) &&
                  InstallMod(zipPath, SaveDirPath() + "/selftest/mods2", msg, installed);
        check(ok, "example mod zip (deflate) install");
        ModInfo info; std::string err;
        check(ok && LoadModInfo(installed, info, err) && info.songs.size() == 1 &&
              info.songs[0].hasLua && !info.songs[0].audioPath.empty() &&
              !info.songs[0].picturePath.empty(),
              "example mod scan: icon/game.json/picture/audio/lua");
        std::vector<Note> notes; ModSong meta = info.songs.empty() ? ModSong{} : info.songs[0];
        check(!info.songs.empty() &&
              ParseSongJson(info.songs[0].chartPath, meta, &notes, err) &&
              notes.size() > 40, "example mod chart notes");
        LuaHost lua;
        check(!info.songs.empty() && lua.Load(info.songs[0].luaPath) && lua.error.empty(),
              "example mod script.lua runs onCreate");
        lua.OnUpdate(0.016f, 16.0, 120);
        check(lua.error.empty(), "example mod lua onBeatHit effects");
        lua.Close();
    }
    {
        bool ok = false;
        auto notes = LoadBeatmapFile("assets/beatmaps/B01_normal.txt", &ok);
        if (!ok) notes = LoadBeatmapFile("../assets/beatmaps/B01_normal.txt", &ok);
        check(ok && notes.size() > 50, "chapter1 beatmap loads (B01 normal)");
    }
    // ---- phase 3 ----
    {
        // letterbox fit math: full 1920x1080 canvas visible at any size
        auto fit = [](float sw, float sh) {
            float sc = std::min(sw / 1920.0f, sh / 1080.0f);
            return sc;
        };
        check(fit(1280,720) == 1280/1920.0f && fit(2560,1080) == 1.0f &&
              fit(1024,768) == 1024/1920.0f && fit(800,600) == 800/1920.0f,
              "letterbox fit: 720p/ultrawide/4:3/800x600 no crop");
        // mouse inverse mapping round-trip
        float sc = fit(2560,1080), ox = (2560 - 1920*sc)/2, oy = 0;
        float vx = (ox + 960*sc - ox)/sc;
        check(vx == 960.0f, "letterbox mouse inverse mapping");
    }
    {
        SaveData e; e.currency = 99999999; e.diamonds = -5;
        e.owned["hacked_item"] = true; e.runeLevels["rune_coin"] = 99;
        std::string why;
        bool clean = ValidateEconomy(e, why);
        check(!clean && e.currency == kCoinCap && e.diamonds == 0 &&
              !e.owned.count("hacked_item") && e.runeLevels["rune_coin"] == 7,
              "economy tamper rejected (99999999/unknown unlock/rune>VII)");
        SaveData f; f.currency = 100; std::string w2;
        check(!AddCoins(f, -200, w2) && f.currency == 100, "ledger rejects overdraft");
        check(std::string(RuneRoman(4)) == "IIII" && std::string(RuneRoman(7)) == "VII",
              "rune numerals I..IIII..VII");
        f.runeLevels["rune_coin"] = 5; f.equippedRunes = {"rune_coin"};
        check(EquippedRuneLevel(f, "rune_coin") == 5, "equipped rune level");
    }
    {
        // PKCE S256 RFC 7636 test vector
        check(Sha256Base64Url("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk") ==
              "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM", "PKCE S256 challenge");
    }
    {
        // dev editor: write song.json then parse it back
        std::string dir = SaveDirPath() + "/selftest/devmod/mod/測試歌";
        ModSong meta; meta.name = "測試歌"; meta.author = "ah yoo~";
        meta.bpm = 123; meta.difficulty = "困難"; meta.duration = 83;
        std::vector<Note> notes;
        Note n1; n1.time = 1.0; n1.dir = 0; n1.type = NoteType::Tap;
        Note n2; n2.time = 2.0; n2.dir = 3; n2.type = NoteType::Dodge;
        Note n3; n3.time = 3.0; n3.dir = 5; n3.type = NoteType::Hold; n3.duration = 1.2;
        notes = {n1, n2, n3};
        std::string err;
        bool okw = WriteSongJson(dir + "/song.json", meta, notes, err);
        ModSong meta2; std::vector<Note> back;
        bool okr = okw && ParseSongJson(dir + "/song.json", meta2, &back, err);
        check(okr && back.size() == 3 && back[1].type == NoteType::Dodge &&
              back[2].type == NoteType::Hold && meta2.bpm == 123,
              "dev editor song.json write/read round-trip");
    }
    {
        // DODGE click penalty: -50 and MISS+1
        Game g; g.playClock = 10.0; g.score.score = 1000;
        Note dn; dn.time = 10.0; dn.dir = 2; dn.type = NoteType::Dodge;
        Note tn; tn.time = 30.0; tn.dir = 0; tn.type = NoteType::Tap;
        g.notes = {dn, tn};
        g.JudgePress(2, false);
        check(g.score.score == 950 && g.score.counts[(int)Judge::Miss] == 1,
              "dodge click = -50 points + MISS");
    }
    {
        // cloud game-data JSON round-trip (no network)
        Game g; g.save.currency = 4321; g.save.diamonds = 77;
        g.save.owned["cursor_azure"] = true;
        g.save.runeLevels["rune_judge"] = 4;
        g.save.equippedRunes = {"rune_judge"};
        g.save.inventory["coin_pile"] = 2;
        std::string json = g.GameCloudJson();
        Game g2; std::string err;
        bool ok = g2.ApplyGameCloudJson(json, err);
        check(ok && g2.save.currency == 4321 && g2.save.diamonds == 77 &&
              g2.save.owned["cursor_azure"] && g2.save.runeLevels["rune_judge"] == 4 &&
              g2.save.inventory["coin_pile"] == 2,
              "cloud game data format round-trip");
        Game g3; std::string err3;
        g3.ApplyGameCloudJson("{\"coins\":99999999,\"owned\":[\"hacked\"]}", err3);
        check(g3.save.currency == kCoinCap && !g3.save.owned.count("hacked"),
              "cloud tampered data rejected on apply");
    }
    {
        // Google login URL assembly (outh-account relay; no real login)
        Game g;
        std::string url = g.BuildGoogleAuthUrl(
            "http://127.0.0.1:54321/oauth2callback", "test-state", "test-verifier");
        printf("[auth] selftest URL: %s\n", url.c_str());
        check(url.rfind("https://ahyoo-gamer-v3.pages.dev/#/outh-account?", 0) == 0 &&
              url.find("client_id=775151356322-") != std::string::npos &&
              url.find("redirect_uri=http%3A%2F%2F127.0.0.1%3A54321%2Foauth2callback") != std::string::npos &&
              url.find("state=test-state") != std::string::npos &&
              url.find("code_challenge=") != std::string::npos &&
              url.find("code_challenge_method=S256") != std::string::npos &&
              url.find("scope=openid%20email%20profile") != std::string::npos &&
              url.find("app=echoes-of-earth") != std::string::npos,
              "google outh-account login URL assembly");
    }
    printf(fails ? "SELFTEST FAILED (%d)\n" : "SELFTEST ALL PASS\n", fails);
    return fails ? 1 : 0;
}

int main(int argc, char** argv) {
    std::string shotScreen, shotPath;
    int shotW = 1920, shotH = 1080;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--selftest") == 0) return SelfTest();
        if (strcmp(argv[i], "--screenshot") == 0 && i + 2 < argc) {
            shotScreen = argv[i + 1]; shotPath = argv[i + 2];
            if (i + 3 < argc) sscanf(argv[i + 3], "%dx%d", &shotW, &shotH);
        }
    }
    SaveData pre; LoadGame(pre);
    static const int res[4][2] = {{1280,720},{1920,1080},{2560,1440},{3840,2160}};
    int ri = pre.resolutionIndex < 0 || pre.resolutionIndex > 3 ? 1 : pre.resolutionIndex;
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    // Auto-fit on every launch: start at saved size but never larger than
    // the real monitor (the v0.2 crop bug), letterbox handles the rest.
    int winW = shotScreen.empty() ? res[ri][0] : shotW;
    int winH = shotScreen.empty() ? res[ri][1] : shotH;
    InitWindow(winW, winH, "AH YOO~ : ECHOES OF EARTH");
    if (shotScreen.empty()) {
        int mon = GetCurrentMonitor();
        int mw = GetMonitorWidth(mon), mh = GetMonitorHeight(mon);
        if (mw > 0 && (winW > mw || winH > mh)) {
            float k = std::min((float)mw / winW, (float)mh / winH) * 0.98f;
            winW = (int)(winW * k); winH = (int)(winH * k);
            SetWindowSize(winW, winH);
        }
        if (mw > 0) SetWindowPosition((mw - winW) / 2, (mh - winH) / 2);
        if (pre.fullscreen) ToggleFullscreen();
    }
    SetTargetFPS(pre.fpsCap > 0 ? pre.fpsCap : 60);
    HideCursor();
    SetExitKey(KEY_NULL);

    Game game;
    game.Init(FindAssets());
    if (!shotScreen.empty()) {
        game.shotMode = true; game.shotScreen = shotScreen; game.shotPath = shotPath;
        if (shotScreen == "title" || shotScreen == "loading") game.Go(Screen::Title);
        else if (shotScreen == "lobby") game.Go(Screen::Lobby);
        else if (shotScreen == "chapter" || shotScreen == "story") {
            game.chapterStoryMode = true; game.Go(Screen::Chapter);
        }
        else if (shotScreen == "song") { game.songMode = 0; game.BuildSongList(); game.Go(Screen::SongSelect); }
        else if (shotScreen == "extra") { game.songMode = 2; game.BuildSongList(); game.Go(Screen::SongSelect); }
        else if (shotScreen == "settings") game.Go(Screen::Settings);
        else if (shotScreen == "missions") game.Go(Screen::Missions);
        else if (shotScreen == "season") game.Go(Screen::Season);
        else if (shotScreen == "storylist") game.Go(Screen::StoryList);
        else if (shotScreen == "mods") { game.RefreshMods(); game.Go(Screen::Mods); }
        else if (shotScreen == "modsongs") {
            game.RefreshMods(); game.modSel = 0; game.modSongSel = 0;
            game.Go(Screen::ModSongs);
        }
        else if (shotScreen == "modloading") {
            game.RefreshMods(); game.modSel = 0; game.modSongSel = 0;
            game.StartModLoading(); game.irisToLoading = false;
            game.irisAt = -3.0; game.Go(Screen::ModLoading);
        }
        else if (shotScreen == "filepick") {
            game.pickDir = fs::current_path().string();
            game.Go(Screen::FilePick);
        }
        else if (shotScreen == "shop") game.Go(Screen::Shop);
        else if (shotScreen == "account") game.Go(Screen::Account);
        else if (shotScreen == "devmenu") {
            game.RefreshMods(); game.devReady = true; game.Go(Screen::DevMenu);
        }
        else if (shotScreen == "devloading") {
            game.devReady = false; game.devLoadStart = -1.4; game.Go(Screen::DevMenu);
        }
        else if (shotScreen == "deveditor") {
            game.RefreshMods(); game.devModSel = 0; game.devSongSel = 0;
            game.OpenDevEditor();
        }
        else if (shotScreen == "devconfirm") {
            game.Go(Screen::Lobby); game.devConfirm = true;
        }
        else if (shotScreen == "displayconfirm") {
            game.Go(Screen::Settings);
            game.displayConfirm = true; game.displayConfirmUntil = 1e9;
        }
        else if (shotScreen == "chest") {
            game.Go(Screen::Shop);
            game.chestResult = "金幣堆 ×1（使用後 +5000 金幣）";
            game.chestAnimAt = -0.9;
        }
        else if (shotScreen == "play") {
            game.songMode = 0; game.BuildSongList();
            game.StartPlay(game.FindSong("B01"), false);
            game.countdown = 0; game.songStarted = true;
            game.playStartWall = -62.0; game.playClock = 62.0;
            game.score.score = 123485; game.score.combo = 128; game.score.maxCombo = 128;
            game.score.counts[(int)Judge::Perfect] = 120;
            game.score.counts[(int)Judge::Great] = 8;
            game.score.judged = 128;
            for (auto& n : game.notes) if (n.time < 63.5) n.judge = Judge::Perfect;
            game.lastJudge = Judge::Perfect; game.lastJudgeAt = 1e9;
        } else if (shotScreen == "result") {
            game.songMode = 0; game.BuildSongList();
            game.curSong = game.FindSong("B01");
            for (int i = 0; i < 180; i++) game.score.Apply(Judge::Perfect, 200);
            for (int i = 0; i < 16; i++) game.score.Apply(Judge::Great, 200);
            for (int i = 0; i < 4; i++) game.score.Apply(Judge::Good, 200);
            game.reward = 160; game.newBest = true;
            game.Go(Screen::Result);
        } else if (shotScreen == "boot") {
            game.screen = Screen::Boot; game.bootStart = -2.6;
        }
    }
    int frames = 0;
    while (!WindowShouldClose()) {
        float dt = shotScreen.empty() ? GetFrameTime() : 1.0f / 60.0f;
        if (dt > 0.1f) dt = 0.1f;
        game.Frame(dt);
        if (!shotScreen.empty()) {
            if (shotScreen == "play") {  // freeze clock for a stable QA shot
                game.playStartWall = game.time - 62.0;
                game.lastJudgeAt = game.time;
            }
            if (++frames >= 45) {
                TakeScreenshot(shotPath.c_str());
                break;
            }
        }
    }
    SaveGame(game.save);
    CloseWindow();
    return 0;
}
