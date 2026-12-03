//
//  Guard.hpp
//  
//
//  Created by Michell Jagec on 03/12/2026.
//
#pragma once
#include "shadow/PlayerFeedback.hpp"
#include <vector>

namespace shadow {
enum class GuardState {Patrol, Investigate, Chase, Search};

// Guard tuning, match original security values.
struct GuardConfig {
    float size = 20.f;
    float patrolSpeed = 65.f;
    float chaseSpeed = 125.f;
    float viewHalfAngle = .65f; // for radians
    float awarenessGain = 1.6f; // per second of player visibility
    float awarenessDecay = .65f; // per second of no player visibility
    float replanInterval = .6f; // seconds between enemy path recalculation
};

// Shared inputs every guard will read during a simulation step
// Fill this into scene before updating the guard entities
struct SecurityContext {
    const World* world = nullptr;
    Rect player{};
    bool alarm = false; // camera spotted player
};


// HEADLESS GUARD LOGIC, no SFML ai logic, stays unit-testable
class Guard {
public:
    Guard(Vec2 spawn, Patrol patrol, GuardConfig config = {});
    
}

}
