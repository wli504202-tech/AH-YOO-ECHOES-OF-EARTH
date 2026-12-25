#include "lua_host.h"
#include "ui.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

static LuaHost* Host(lua_State* L) {
    lua_getfield(L, LUA_REGISTRYINDEX, "ahyoo_host");
    LuaHost* h = (LuaHost*)lua_touserdata(L, -1);
    lua_pop(L, 1);
    return h;
}
static LuaTextItem* FindText(LuaHost* h, const std::string& id) {
    for (auto& t : h->texts) if (t.id == id) return &t;
    return nullptr;
}
static int api_makeText(lua_State* L) {
    LuaHost* h = Host(L);
    std::string id = luaL_checkstring(L, 1);
    LuaTextItem* t = FindText(h, id);
    if (!t) { h->texts.push_back(LuaTextItem{}); t = &h->texts.back(); t->id = id; }
    t->text = luaL_optstring(L, 2, "");
    t->x = (float)luaL_optnumber(L, 3, 960);
    t->y = (float)luaL_optnumber(L, 4, 200);
    t->size = (float)luaL_optnumber(L, 5, 44);
    t->visible = true;
    return 0;
}
static int api_setText(lua_State* L) {
    LuaHost* h = Host(L);
    LuaTextItem* t = FindText(h, luaL_checkstring(L, 1));
    if (t) t->text = luaL_optstring(L, 2, "");
    return 0;
}
static int api_setTextColor(lua_State* L) {
    LuaHost* h = Host(L);
    LuaTextItem* t = FindText(h, luaL_checkstring(L, 1));
    if (t) t->color = {(unsigned char)luaL_optinteger(L, 2, 255),
                       (unsigned char)luaL_optinteger(L, 3, 255),
                       (unsigned char)luaL_optinteger(L, 4, 255),
                       (unsigned char)luaL_optinteger(L, 5, 255)};
    return 0;
}
static int api_removeText(lua_State* L) {
    LuaHost* h = Host(L);
    std::string id = luaL_checkstring(L, 1);
    for (size_t i = 0; i < h->texts.size(); i++)
        if (h->texts[i].id == id) { h->texts.erase(h->texts.begin() + i); break; }
    return 0;
}
static int api_setViewOffset(lua_State* L) {
    LuaHost* h = Host(L);
    h->viewX = (float)luaL_optnumber(L, 1, 0);
    h->viewY = (float)luaL_optnumber(L, 2, 0);
    return 0;
}
static int api_setViewScale(lua_State* L) {
    LuaHost* h = Host(L);
    float s = (float)luaL_optnumber(L, 1, 1.0);
    h->viewScale = s < 0.2f ? 0.2f : (s > 3.0f ? 3.0f : s);
    return 0;
}
static int api_setClip(lua_State* L) {
    LuaHost* h = Host(L);
    auto clampf = [](float v) { return v < 0 ? 0.0f : (v > 0.9f ? 0.9f : v); };
    h->clipL = clampf((float)luaL_optnumber(L, 1, 0));
    h->clipR = clampf((float)luaL_optnumber(L, 2, 0));
    h->clipT = clampf((float)luaL_optnumber(L, 3, 0));
    h->clipB = clampf((float)luaL_optnumber(L, 4, 0));
    return 0;
}
static int api_shake(lua_State* L) {
    Host(L)->shake = (float)luaL_optnumber(L, 1, 12);
    return 0;
}
static int api_flash(lua_State* L) {
    LuaHost* h = Host(L);
    h->flashColor = {(unsigned char)luaL_optinteger(L, 1, 255),
                     (unsigned char)luaL_optinteger(L, 2, 255),
                     (unsigned char)luaL_optinteger(L, 3, 255), 255};
    h->flashA = (float)luaL_optnumber(L, 4, 0.6);
    if (h->flashA > 1) h->flashA = 1;
    return 0;
}
static int api_moveWindow(lua_State* L) {
    LuaHost* h = Host(L);
    int dx = (int)luaL_optinteger(L, 1, 0), dy = (int)luaL_optinteger(L, 2, 0);
    if (h->winOrigX >= 0) SetWindowPosition(h->winOrigX + dx, h->winOrigY + dy);
    return 0;
}
static int api_resizeWindow(lua_State* L) {
    LuaHost* h = Host(L);
    float f = (float)luaL_optnumber(L, 1, 1.0);
    if (f < 0.4f) f = 0.4f; if (f > 1.5f) f = 1.5f;
    if (h->winOrigW > 0) SetWindowSize((int)(h->winOrigW * f), (int)(h->winOrigH * f));
    return 0;
}
static int api_getSongTime(lua_State* L) { lua_pushnumber(L, Host(L)->songTime); return 1; }
static int api_getCombo(lua_State* L) { lua_pushinteger(L, Host(L)->combo); return 1; }
static int api_getScore(lua_State* L) { lua_pushinteger(L, Host(L)->score); return 1; }
static int api_debugPrint(lua_State* L) {
    LuaHost* h = Host(L);
    LuaTextItem* t = FindText(h, "__debug");
    if (!t) { h->texts.push_back(LuaTextItem{}); t = &h->texts.back(); t->id = "__debug"; t->x = 960; t->y = 60; t->size = 30; }
    t->text = luaL_optstring(L, 1, "");
    return 0;
}

bool LuaHost::Load(const std::string& path) {
    Close();
    error.clear(); texts.clear();
    viewX = viewY = 0; viewScale = 1; clipL = clipR = clipT = clipB = 0;
    shake = 0; flashA = 0; lastBeat = lastStep = -1;
    L = luaL_newstate();
    if (!L) { error = "Lua 初始化失敗"; return false; }
    // safe subset of stdlib: no io/os/package (mods cannot touch the filesystem)
    luaL_requiref(L, "_G", luaopen_base, 1); lua_pop(L, 1);
    luaL_requiref(L, "math", luaopen_math, 1); lua_pop(L, 1);
    luaL_requiref(L, "string", luaopen_string, 1); lua_pop(L, 1);
    luaL_requiref(L, "table", luaopen_table, 1); lua_pop(L, 1);
    luaL_requiref(L, "utf8", luaopen_utf8, 1); lua_pop(L, 1);
    luaL_requiref(L, "coroutine", luaopen_coroutine, 1); lua_pop(L, 1);
    for (const char* banned : {"dofile", "loadfile", "load", "require"}) {
        lua_pushnil(L); lua_setglobal(L, banned);
    }
    lua_pushlightuserdata(L, this);
    lua_setfield(L, LUA_REGISTRYINDEX, "ahyoo_host");
    const struct { const char* name; lua_CFunction fn; } api[] = {
        {"makeText", api_makeText}, {"setText", api_setText},
        {"setTextColor", api_setTextColor}, {"removeText", api_removeText},
        {"setViewOffset", api_setViewOffset}, {"setViewScale", api_setViewScale},
        {"setClip", api_setClip}, {"shakeScreen", api_shake},
        {"flashScreen", api_flash}, {"moveWindow", api_moveWindow},
        {"resizeWindow", api_resizeWindow}, {"getSongTime", api_getSongTime},
        {"getCombo", api_getCombo}, {"getScore", api_getScore},
        {"debugPrint", api_debugPrint},
    };
    for (auto& a : api) { lua_pushcfunction(L, a.fn); lua_setglobal(L, a.name); }
    if (IsWindowReady()) {
        Vector2 wp = GetWindowPosition();
        winOrigX = (int)wp.x; winOrigY = (int)wp.y;
        winOrigW = GetScreenWidth(); winOrigH = GetScreenHeight();
    } else { winOrigX = winOrigY = -1; winOrigW = winOrigH = 0; }
    if (luaL_dofile(L, path.c_str()) != LUA_OK) {
        error = std::string("Lua 錯誤：") + lua_tostring(L, -1);
        lua_pop(L, 1);
        loaded = false;
        return false;
    }
    loaded = true;
    Call0("onCreate");
    return true;
}
void LuaHost::Close() {
    if (L) {
        if (winOrigX >= 0 && loaded && IsWindowReady()) {
            SetWindowPosition(winOrigX, winOrigY);
            if (winOrigW > 0 && (GetScreenWidth() != winOrigW || GetScreenHeight() != winOrigH))
                SetWindowSize(winOrigW, winOrigH);
        }
        lua_close(L); L = nullptr;
    }
    loaded = false;
    texts.clear();
    viewX = viewY = 0; viewScale = 1; clipL = clipR = clipT = clipB = 0;
    shake = 0; flashA = 0;
}
void LuaHost::Call0(const char* fn) {
    if (!L || !loaded) return;
    lua_getglobal(L, fn);
    if (!lua_isfunction(L, -1)) { lua_pop(L, 1); return; }
    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        error = std::string("Lua 錯誤（") + fn + "）：" + lua_tostring(L, -1);
        lua_pop(L, 1);
    }
}
static void CallNum(LuaHost* h, const char* fn, double a) {
    lua_State* L = h->L;
    lua_getglobal(L, fn);
    if (!lua_isfunction(L, -1)) { lua_pop(L, 1); return; }
    lua_pushnumber(L, a);
    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        h->error = std::string("Lua 錯誤（") + fn + "）：" + lua_tostring(L, -1);
        lua_pop(L, 1);
    }
}
void LuaHost::OnUpdate(float dt, double t, double bpm) {
    if (!L || !loaded) return;
    songTime = t;
    CallNum(this, "onUpdate", dt);
    if (bpm > 0 && t >= 0) {
        int beat = (int)floor(t * bpm / 60.0);
        int step = (int)floor(t * bpm / 60.0 * 4);
        if (beat != lastBeat) { lastBeat = beat; CallNum(this, "onBeatHit", beat); }
        if (step != lastStep) { lastStep = step; CallNum(this, "onStepHit", step); }
    }
    if (shake > 0) shake = fmaxf(0, shake - dt * 40);
    if (flashA > 0) flashA = fmaxf(0, flashA - dt * 1.6f);
}
void LuaHost::OnNoteHit(const char* judge, int dir) {
    if (!L || !loaded) return;
    lua_getglobal(L, "onNoteHit");
    if (!lua_isfunction(L, -1)) { lua_pop(L, 1); return; }
    lua_pushstring(L, judge); lua_pushinteger(L, dir);
    if (lua_pcall(L, 2, 0, 0) != LUA_OK) {
        error = std::string("Lua 錯誤（onNoteHit）：") + lua_tostring(L, -1);
        lua_pop(L, 1);
    }
}
void LuaHost::OnMiss(int dir) {
    if (!L || !loaded) return;
    lua_getglobal(L, "onMiss");
    if (!lua_isfunction(L, -1)) { lua_pop(L, 1); return; }
    lua_pushinteger(L, dir);
    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        error = std::string("Lua 錯誤（onMiss）：") + lua_tostring(L, -1);
        lua_pop(L, 1);
    }
}
void LuaHost::DrawOverlay() {
    for (auto& t : texts)
        if (t.visible && !t.text.empty())
            DrawTextC(t.text.c_str(), t.x, t.y, t.size, t.color, true);
    if (flashA > 0) DrawRectangle(0, 0, 1920, 1080, FadeC(flashColor, flashA));
    if (!error.empty()) {
        DrawRectangle(0, 1010, 1920, 70, FadeC(Color{60, 10, 18, 255}, 0.88f));
        DrawTextL(error.c_str(), 36, 1028, 27, Color{255, 190, 200, 255});
    }
}
