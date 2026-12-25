#include "ui.h"
#include <cmath>
#include <vector>

Font gFont{}, gFontSerif{};
const Color COL_GOLD   = {232, 201, 138, 255};
const Color COL_CYAN   = {150, 225, 255, 255};
const Color COL_VIOLET = {168, 140, 255, 255};
const Color COL_INK    = {10, 14, 34, 255};
const Color COL_PALE   = {238, 242, 255, 255};

bool LoadUiFonts(const std::string& assetDir) {
    // Codepoints: ASCII + Latin-1 + CJK block used by the subset font.
    std::vector<int> cps;
    for (int i = 32; i < 0x2500; i++) cps.push_back(i);
    for (int i = 0x3000; i < 0xA000; i++) cps.push_back(i);
    for (int i = 0xFF00; i < 0xFFEF; i++) cps.push_back(i);
    std::string p1 = assetDir + "/fonts/ui-font.ttf";
    std::string p2 = assetDir + "/fonts/serif-font.ttf";
    gFont = LoadFontEx(p1.c_str(), 64, cps.data(), (int)cps.size());
    gFontSerif = LoadFontEx(p2.c_str(), 64, cps.data(), (int)cps.size());
    if (gFont.texture.id) SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
    if (gFontSerif.texture.id) SetTextureFilter(gFontSerif.texture, TEXTURE_FILTER_BILINEAR);
    return gFont.texture.id != 0;
}
static Font& F(bool serif) { return (serif && gFontSerif.texture.id) ? gFontSerif : gFont; }
float TextW(const char* t, float size, bool serif) {
    if (!F(serif).texture.id) return MeasureText(t, (int)size);
    return MeasureTextEx(F(serif), t, size, size * 0.04f).x;
}
void DrawTextL(const char* t, float x, float y, float size, Color c, bool serif) {
    if (!F(serif).texture.id) { DrawText(t, (int)x, (int)y, (int)size, c); return; }
    DrawTextEx(F(serif), t, {x, y}, size, size * 0.04f, c);
}
void DrawTextC(const char* t, float cx, float y, float size, Color c, bool serif) {
    DrawTextL(t, cx - TextW(t, size, serif) / 2, y, size, c, serif);
}
Color FadeC(Color c, float a) { c.a = (unsigned char)(a * 255); return c; }
bool MouseInCircle(Vector2 m, float cx, float cy, float r) {
    float dx = m.x - cx, dy = m.y - cy; return dx*dx + dy*dy <= r*r;
}
bool MouseInRect(Vector2 m, Rectangle r) {
    return m.x >= r.x && m.x <= r.x + r.width && m.y >= r.y && m.y <= r.y + r.height;
}
void DrawThinRing(float cx, float cy, float r, Color c, float thick) {
    DrawRing({cx, cy}, r - thick, r, 0, 360, 96, c);
}
void DrawBlade(Rectangle r, Color fill, Color edge, float slant) {
    Vector2 pts[4] = {{r.x + slant, r.y}, {r.x + r.width, r.y},
                      {r.x + r.width - slant, r.y + r.height}, {r.x, r.y + r.height}};
    DrawTriangle(pts[0], pts[3], pts[1], fill);
    DrawTriangle(pts[1], pts[3], pts[2], fill);
    for (int i = 0; i < 4; i++) DrawLineEx(pts[i], pts[(i+1)%4], 1.6f, edge);
}
static void L(float x1,float y1,float x2,float y2,Color c,float t=2.2f){ DrawLineEx({x1,y1},{x2,y2},t,c); }
void DrawIcon(Icon icon, float cx, float cy, float r, Color c) {
    float s = r;
    switch (icon) {
        case Icon::Play: L(cx-s*.35f,cy-s*.55f,cx-s*.35f,cy+s*.55f,c); L(cx-s*.35f,cy-s*.55f,cx+s*.6f,cy,c); L(cx+s*.6f,cy,cx-s*.35f,cy+s*.55f,c); break;
        case Icon::Book:
            L(cx,cy-s*.6f,cx,cy+s*.6f,c);
            L(cx,cy-s*.6f,cx-s*.7f,cy-s*.45f,c); L(cx-s*.7f,cy-s*.45f,cx-s*.7f,cy+s*.45f,c); L(cx-s*.7f,cy+s*.45f,cx,cy+s*.6f,c);
            L(cx,cy-s*.6f,cx+s*.7f,cy-s*.45f,c); L(cx+s*.7f,cy-s*.45f,cx+s*.7f,cy+s*.45f,c); L(cx+s*.7f,cy+s*.45f,cx,cy+s*.6f,c); break;
        case Icon::Music: case Icon::Note:
            DrawThinRing(cx-s*.35f,cy+s*.45f,s*.28f,c,2.0f);
            L(cx-s*.07f,cy+s*.45f,cx-s*.07f,cy-s*.65f,c); L(cx-s*.07f,cy-s*.65f,cx+s*.55f,cy-s*.45f,c); L(cx+s*.55f,cy-s*.45f,cx+s*.55f,cy+s*.25f,c);
            DrawThinRing(cx+s*.27f,cy+s*.25f,s*.28f,c,2.0f); break;
        case Icon::Bag:
            L(cx-s*.55f,cy-s*.2f,cx+s*.55f,cy-s*.2f,c); L(cx-s*.55f,cy-s*.2f,cx-s*.45f,cy+s*.65f,c);
            L(cx+s*.55f,cy-s*.2f,cx+s*.45f,cy+s*.65f,c); L(cx-s*.45f,cy+s*.65f,cx+s*.45f,cy+s*.65f,c);
            DrawRing({cx,cy-s*.2f},s*.30f,s*.34f,180,360,24,c); break;
        case Icon::Calendar:
            DrawRectangleLinesEx({cx-s*.6f,cy-s*.5f,s*1.2f,s*1.1f},2.2f,c);
            L(cx-s*.6f,cy-s*.15f,cx+s*.6f,cy-s*.15f,c); L(cx-s*.3f,cy-s*.75f,cx-s*.3f,cy-s*.35f,c); L(cx+s*.3f,cy-s*.75f,cx+s*.3f,cy-s*.35f,c);
            DrawIcon(Icon::Star,cx,cy+s*.25f,s*.28f,c); break;
        case Icon::Star: {
            Vector2 p[8];
            for (int i=0;i<8;i++){ float a=-1.5708f+i*0.7854f; float rr=(i%2==0)?s:s*0.28f; p[i]={cx+cosf(a)*rr,cy+sinf(a)*rr}; }
            for (int i=0;i<8;i++) L(p[i].x,p[i].y,p[(i+1)%8].x,p[(i+1)%8].y,c,2.0f); break; }
        case Icon::Trophy:
            DrawRing({cx,cy-s*.25f},s*.42f,s*.46f,0,180,32,c);
            L(cx-s*.46f,cy-s*.25f,cx-s*.46f,cy-s*.6f,c); L(cx+s*.46f,cy-s*.25f,cx+s*.46f,cy-s*.6f,c);
            L(cx-s*.46f,cy-s*.6f,cx+s*.46f,cy-s*.6f,c);
            L(cx,cy+s*.2f,cx,cy+s*.55f,c); L(cx-s*.4f,cy+s*.7f,cx+s*.4f,cy+s*.7f,c);
            DrawIcon(Icon::Star,cx,cy-s*.32f,s*.22f,c); break;
        case Icon::Gear:
            DrawThinRing(cx,cy,s*.42f,c,2.4f);
            for (int i=0;i<8;i++){ float a=i*0.7854f; L(cx+cosf(a)*s*.55f,cy+sinf(a)*s*.55f,cx+cosf(a)*s*.8f,cy+sinf(a)*s*.8f,c,3.0f);} break;
        case Icon::Lock:
            DrawRectangleLinesEx({cx-s*.45f,cy-s*.05f,s*.9f,s*.75f},2.2f,c);
            DrawRing({cx,cy-s*.05f},s*.30f,s*.34f,180,360,24,c);
            DrawThinRing(cx,cy+s*.28f,s*.10f,c,2.0f); break;
        case Icon::Heart: {
            DrawRing({cx-s*.32f,cy-s*.25f},s*.30f,s*.34f,90,270,24,c);
            DrawRing({cx+s*.32f,cy-s*.25f},s*.30f,s*.34f,270,90,24,c);
            L(cx-s*.62f,cy-s*.1f,cx,cy+s*.7f,c); L(cx+s*.62f,cy-s*.1f,cx,cy+s*.7f,c); break; }
        case Icon::Back: L(cx+s*.4f,cy-s*.6f,cx-s*.4f,cy,c); L(cx-s*.4f,cy,cx+s*.4f,cy+s*.6f,c); break;
        case Icon::Check: L(cx-s*.6f,cy,cx-s*.15f,cy+s*.5f,c); L(cx-s*.15f,cy+s*.5f,cx+s*.65f,cy-s*.55f,c); break;
        case Icon::Pause: L(cx-s*.3f,cy-s*.6f,cx-s*.3f,cy+s*.6f,c,4.0f); L(cx+s*.3f,cy-s*.6f,cx+s*.3f,cy+s*.6f,c,4.0f); break;
        case Icon::Diamond:
            L(cx,cy-s*.7f,cx+s*.55f,cy,c); L(cx+s*.55f,cy,cx,cy+s*.7f,c); L(cx,cy+s*.7f,cx-s*.55f,cy,c); L(cx-s*.55f,cy,cx,cy-s*.7f,c);
            L(cx-s*.55f,cy,cx+s*.55f,cy,c,1.6f); break;
        case Icon::Coin: DrawThinRing(cx,cy,s*.62f,c,2.2f); DrawIcon(Icon::Star,cx,cy,s*.34f,c); break;
        case Icon::Bell:
            DrawRing({cx,cy+s*.1f},s*.5f,s*.54f,180,360,32,c);
            L(cx-s*.54f,cy+s*.1f,cx-s*.65f,cy+s*.5f,c); L(cx+s*.54f,cy+s*.1f,cx+s*.65f,cy+s*.5f,c);
            L(cx-s*.65f,cy+s*.5f,cx+s*.65f,cy+s*.5f,c); DrawThinRing(cx,cy+s*.72f,s*.12f,c,2.0f); break;
        case Icon::Share:
            DrawThinRing(cx-s*.5f,cy,s*.22f,c,2.0f); DrawThinRing(cx+s*.45f,cy-s*.55f,s*.22f,c,2.0f); DrawThinRing(cx+s*.45f,cy+s*.55f,s*.22f,c,2.0f);
            L(cx-s*.3f,cy-s*.1f,cx+s*.25f,cy-s*.45f,c); L(cx-s*.3f,cy+s*.1f,cx+s*.25f,cy+s*.45f,c); break;
        case Icon::Like: DrawIcon(Icon::Heart,cx,cy,s,c); break;
        case Icon::Earth:
            DrawThinRing(cx,cy,s*.65f,c,2.2f);
            DrawEllipseLines((int)cx,(int)cy,s*.3f,s*.65f,c);
            L(cx-s*.65f,cy,cx+s*.65f,cy,c,1.6f); break;
    }
}

// ---------------- phase 4 shared pieces ----------------
#include <cstdio>
void DrawGlassPanel(Rectangle r, float alpha, bool corners) {
    DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)r.height,
                           FadeC(Color{16, 18, 46, 255}, alpha),
                           FadeC(Color{8, 9, 30, 255}, alpha));
    DrawRectangleLinesEx(r, 1.8f, FadeC(COL_GOLD, 0.75f));
    DrawRectangleLinesEx({r.x + 5, r.y + 5, r.width - 10, r.height - 10}, 1.0f,
                         FadeC(COL_GOLD, 0.28f));
    if (!corners) return;
    const float L = 26;
    Vector2 cs[4] = {{r.x, r.y}, {r.x + r.width, r.y},
                     {r.x + r.width, r.y + r.height}, {r.x, r.y + r.height}};
    const float sx[4] = {1, -1, -1, 1}, sy[4] = {1, 1, -1, -1};
    for (int i = 0; i < 4; i++) {
        DrawLineEx(cs[i], {cs[i].x + sx[i] * L, cs[i].y}, 3.0f, COL_GOLD);
        DrawLineEx(cs[i], {cs[i].x, cs[i].y + sy[i] * L}, 3.0f, COL_GOLD);
        DrawIcon(Icon::Star, cs[i].x, cs[i].y, 7, COL_GOLD);
    }
}
void DrawPill(Rectangle r, Color fill, Color edge, float edgeThick) {
    float rad = r.height / 2;
    DrawRectangleRec({r.x + rad, r.y, r.width - 2 * rad, r.height}, fill);
    DrawCircleV({r.x + rad, r.y + rad}, rad, fill);
    DrawCircleV({r.x + r.width - rad, r.y + rad}, rad, fill);
    DrawRing({r.x + rad, r.y + rad}, rad - edgeThick, rad, 90, 270, 40, edge);
    DrawRing({r.x + r.width - rad, r.y + rad}, rad - edgeThick, rad, -90, 90, 40, edge);
    DrawLineEx({r.x + rad, r.y + edgeThick / 2}, {r.x + r.width - rad, r.y + edgeThick / 2},
               edgeThick, edge);
    DrawLineEx({r.x + rad, r.y + r.height - edgeThick / 2},
               {r.x + r.width - rad, r.y + r.height - edgeThick / 2}, edgeThick, edge);
}
float TextSpacedW(const char* text, float size, float spacing, bool serif) {
    // spacing applies between glyphs; approximate with per-char widths
    float w = 0; int n = 0;
    for (const char* p = text; *p;) {
        int bytes = (*p & 0x80) ? ((*p & 0xE0) == 0xC0 ? 2 : (*p & 0xF0) == 0xE0 ? 3 : 4) : 1;
        char buf[8] = {0};
        for (int i = 0; i < bytes && p[i]; i++) buf[i] = p[i];
        w += TextW(buf, size, serif); n++;
        p += bytes;
    }
    return n > 1 ? w + spacing * (n - 1) : w;
}
void DrawTextSpacedL(const char* text, float x, float y, float size, Color c,
                     float spacing, bool serif) {
    float cx = x;
    for (const char* p = text; *p;) {
        int bytes = (*p & 0x80) ? ((*p & 0xE0) == 0xC0 ? 2 : (*p & 0xF0) == 0xE0 ? 3 : 4) : 1;
        char buf[8] = {0};
        for (int i = 0; i < bytes && p[i]; i++) buf[i] = p[i];
        DrawTextL(buf, cx, y, size, c, serif);
        cx += TextW(buf, size, serif) + spacing;
        p += bytes;
    }
}
void DrawTextSpacedC(const char* text, float cx, float y, float size, Color c,
                     float spacing, bool serif) {
    DrawTextSpacedL(text, cx - TextSpacedW(text, size, spacing, serif) / 2, y,
                    size, c, spacing, serif);
}
std::string FormatNum(long v) {
    bool neg = v < 0; unsigned long u = neg ? -(unsigned long)v : (unsigned long)v;
    char raw[32]; snprintf(raw, sizeof raw, "%lu", u);
    std::string s(raw), out;
    for (size_t i = 0; i < s.size(); i++) {
        if (i && (s.size() - i) % 3 == 0) out += ',';
        out += s[i];
    }
    return neg ? "-" + out : out;
}
void DrawGoogleG(float cx, float cy, float r) {
    // Google brand colors, drawn as four arc segments + blue bar.
    const Color blue{66, 133, 244, 255}, red{234, 67, 53, 255},
                yellow{251, 188, 5, 255}, green{52, 168, 83, 255};
    float t = r * 0.42f;
    // raylib angles: 0 = +x, increasing clockwise (y down)
    DrawRing({cx, cy}, r - t, r, -55, 55, 48, blue);      // right
    DrawRing({cx, cy}, r - t, r, 55, 145, 48, green);     // bottom
    DrawRing({cx, cy}, r - t, r, 145, 215, 48, yellow);   // left
    DrawRing({cx, cy}, r - t, r, 215, 305, 48, red);      // top
    // horizontal bar of the G
    DrawRectangleRec({cx - r * 0.05f, cy - t / 2, r * 1.02f, t}, blue);
    DrawRectangleRec({cx + r * 0.55f, cy - t / 2, r * 0.42f, r * 0.62f}, blue);
}
bool DrawGoldButtonFace(Rectangle r, Vector2 mouse, bool primary) {
    bool hover = MouseInRect(mouse, r);
    if (primary) {
        DrawRectangleGradientH((int)r.x, (int)r.y, (int)r.width, (int)r.height,
                               hover ? Color{238, 205, 140, 255} : Color{205, 168, 102, 255},
                               hover ? Color{250, 226, 170, 255} : Color{232, 201, 138, 255});
        DrawRectangleLinesEx(r, 2.0f, Color{255, 236, 190, 255});
    } else {
        DrawRectangleRec(r, FadeC(Color{14, 16, 42, 255}, hover ? 0.95f : 0.88f));
        DrawRectangleLinesEx(r, 1.8f, hover ? COL_CYAN : FadeC(COL_GOLD, 0.8f));
    }
    return hover;
}
void DrawGoldRule(float cx, float y, float halfW, float alpha) {
    DrawLineEx({cx - halfW, y}, {cx - 26, y}, 1.6f, FadeC(COL_GOLD, alpha));
    DrawLineEx({cx + 26, y}, {cx + halfW, y}, 1.6f, FadeC(COL_GOLD, alpha));
    DrawIcon(Icon::Star, cx, y, 13, FadeC(COL_GOLD, alpha + 0.15f > 1 ? 1 : alpha + 0.15f));
}
