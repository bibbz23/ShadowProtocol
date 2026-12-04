#include "shadow/Score.hpp"

#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void check(bool condition, const char* what) {
    if (!condition) throw std::runtime_error(what);
    std::cout << "PASS: " << what << '\n';
}
} // namespace

int main() {
    try {
        const auto perfect = shadow::scoreRun(0.0, 0.f);
        check(perfect.base == 1000, "finishing is worth 1000");
        check(perfect.speed == 300, "a fast run takes full speed marks");
        check(perfect.stealth == 300, "staying unnoticed takes full stealth marks");
        check(perfect.total() == 1600, "a perfect run totals 1600");

        const auto par = shadow::scoreRun(shadow::scoreParSeconds, 0.f);
        check(par.speed == 300, "par time still takes full speed marks");

        const auto slow = shadow::scoreRun(shadow::scoreLimitSeconds, 0.f);
        check(slow.speed == 0, "reaching the time limit takes no speed marks");
        const auto slower = shadow::scoreRun(shadow::scoreLimitSeconds * 10, 0.f);
        check(slower.speed == 0, "speed marks never go negative");

        const auto halfway = shadow::scoreRun((shadow::scoreParSeconds + shadow::scoreLimitSeconds) / 2, 0.f);
        check(halfway.speed == 150, "speed marks fall off evenly");

        const auto seen = shadow::scoreRun(0.0, 1.f);
        check(seen.stealth == 0, "a full alert takes no stealth marks");
        check(seen.total() == 1300, "being spotted still scores the rest");
        const auto suspicious = shadow::scoreRun(0.0, 0.5f);
        check(suspicious.stealth == 150, "a partial alert costs part of the stealth marks");

        // MSVC rejects 1.0/0.0 at compile time, so build the infinity this way.
        const auto broken = shadow::scoreRun(std::numeric_limits<double>::infinity(), 2.f);
        check(broken.speed == 0 && broken.stealth == 0, "bad values score nothing extra");

        std::cout << "12 checks passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
