#include "rhythm.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

Judge JudgeForDelta(double d, const JudgeWindows& w) {
    d = std::fabs(d);
    if (d <= w.perfect) return Judge::Perfect;
    if (d <= w.great)   return Judge::Great;
    if (d <= w.good)    return Judge::Good;
    if (d <= w.bad)     return Judge::Bad;
    return Judge::Miss;
}
const char* JudgeName(Judge j) {
    switch (j) {
        case Judge::Perfect: return "PERFECT";
        case Judge::Great:   return "GREAT";
        case Judge::Good:    return "GOOD";
        case Judge::Bad:     return "BAD";
        case Judge::Miss:    return "MISS";
        default:             return "";
    }
}
double JudgeAccuracyWeight(Judge j) {
    switch (j) {
        case Judge::Perfect: return 1.0;
        case Judge::Great:   return 0.8;
        case Judge::Good:    return 0.5;
        case Judge::Bad:     return 0.2;
        default:             return 0.0;
    }
}
void ScoreState::Apply(Judge j, int totalNotes) {
    counts[(int)j]++;
    judged++;
    if (j == Judge::Miss || j == Judge::Bad) combo = 0;
    else { combo++; if (combo > maxCombo) maxCombo = combo; }
    if (totalNotes > 0) {
        double base = 1000000.0 / totalNotes;
        score += (long)std::llround(base * JudgeAccuracyWeight(j));
    }
}
double ScoreState::Accuracy() const {
    if (judged == 0) return 100.0;
    double s = 0;
    for (int i = 1; i < 6; i++) s += counts[i] * JudgeAccuracyWeight((Judge)i);
    return s / judged * 100.0;
}
std::string ScoreState::Grade() const {
    double a = Accuracy();
    if (a >= 99.5) return "SSS";
    if (a >= 98.0) return "SS";
    if (a >= 95.0) return "S";
    if (a >= 90.0) return "A";
    if (a >= 80.0) return "B";
    if (a >= 70.0) return "C";
    return "D";
}
bool ScoreState::FullCombo() const { return judged > 0 && counts[(int)Judge::Miss] == 0 && counts[(int)Judge::Bad] == 0; }
bool ScoreState::AllPerfect() const { return judged > 0 && counts[(int)Judge::Perfect] == judged; }

NoteType NoteTypeFromName(const std::string& s) {
    if (s == "HOLD") return NoteType::Hold;
    if (s == "TRACE") return NoteType::Trace;
    if (s == "FLICK") return NoteType::Flick;
    if (s == "BURST") return NoteType::Burst;
    if (s == "DODGE") return NoteType::Dodge;
    if (s == "SKY") return NoteType::Sky;
    return NoteType::Tap;
}
const char* NoteTypeName(NoteType t) {
    switch (t) {
        case NoteType::Hold: return "HOLD";
        case NoteType::Trace: return "TRACE";
        case NoteType::Flick: return "FLICK";
        case NoteType::Burst: return "BURST";
        case NoteType::Dodge: return "DODGE";
        case NoteType::Sky: return "SKY";
        default: return "TAP";
    }
}
// Beatmap text format, one note per line:  time dir TYPE duration burstCount
// Lines starting with # are comments/metadata.
std::vector<Note> LoadBeatmapFile(const std::string& path, bool* ok) {
    std::vector<Note> notes;
    std::ifstream in(path);
    if (!in) { if (ok) *ok = false; return notes; }
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        Note n; std::string type;
        if (!(ss >> n.time >> n.dir >> type)) continue;
        n.type = NoteTypeFromName(type);
        ss >> n.duration >> n.burstCount;
        if (n.burstCount < 1) n.burstCount = 1;
        notes.push_back(n);
    }
    if (ok) *ok = !notes.empty();
    return notes;
}
