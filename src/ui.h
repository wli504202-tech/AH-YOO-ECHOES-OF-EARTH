#pragma once
#include "raylib.h"
#include <string>

// Thin line-outline icon set (no emoji, no filled colorful icons).
enum class Icon { Play, Book, Music, Bag, Calendar, Star, Trophy, Gear, Lock, Heart,
                  Note, Back, Check, Pause, Diamond, Coin, Bell, Share, Like, Earth };

extern Font gFont;
extern Font gFontSerif;
bool LoadUiFonts(const std::string& assetDir);
void DrawTextC(const char* text, float cx, float y, float size, Color c, bool serif = false);
void DrawTextL(const char* text, float x, float y, float size, Color c, bool serif = false);
float TextW(const char* text, float size, bool serif = false);
void DrawIcon(Icon icon, float cx, float cy, float r, Color c);
void DrawThinRing(float cx, float cy, float r, Color c, float thick = 2.0f);
void DrawBlade(Rectangle r, Color fill, Color edge, float slant = 26.0f);
bool MouseInCircle(Vector2 m, float cx, float cy, float r);
bool MouseInRect(Vector2 m, Rectangle r);
Color FadeC(Color c, float a);
extern const Color COL_GOLD, COL_CYAN, COL_VIOLET, COL_INK, COL_PALE;
