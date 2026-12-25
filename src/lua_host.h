#pragma once
#include "raylib.h"
#include <string>
#include <vector>
struct lua_State;

// Real Lua 5.4 (vendored in third_party/lua-5.4.7) host for mod script.lua.
// Callbacks: onCreate(), onUpdate(elapsed), onBeatHit(beat), onStepHit(step),
//            onNoteHit(judge, dir), onMiss(dir)
// API: makeText/setText/setTextColor/removeText, setViewOffset/setViewScale,
//      setClip(left,right,top,bottom), shakeScreen, flashScreen,
//      moveWindow/resizeWindow (real OS window), getSongTime/getCombo/getScore
struct LuaTextItem {
    std::string id, text;
    float x = 960, y = 200, size = 44;
    Color color{238, 242, 255, 255};
    bool visible = true;
};
struct LuaHost {
    lua_State* L = nullptr;
    bool loaded = false;
    std::string error;                 // shown on screen, never crashes game
    std::vector<LuaTextItem> texts;
    float viewX = 0, viewY = 0, viewScale = 1.0f;
    float clipL = 0, clipR = 0, clipT = 0, clipB = 0;  // fractions 0..0.9
    float shake = 0;
    float flashA = 0; Color flashColor{255, 255, 255, 255};
    double songTime = 0; int combo = 0; long score = 0;
    int winOrigX = -1, winOrigY = -1, winOrigW = 0, winOrigH = 0;
    int lastBeat = -1, lastStep = -1;

    bool Load(const std::string& path);
    void Close();
    void Call0(const char* fn);
    void OnUpdate(float dt, double t, double bpm);
    void OnNoteHit(const char* judge, int dir);
    void OnMiss(int dir);
    void DrawOverlay();                // texts + flash + error (virtual coords)
};
