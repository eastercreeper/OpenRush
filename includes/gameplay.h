#pragma once

#include "chart.h"

#include <array>
#include <cstddef>
#include <string>

enum class Judgment
{
    None,
    Marvelous,
    Perfect,
    Great,
    Good,
    Miss
};

enum class GameplayInput
{
    Left,
    Right,
    Down,
    Jump
};

struct GameplayConfig
{
    double inputOffsetSeconds{0.0};
    double marvelousWindowSeconds{0.025};
    double perfectWindowSeconds{0.050};
    double greatWindowSeconds{0.100};
    double goodWindowSeconds{0.150};
    std::array<double, 6> weights{{0.0, 1.0, 0.98, 0.80, 0.50, 0.0}};
};

struct GameplayStats
{
    int combo{0};
    int maxCombo{0};
    int score{0};
    int totalNotes{0};
    int marvelous{0};
    int perfect{0};
    int great{0};
    int good{0};
    int misses{0};

    double accuracy() const;
};

class GameplayManager
{
public:
    explicit GameplayManager(GameplayConfig config = {});

    void reset(Chart& chart);
    // Sphere types 8/9 are left/right taps; road-block type 14 is down or
    // jump according to its chart Y coordinate. Line nodes are holds/slides.
    Judgment press(Chart& chart, GameplayInput input, double songTime);
    void updateMisses(Chart& chart, double songTime);
    bool holdActive(const Chart& chart, bool left, double songTime) const;
    bool ninetyDegreeSlideAt(const Chart& chart, double songTime) const;

    const GameplayStats& stats() const;
    Judgment lastJudgment() const;
    double lastJudgmentTime() const;
    static const char* name(Judgment judgment);

private:
    GameplayConfig config;
    GameplayStats gameplayStats;
    Judgment recentJudgment{Judgment::None};
    double recentJudgmentTime{-100.0};
    double earnedPoints{0.0};

    void applyJudgment(Judgment judgment);
};
