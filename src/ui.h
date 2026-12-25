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

// ---- phase 4 shared premium UI pieces (preview-matched) ----
// Dark glass panel with gold hairline + corner ornaments.
void DrawGlassPanel(Rectangle r, float alpha = 0.92f, bool corners = true);
// Rounded pill (currency / value / toggle track).
void DrawPill(Rectangle r, Color fill, Color edge, float edgeThick = 1.8f);
// Letterspaced text (English subtitles in previews), centered or left.
void DrawTextSpacedC(const char* text, float cx, float y, float size, Color c,
                     float spacing = 6.0f, bool serif = false);
void DrawTextSpacedL(const char* text, float x, float y, float size, Color c,
                     float spacing = 6.0f, bool serif = false);
float TextSpacedW(const char* text, float size, float spacing, bool serif = false);
// Thousands-separated number, e.g. 12,580 (real save values, preview style).
std::string FormatNum(long v);
// Real Google "G" mark, program-drawn in the four brand colors.
void DrawGoogleG(float cx, float cy, float r);
// Gold gradient primary button face (no text); returns hover.
bool DrawGoldButtonFace(Rectangle r, Vector2 mouse, bool primary = true);
// Thin gold rule with center diamond, preview divider style.
void DrawGoldRule(float cx, float y, float halfW, float alpha = 0.85f);
