#include "shadow/Score.hpp"

#include <algorithm>
#include <cmath>

namespace shadow {
namespace {
constexpr int baseAward = 1000;
constexpr int speedAward = 300;
constexpr int stealthAward = 300;
} // namespace

ScoreBreakdown scoreRun(double elapsedSeconds, float peakAlert) {
    ScoreBreakdown score;
    score.base = baseAward;

    if (!std::isfinite(elapsedSeconds)) elapsedSeconds = scoreLimitSeconds;
    const double overPar = (elapsedSeconds - scoreParSeconds) / (scoreLimitSeconds - scoreParSeconds);
    score.speed = static_cast<int>(std::lround(speedAward * (1.0 - std::clamp(overPar, 0.0, 1.0))));

    if (!std::isfinite(peakAlert)) peakAlert = 1.f;
    score.stealth = static_cast<int>(std::lround(stealthAward * (1.f - std::clamp(peakAlert, 0.f, 1.f))));
    return score;
}

} // namespace shadow
