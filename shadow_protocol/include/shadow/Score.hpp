#pragma once

namespace shadow {

struct ScoreBreakdown {
    int base = 0;
    int speed = 0;
    int stealth = 0;
    int total() const { return base + speed + stealth; }
};

// Full speed marks up to this time, none past the limit.
inline constexpr double scoreParSeconds = 120.0;
inline constexpr double scoreLimitSeconds = 360.0;

// 1000 for finishing, up to 300 for speed and 300 for staying unnoticed.
// peakAlert is the highest alert level the guards reached during the run.
ScoreBreakdown scoreRun(double elapsedSeconds, float peakAlert);

} // namespace shadow
