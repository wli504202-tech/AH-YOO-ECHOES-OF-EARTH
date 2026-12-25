#include "game.h"
#include "ui.h"
#include "rlgl.h"
#include <cstdlib>
#include <cmath>
#include <cstdio>

static const float VW = 1920, VH = 1080;
static const char* kDiffName[3] = {"EASY", "NORMAL", "HARD"};
static const float CX = 960, CY = 500, RING_R = 322;
static Vector2 DirVec(int dir) {
    float a = -1.5708f + dir * 0.785398f;
    return {cosf(a), sinf(a)};
}

void Game::ApplyJudge(Note& n, Judge j) {
    n.judge = j;
    score.Apply(j, (int)notes.size());
    lastJudge = j; lastJudgeAt = time;
    Vector2 d = DirVec(n.dir);
    Vector2 p{CX + d.x * RING_R, CY + d.y * RING_R};
    Color fxCol = save.equippedEffect == "effect_violet" ? COL_VIOLET
                : save.equippedEffect == "effect_teal" ? Color{110,230,210,255}
                : COL_GOLD;
    if (j == Judge::Perfect) SpawnParticles(p, 22, fxCol, 240);
    else if (j == Judge::Great) SpawnParticles(p, 14, COL_CYAN, 190);
    else if (j == Judge::Good) SpawnParticles(p, 8, Color{150,230,170,255}, 140);
    audio.PlayUi(j == Judge::Perfect ? 4 : j == Judge::Great ? 5 :
                 j == Judge::Good ? 6 : j == Judge::Miss ? 7 : 6);
    lua.combo = score.combo; lua.score = score.score;
    if (j == Judge::Miss || j == Judge::Bad) lua.OnMiss(n.dir);
    else lua.OnNoteHit(JudgeName(j), n.dir);
}
void Game::JudgePress(int dir, bool isSky) {
    JudgeWindows w;
    double runeMs = EquippedRuneLevel(save, "rune_judge") * 0.003;
    w.perfect += runeMs; w.great += runeMs; w.good += runeMs; w.bad += runeMs;
    double now = playClock + save.judgeOffsetMs / 1000.0;
    Note* best = nullptr; double bestAbs = 1e9;
    for (auto& n : notes) {
        if (n.judge != Judge::None) continue;
        if (isSky != (n.type == NoteType::Sky)) continue;
        if (!isSky && n.dir != dir) continue;
        double d = fabs(n.time - now);
        if (d < bestAbs) { bestAbs = d; best = &n; }
    }
    if (!best || bestAbs > w.bad) return;
    if (best->type == NoteType::Dodge) {
        // DODGE = do-not-touch note: clicking it costs 50 points + MISS+1
        score.score = score.score > 50 ? score.score - 50 : 0;
        ApplyJudge(*best, Judge::Miss);
        ShowToast("DODGE 不需要點擊：-50 分");
        return;
    }
    if (best->type == NoteType::Burst) {
        best->burstHit++;
        Vector2 d = DirVec(best->dir);
        SpawnParticles({CX + d.x * RING_R, CY + d.y * RING_R}, 8, COL_CYAN, 170);
        if (best->burstHit >= best->burstCount)
            ApplyJudge(*best, JudgeForDelta(best->time - now, w));
        return;
    }
    Judge j = JudgeForDelta(best->time - now, w);
    if (best->type == NoteType::Hold || best->type == NoteType::Trace) {
        best->holding = true;
        best->judge = j;               // provisional; confirmed at hold end
        lastJudge = j; lastJudgeAt = time;
        return;
    }
    ApplyJudge(*best, j);
}

void Game::ScrPlay(float dt) {
    // Lua view transform (FNF-style screen move/scale/shake)
    bool luaView = lua.loaded && (lua.viewX != 0 || lua.viewY != 0 ||
                                  lua.viewScale != 1.0f || lua.shake > 0);
    if (luaView) {
        float shx = lua.shake > 0 ? (rand() % 100 / 50.0f - 1) * lua.shake : 0;
        float shy = lua.shake > 0 ? (rand() % 100 / 50.0f - 1) * lua.shake : 0;
        rlPushMatrix();
        rlTranslatef(VW/2 + lua.viewX + shx, VH/2 + lua.viewY + shy, 0);
        rlScalef(lua.viewScale, lua.viewScale, 1);
        rlTranslatef(-VW/2, -VH/2, 0);
    }
    auto popView = [&]() { if (luaView) rlPopMatrix(); };
    DrawBg4(9, bgPlay, texOk[4], 0.1f);
    if (!curSong && !playIsMod) { popView(); Go(Screen::SongSelect); return; }

    if (!paused && !finished) {
        if (!songStarted) {
            countdown -= dt;
            playClock = -countdown;
            if (countdown <= 0) {
                songStarted = true;
                playStartWall = time;
                if (!audio.PlaySong(playAudioPath))
                    ShowToast("音訊裝置不可用，使用備援時鐘");
            }
        } else {
            // True audio clock when available; wall-clock fallback otherwise.
            playClock = audio.songOn ? audio.SongTime() : (time - playStartWall);
        }
    }

    if (lua.loaded && songStarted && !paused) {
        lua.combo = score.combo; lua.score = score.score;
        lua.OnUpdate(dt, playClock, playBpm);
    }
    // input
    bool pressedDir[8] = {0,0,0,0,0,0,0,0};
    for (int i = 0; i < 8; i++) {
        dirHeld[i] = IsKeyDown(save.keys[i]);
        if (IsKeyPressed(save.keys[i])) pressedDir[i] = true;
    }
    if (click && songStarted && !paused) {
        float dx = mouse.x - CX, dy = mouse.y - CY;
        if (sqrtf(dx*dx + dy*dy) > 60) {
            float ang = atan2f(dy, dx) + 1.5708f;
            int dir = ((int)roundf(ang / 0.785398f) % 8 + 8) % 8;
            pressedDir[dir] = true;
            dirHeld[dir] = true;
        }
    }
    if (clickDown) {
        float dx = mouse.x - CX, dy = mouse.y - CY;
        if (sqrtf(dx*dx + dy*dy) > 60) {
            float ang = atan2f(dy, dx) + 1.5708f;
            int dir = ((int)roundf(ang / 0.785398f) % 8 + 8) % 8;
            dirHeld[dir] = true;
        }
    }
    if (!paused && songStarted) {
        for (int i = 0; i < 8; i++) if (pressedDir[i]) JudgePress(i, false);
        if (IsKeyPressed(save.keys[8])) JudgePress(0, true);
        // miss sweep + hold resolution
        JudgeWindows w;
        double runeMs2 = EquippedRuneLevel(save, "rune_judge") * 0.003;
        w.perfect += runeMs2; w.great += runeMs2; w.good += runeMs2; w.bad += runeMs2;
        double now = playClock + save.judgeOffsetMs / 1000.0;
        for (auto& n : notes) {
            if (n.holding) {
                if (now >= n.time + n.duration) {
                    n.holding = false;
                    Judge j = n.judge; n.judge = Judge::None;
                    ApplyJudge(n, dirHeld[n.dir] ? j : Judge::Good);
                } else if (!dirHeld[n.dir] && now > n.time + 0.12) {
                    n.holding = false;
                    n.judge = Judge::None;
                    ApplyJudge(n, Judge::Bad);
                }
                continue;
            }
            if (n.judge == Judge::None && now > n.time + w.bad) {
                if (n.type == NoteType::Dodge) ApplyJudge(n, Judge::Perfect);
                else if (n.type == NoteType::Burst && n.burstHit > 0) ApplyJudge(n, Judge::Good);
                else ApplyJudge(n, Judge::Miss);
            }
        }
        double len = audio.songOn ? audio.SongLength() : playDuration;
        if ((audio.songOn && audio.SongFinished()) ||
            (len > 0 && playClock > len + 1.2) ||
            (score.judged >= (int)notes.size() && playClock > (notes.empty() ? 0 : notes.back().time + 2.0))) {
            popView();
            FinishPlay();
            return;
        }
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(save.keys[9])) {
        paused = !paused;
        if (songStarted) audio.PauseSong(paused);
    }

    // ---- star ring ----
    float pulse = 1.0f + 0.012f * sinf((float)time * 4.2f);
    for (int i = 0; i < 8; i++) {
        float a1 = -1.5708f + i * 0.785398f, a2 = -1.5708f + (i + 1) * 0.785398f;
        DrawLineEx({CX + cosf(a1) * RING_R * pulse, CY + sinf(a1) * RING_R * pulse},
                   {CX + cosf(a2) * RING_R * pulse, CY + sinf(a2) * RING_R * pulse},
                   2.0f, FadeC(COL_GOLD, 0.55f));
    }
    DrawThinRing(CX, CY, RING_R * pulse, FadeC(COL_GOLD, 0.92f), 3.2f);
    DrawThinRing(CX, CY, RING_R - 38, FadeC(COL_VIOLET, 0.5f), 1.6f);
    DrawThinRing(CX, CY, RING_R + 38, FadeC(COL_CYAN, 0.32f), 1.4f);
    DrawThinRing(CX, CY, 118, FadeC(COL_GOLD, 0.45f), 1.5f);
    DrawThinRing(CX, CY, 72, FadeC(COL_CYAN, 0.35f), 1.2f);
    DrawIcon(Icon::Star, CX, CY, 42, FadeC(COL_GOLD, 0.95f));
    for (int i = 0; i < 8; i++) {
        Vector2 d = DirVec(i);
        Vector2 gate{CX + d.x * RING_R, CY + d.y * RING_R};
        DrawLineEx({CX + d.x * 90, CY + d.y * 90}, {CX + d.x * (RING_R + 210), CY + d.y * (RING_R + 210)},
                   1.2f, FadeC(WHITE, 0.16f));
        DrawCircleV(gate, 40, FadeC(COL_INK, dirHeld[i] ? 0.9f : 0.6f));
        DrawThinRing(gate.x, gate.y, 40, FadeC(dirHeld[i] ? COL_CYAN : COL_GOLD, 0.95f),
                     dirHeld[i] ? 3.8f : 2.2f);
        Icon sym = save.equippedSymbol == "symbol_moon" ? Icon::Heart
                 : save.equippedSymbol == "symbol_heart" ? Icon::Heart : Icon::Star;
        DrawIcon(sym, gate.x, gate.y, 21, FadeC(COL_PALE, 0.95f));
    }
    // ---- notes: approach time from speed setting ----
    double approach = 4.6 - save.noteSpeed * 0.38;   // ~2.1s at 6.5
    if (approach < 1.1) approach = 1.1;
    for (auto& n : notes) {
        if (n.judge != Judge::None && !n.holding) continue;
        double dtNote = n.time - playClock;
        if (dtNote > approach) continue;
        if (n.type != NoteType::Hold && n.type != NoteType::Trace && dtNote < -0.25) continue;
        Vector2 d = DirVec(n.dir);
        auto posAt = [&](double t) {
            double f = 1.0 - (t - playClock) / approach;      // 0 far -> 1 gate
            double r = RING_R + 560 * (1.0 - f);
            if (r < RING_R - 60) r = RING_R - 60;
            return Vector2{CX + d.x * (float)r, CY + d.y * (float)r};
        };
        Color col = COL_GOLD;
        if (n.type == NoteType::Flick) col = COL_CYAN;
        if (n.type == NoteType::Dodge) col = Color{240, 130, 140, 255};
        if (n.type == NoteType::Sky) col = COL_VIOLET;
        if (n.type == NoteType::Burst) col = Color{150, 230, 170, 255};
        if (n.type == NoteType::Hold || n.type == NoteType::Trace) {
            Vector2 a = posAt(n.time), b = posAt(n.time + n.duration);
            DrawLineEx(a, b, 15, FadeC(col, n.holding ? 0.95f : 0.65f));
            DrawCircleV(a, 21, FadeC(COL_INK, 0.85f));
            DrawThinRing(a.x, a.y, 21, col, 3.0f);
            DrawCircleV(b, 15, FadeC(col, 0.9f));
        } else if (n.type == NoteType::Sky) {
            Vector2 p = posAt(n.time);
            p.y -= 150;
            DrawIcon(Icon::Star, p.x, p.y, 34, col);
            DrawThinRing(p.x, p.y, 44, FadeC(col, 0.8f), 2.2f);
        } else {
            Vector2 p = posAt(n.time);
            if (n.type == NoteType::Flick) {
                // crescent
                DrawRing(p, 17, 24, 40, 320, 32, col);
                Vector2 tip{p.x + d.x * 40, p.y + d.y * 40};
                DrawLineEx(p, tip, 3.4f, col);
            } else if (n.type == NoteType::Dodge) {
                DrawLineEx({p.x - 20, p.y - 20}, {p.x + 20, p.y + 20}, 4.4f, col);
                DrawLineEx({p.x + 20, p.y - 20}, {p.x - 20, p.y + 20}, 4.4f, col);
                DrawThinRing(p.x, p.y, 30, FadeC(col, 0.8f), 2.2f);
            } else {
                // crystal shard (preview 10): elongated diamond + facet + trail
                Vector2 tip{p.x + d.x * 46, p.y + d.y * 46};
                Vector2 tail{p.x - d.x * 52, p.y - d.y * 52};
                Vector2 side{-d.y, d.x};
                Vector2 l{p.x + side.x * 21, p.y + side.y * 21};
                Vector2 r{p.x - side.x * 21, p.y - side.y * 21};
                DrawLineEx(tail, p, 7, FadeC(col, 0.35f));
                DrawTriangle(tip, l, p, FadeC(col, 0.95f));
                DrawTriangle(tip, p, r, FadeC(WHITE, 0.75f));
                DrawTriangle(tail, p, l, FadeC(col, 0.7f));
                DrawTriangle(tail, r, p, FadeC(col, 0.55f));
                DrawThinRing(p.x, p.y, 34, FadeC(WHITE, 0.5f), 1.6f);
                if (n.type == NoteType::Burst) {
                    char buf[16]; snprintf(buf, sizeof buf, "%d", n.burstCount - n.burstHit);
                    DrawTextC(buf, p.x, p.y - 14, 28, COL_INK);
                }
            }
        }
    }
    // ---- HUD (preview 10): song top-left, score top-right,
    // judge + combo bottom-center ----
    DrawIcon(Icon::Note, 76, 62, 23, COL_GOLD);
    DrawTextL(playTitle.c_str(), 118, 30, 42, COL_PALE, true);
    char buf[160];
    DrawTextL(playIsMod ? "MOD" : kDiffName[difficulty], 118, 84, 27,
              FadeC(COL_CYAN, 0.95f));
    double len = audio.songOn ? audio.SongLength() : playDuration;
    float prog = len > 0 ? fmaxf(0, fminf(1, (float)(playClock / len))) : 0;
    DrawLineEx({52, 138}, {520, 138}, 4, FadeC(WHITE, 0.3f));
    DrawLineEx({52, 138}, {52 + 468 * prog, 138}, 4, COL_GOLD);
    snprintf(buf, sizeof buf, "%02d:%02d / %02d:%02d",
             (int)fmax(0, playClock) / 60, (int)fmax(0, playClock) % 60,
             (int)len / 60, (int)len % 60);
    DrawTextL(buf, 52, 152, 25, FadeC(WHITE, 0.85f));
    snprintf(buf, sizeof buf, "%.0f%%", prog * 100);
    DrawTextL(buf, 520 - TextW(buf, 25), 152, 25, FadeC(COL_GOLD, 0.9f));
    DrawTextSpacedL("SCORE", VW - 300, 28, 22, FadeC(WHITE, 0.85f), 5);
    std::string scoreStr = FormatNum(score.score);
    DrawTextL(scoreStr.c_str(), VW - 52 - TextW(scoreStr.c_str(), 62, true), 56,
              62, COL_PALE, true);
    DrawTextSpacedL("ACCURACY", VW - 300, 132, 20, FadeC(WHITE, 0.8f), 4);
    snprintf(buf, sizeof buf, "%.2f%%", score.Accuracy());
    DrawTextL(buf, VW - 52 - TextW(buf, 40, true), 156, 40, COL_CYAN, true);
    if (score.combo >= 2) {
        snprintf(buf, sizeof buf, "%d", score.combo);
        DrawTextC(buf, CX, 906, 66, COL_PALE, true);
        DrawTextSpacedC("COMBO", CX, 982, 21, FadeC(COL_GOLD, 0.9f), 7);
    }
    if (lastJudge != Judge::None && time - lastJudgeAt < 0.55) {
        Color jc = lastJudge == Judge::Perfect ? COL_GOLD :
                   lastJudge == Judge::Great ? COL_CYAN :
                   lastJudge == Judge::Miss ? Color{240,130,140,255} : COL_PALE;
        float a = 1.0f - (float)(time - lastJudgeAt) / 0.55f;
        DrawTextSpacedC(JudgeName(lastJudge), CX, 838, 58, FadeC(jc, a), 5, true);
    }
    DrawTextC("Q W E / A D / Z X C 八方向 · 滑鼠點擊方向 · 空白鍵 SKY · ESC 暫停",
              CX, VH - 42, 23, FadeC(WHITE, 0.6f));
    if (!songStarted) {
        int c = (int)ceil(countdown);
        if (c >= 1) { char b[8]; snprintf(b, sizeof b, "%d", c);
                      DrawTextC(b, CX, CY - 90, 150, COL_PALE, true); }
        DrawTextC(playTitle.c_str(), CX, CY + 90, 44, COL_GOLD, true);
    }
    if (paused) {
        DrawRectangle(0, 0, (int)VW, (int)VH, FadeC(BLACK, 0.62f));
        DrawTextC("暫停", CX, 300, 72, COL_PALE, true);
        struct B { const char* label; int act; };
        static const B btns[3] = {{"繼續",0},{"重新開始",1},{"離開歌曲",2}};
        for (int i = 0; i < 3; i++) {
            Rectangle r{CX - 220, 450.0f + i * 110, 440, 78};
            bool hover = MouseInRect(mouse, r);
            DrawBlade(r, FadeC(hover ? Color{90,160,210,255} : COL_INK, hover ? 0.6f : 0.85f),
                      hover ? COL_CYAN : COL_GOLD, 20);
            DrawTextC(btns[i].label, CX, r.y + 21, 36, COL_PALE);
            if (hover && click) {
                if (btns[i].act == 0) { paused = false; audio.PauseSong(false); }
                else if (btns[i].act == 1) {
                    audio.StopSong(); lua.Close();
                    if (playIsMod) StartModPlayAgain(); else StartPlay(curSong, false);
                }
                else { audio.StopSong(); lua.Close(); Go(playReturn); }
            }
        }
    }

    popView();
    if (lua.loaded) {  // Lua clip: black bars (only-left / only-right effects)
        if (lua.clipL > 0) DrawRectangle(0, 0, (int)(VW * lua.clipL), (int)VH, BLACK);
        if (lua.clipR > 0) DrawRectangle((int)(VW * (1 - lua.clipR)), 0, (int)(VW * lua.clipR), (int)VH, BLACK);
        if (lua.clipT > 0) DrawRectangle(0, 0, (int)VW, (int)(VH * lua.clipT), BLACK);
        if (lua.clipB > 0) DrawRectangle(0, (int)(VH * (1 - lua.clipB)), (int)VW, (int)(VH * lua.clipB), BLACK);
    }
}
