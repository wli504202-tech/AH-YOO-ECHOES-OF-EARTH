#pragma once
#include <string>
#include <vector>

// Pure rhythm-game logic (no rendering / audio deps) so it can be unit tested.

enum class NoteType { Tap, Hold, Trace, Flick, Burst, Dodge, Sky };
enum class Judge { None, Perfect, Great, Good, Bad, Miss };

struct Note {
    double time = 0;        // seconds on the audio clock
    int dir = 0;            // 0..7 around the star ring (0 = up, clockwise)
    NoteType type = NoteType::Tap;
    double duration = 0;    // for Hold/Trace
    int burstCount = 1;     // for Burst
    // runtime state
    Judge judge = Judge::None;
    bool holding = false;
    int burstHit = 0;
};

struct JudgeWindows {
    double perfect = 0.045;
    double great   = 0.090;
    double good    = 0.135;
    double bad     = 0.180;
};

Judge JudgeForDelta(double absDelta, const JudgeWindows& w);
const char* JudgeName(Judge j);
double JudgeAccuracyWeight(Judge j);   // 1.0 perfect .. 0 miss

struct ScoreState {
    long score = 0;
    int combo = 0;
    int maxCombo = 0;
    int counts[6] = {0,0,0,0,0,0};    // indexed by Judge
    int judged = 0;
    void Apply(Judge j, int totalNotes);
    double Accuracy() const;           // 0..100
    std::string Grade() const;         // SSS..D
    bool FullCombo() const;
    bool AllPerfect() const;
};

std::vector<Note> LoadBeatmapFile(const std::string& path, bool* ok);
NoteType NoteTypeFromName(const std::string& s);
const char* NoteTypeName(NoteType t);
