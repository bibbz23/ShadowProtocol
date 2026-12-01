#pragma once

#include "shadow/Mission.hpp"
#include <array>
#include <string_view>

namespace shadow {
struct LevelInfo {
    const char* id;
    const char* name;
    const char* mapFile;
    MissionRequirements requirements;
    const char* briefing;
};

inline constexpr std::array<LevelInfo, 2> levels{{
    {"loading-bay", "Loading Bay", "loading_bay.txt", {true, false},
     "Use cover to reach the keycard, unlock the loading gate and extract. WASD move, Shift sprint, Ctrl crouch, E interact, right-click throw."},
    {"server-wing", "Server Wing", "server_wing.txt", {true, true},
     "Find the keycard, enter the secure wing, recover the encrypted drive and return to extraction. Right-click to throw a distraction."}
}};

inline const LevelInfo* findLevel(std::string_view id) {
    for (const auto& level : levels)
        if (id == level.id) return &level;
    return nullptr;
}
} // namespace shadow
