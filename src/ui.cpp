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
